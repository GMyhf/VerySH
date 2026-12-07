"""Windows process-family accounting; each suspended child has an owned Job."""
import ctypes as C,os,subprocess,time,msvcrt
from ctypes import wintypes as W
K=C.WinDLL('kernel32',use_last_error=True)
class IO(C.Structure):
    _fields_=[(n,C.c_ulonglong)for n in ('ReadOperationCount','WriteOperationCount','OtherOperationCount','ReadTransferCount','WriteTransferCount','OtherTransferCount')]
class Limits(C.Structure):
    _fields_=[('ProcessTime',C.c_longlong),('JobTime',C.c_longlong),('Flags',W.DWORD),('MinWorkingSet',C.c_size_t),('MaxWorkingSet',C.c_size_t),('ActiveProcessLimit',W.DWORD),('Affinity',C.c_size_t),('Priority',W.DWORD),('Scheduling',W.DWORD)]
class Extended(C.Structure):
    _fields_=[('Basic',Limits),('IO',IO),('ProcessMemoryLimit',C.c_size_t),('JobMemoryLimit',C.c_size_t),('PeakProcessMemory',C.c_size_t),('PeakJobMemory',C.c_size_t)]
class Accounting(C.Structure):
    _fields_=[('User',C.c_longlong),('Kernel',C.c_longlong),('PeriodUser',C.c_longlong),('PeriodKernel',C.c_longlong),('PageFaults',W.DWORD),('TotalProcesses',W.DWORD),('ActiveProcesses',W.DWORD),('TerminatedProcesses',W.DWORD)]
class Startup(C.Structure):
    _fields_=[('cb',W.DWORD),('reserved',W.LPWSTR),('desktop',W.LPWSTR),('title',W.LPWSTR),('x',W.DWORD),('y',W.DWORD),('xsize',W.DWORD),('ysize',W.DWORD),('xchars',W.DWORD),('ychars',W.DWORD),('fill',W.DWORD),('flags',W.DWORD),('show',W.WORD),('reserved_size',W.WORD),('reserved2',C.POINTER(C.c_byte)),('stdin',W.HANDLE),('stdout',W.HANDLE),('stderr',W.HANDLE)]
class Process(C.Structure):
    _fields_=[('process',W.HANDLE),('thread',W.HANDLE),('pid',W.DWORD),('tid',W.DWORD)]
for name,args,rest in [
 ('CreateJobObjectW',[C.c_void_p,W.LPCWSTR],W.HANDLE),
 ('SetInformationJobObject',[W.HANDLE,C.c_int,C.c_void_p,W.DWORD],W.BOOL),
 ('QueryInformationJobObject',[W.HANDLE,C.c_int,C.c_void_p,W.DWORD,C.c_void_p],W.BOOL),
 ('CreateProcessW',[W.LPCWSTR,W.LPWSTR,C.c_void_p,C.c_void_p,W.BOOL,W.DWORD,C.c_void_p,W.LPCWSTR,C.POINTER(Startup),C.POINTER(Process)],W.BOOL),
 ('AssignProcessToJobObject',[W.HANDLE,W.HANDLE],W.BOOL),('ResumeThread',[W.HANDLE],W.DWORD),
 ('WaitForSingleObject',[W.HANDLE,W.DWORD],W.DWORD),('GetExitCodeProcess',[W.HANDLE,C.POINTER(W.DWORD)],W.BOOL),
 ('TerminateProcess',[W.HANDLE,W.UINT],W.BOOL),('TerminateJobObject',[W.HANDLE,W.UINT],W.BOOL),('CloseHandle',[W.HANDLE],W.BOOL)]:
    function=getattr(K,name);function.argtypes=args;function.restype=rest
def require(ok):
    if not ok:raise C.WinError(C.get_last_error())
def measure(command,cwd,environment,input_path,output_path,error_path,timeout):
    job=K.CreateJobObjectW(None,None);require(job);limits=Extended();limits.Basic.Flags=0x2000|0x200;limits.JobMemoryLimit=1024**3
    process=Process();assigned=False;started=time.perf_counter()
    try:
        require(K.SetInformationJobObject(job,9,C.byref(limits),C.sizeof(limits)))
        with open(input_path or os.devnull,'rb')as source,open(output_path or os.devnull,'wb')as output,open(error_path,'wb')as error:
            startup=Startup();startup.cb=C.sizeof(startup);startup.flags=0x100
            for attr,stream in [('stdin',source),('stdout',output),('stderr',error)]:
                handle=msvcrt.get_osfhandle(stream.fileno());os.set_handle_inheritable(handle,True);setattr(startup,attr,handle)
            line=C.create_unicode_buffer(subprocess.list2cmdline(list(map(str,command))))
            # Environment is inherited only for execution, never written to a report.
            block=C.create_unicode_buffer('\0'.join(k+'='+v for k,v in sorted(environment.items(),key=lambda x:x[0].upper()))+'\0\0')
            require(K.CreateProcessW(None,line,None,None,True,4|0x400|0x08000000,block,str(cwd),C.byref(startup),C.byref(process)))
            require(K.AssignProcessToJobObject(job,process.process));assigned=True;require(K.ResumeThread(process.thread)!=0xffffffff)
            wait=K.WaitForSingleObject(process.process,int(timeout*1000));status='passed'
            if wait==258:
                status='timeout';require(K.TerminateJobObject(job,124));require(K.WaitForSingleObject(process.process,5000)==0)
            elif wait!=0:require(False)
            elapsed=(time.perf_counter()-started)*1000;code=W.DWORD();require(K.GetExitCodeProcess(process.process,C.byref(code)))
            if code.value and status=='passed':status='error'
            accounting=Accounting();require(K.QueryInformationJobObject(job,1,C.byref(accounting),C.sizeof(accounting),None))
            # The root process handle can signal before Job accounting has
            # published its removal. Drain that owned completion boundary.
            deadline=time.perf_counter()+1
            while accounting.ActiveProcesses and time.perf_counter()<deadline:
                time.sleep(.002);require(K.QueryInformationJobObject(job,1,C.byref(accounting),C.sizeof(accounting),None))
            elapsed=(time.perf_counter()-started)*1000
            require(K.QueryInformationJobObject(job,9,C.byref(limits),C.sizeof(limits),None))
            if accounting.ActiveProcesses:
                require(K.TerminateJobObject(job,125));status='left_children'
            return {'status':status,'exit_code':code.value,'wall_ms':elapsed,'cpu_ms':(accounting.User+accounting.Kernel)/10000,'peak_job_committed_bytes':limits.PeakJobMemory,'processes':accounting.TotalProcesses}
    finally:
        if process.process and not assigned:K.TerminateProcess(process.process,1)
        if process.thread:K.CloseHandle(process.thread)
        if process.process:K.CloseHandle(process.process)
        K.CloseHandle(job)
