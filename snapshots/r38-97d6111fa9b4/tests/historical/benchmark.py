"""Completed CLI tasks measured with Windows Job Object accounting.

Cold means first observed process launch, not flushed OS disk caches. Job peak
memory is committed memory, not sampled RSS. No agent-token measurement occurs.
"""
import argparse
import ctypes as C
from ctypes import wintypes as W
import json
import hashlib
import msvcrt
import os
from pathlib import Path
import statistics
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]
K = C.WinDLL('kernel32', use_last_error=True)


class IO(C.Structure):
    _fields_ = [(name, C.c_ulonglong) for name in
                ('ReadOperationCount', 'WriteOperationCount', 'OtherOperationCount',
                 'ReadTransferCount', 'WriteTransferCount', 'OtherTransferCount')]


class Limits(C.Structure):
    _fields_ = [('ProcessTime', C.c_longlong), ('JobTime', C.c_longlong),
                ('Flags', W.DWORD), ('MinWorkingSet', C.c_size_t),
                ('MaxWorkingSet', C.c_size_t), ('ActiveProcessLimit', W.DWORD),
                ('Affinity', C.c_size_t), ('Priority', W.DWORD), ('Scheduling', W.DWORD)]


class Extended(C.Structure):
    _fields_ = [('Basic', Limits), ('IO', IO), ('ProcessMemoryLimit', C.c_size_t),
                ('JobMemoryLimit', C.c_size_t), ('PeakProcessMemory', C.c_size_t),
                ('PeakJobMemory', C.c_size_t)]


class Accounting(C.Structure):
    _fields_ = [('User', C.c_longlong), ('Kernel', C.c_longlong),
                ('PeriodUser', C.c_longlong), ('PeriodKernel', C.c_longlong),
                ('PageFaults', W.DWORD), ('TotalProcesses', W.DWORD),
                ('ActiveProcesses', W.DWORD), ('TerminatedProcesses', W.DWORD)]


class Startup(C.Structure):
    _fields_ = [('cb', W.DWORD), ('reserved', W.LPWSTR), ('desktop', W.LPWSTR),
                ('title', W.LPWSTR), ('x', W.DWORD), ('y', W.DWORD),
                ('xsize', W.DWORD), ('ysize', W.DWORD), ('xchars', W.DWORD),
                ('ychars', W.DWORD), ('fill', W.DWORD), ('flags', W.DWORD),
                ('show', W.WORD), ('reserved_size', W.WORD), ('reserved2', C.POINTER(C.c_byte)),
                ('stdin', W.HANDLE), ('stdout', W.HANDLE), ('stderr', W.HANDLE)]


class Process(C.Structure):
    _fields_ = [('process', W.HANDLE), ('thread', W.HANDLE),
                ('pid', W.DWORD), ('tid', W.DWORD)]


K.CreateJobObjectW.argtypes = [C.c_void_p, W.LPCWSTR]
K.CreateJobObjectW.restype = W.HANDLE
K.SetInformationJobObject.argtypes = [W.HANDLE, C.c_int, C.c_void_p, W.DWORD]
K.SetInformationJobObject.restype = W.BOOL
K.QueryInformationJobObject.argtypes = [W.HANDLE, C.c_int, C.c_void_p, W.DWORD, C.c_void_p]
K.QueryInformationJobObject.restype = W.BOOL
K.CreateProcessW.argtypes = [W.LPCWSTR, W.LPWSTR, C.c_void_p, C.c_void_p, W.BOOL,
                            W.DWORD, C.c_void_p, W.LPCWSTR, C.POINTER(Startup), C.POINTER(Process)]
K.CreateProcessW.restype = W.BOOL
K.AssignProcessToJobObject.argtypes = [W.HANDLE, W.HANDLE]
K.AssignProcessToJobObject.restype = W.BOOL
K.ResumeThread.argtypes = [W.HANDLE]
K.ResumeThread.restype = W.DWORD
K.WaitForSingleObject.argtypes = [W.HANDLE, W.DWORD]
K.WaitForSingleObject.restype = W.DWORD
K.GetExitCodeProcess.argtypes = [W.HANDLE, C.POINTER(W.DWORD)]
K.GetExitCodeProcess.restype = W.BOOL
K.CloseHandle.argtypes = [W.HANDLE]
K.CloseHandle.restype = W.BOOL
K.TerminateProcess.argtypes = [W.HANDLE, W.UINT]
K.TerminateProcess.restype = W.BOOL


def require(ok):
    if not ok:
        raise C.WinError(C.get_last_error())


def measure(command, cwd):
    job = K.CreateJobObjectW(None, None)
    require(job)
    limits = Extended()
    limits.Basic.Flags = 0x2000  # Only owned processes die if this job closes.
    process = Process()
    assigned = False
    start = time.perf_counter()
    try:
        require(K.SetInformationJobObject(job, 9, C.byref(limits), C.sizeof(limits)))
        with open('NUL', 'w+b') as null:
            handle = msvcrt.get_osfhandle(null.fileno())
            os.set_handle_inheritable(handle, True)
            startup = Startup()
            startup.cb = C.sizeof(startup)
            startup.flags = 0x100
            startup.stdin = startup.stdout = startup.stderr = handle
            line = C.create_unicode_buffer(subprocess.list2cmdline([str(x) for x in command]))
            require(K.CreateProcessW(None, line, None, None, True, 4, None, str(cwd),
                                     C.byref(startup), C.byref(process)))
            require(K.AssignProcessToJobObject(job, process.process))
            assigned = True
            require(K.ResumeThread(process.thread) != 0xFFFFFFFF)
            require(K.WaitForSingleObject(process.process, 60000) == 0)
            elapsed = time.perf_counter() - start
            exit_code = W.DWORD()
            require(K.GetExitCodeProcess(process.process, C.byref(exit_code)))
            if exit_code.value:
                raise RuntimeError(f'Benchmark failed: {command}: exit {exit_code.value}')
            accounting = Accounting()
            require(K.QueryInformationJobObject(job, 1, C.byref(accounting), C.sizeof(accounting), None))
            require(K.QueryInformationJobObject(job, 9, C.byref(limits), C.sizeof(limits), None))
            assert accounting.ActiveProcesses == 0, 'Task left a child process running'
            return {'elapsed_ms': elapsed * 1000,
                    'cpu_ms': (accounting.User + accounting.Kernel) / 10000,
                    'peak_job_committed_bytes': limits.PeakJobMemory,
                    'processes': accounting.TotalProcesses}
    finally:
        if process.process and not assigned:
            K.TerminateProcess(process.process, 1)
        if process.thread:
            K.CloseHandle(process.thread)
        if process.process:
            K.CloseHandle(process.process)
        K.CloseHandle(job)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--baseline', type=Path, default=ROOT / '.cache/baseline/vwtcc.exe')
    parser.add_argument('--iterations', type=int, default=100000)
    parser.add_argument('--warm-runs', type=int, default=3)
    args = parser.parse_args()
    work = ROOT / '.cache/benchmark'
    work.mkdir(parents=True, exist_ok=True)
    host = ROOT / 'dist/runtime/vwtcc.exe'
    workloads = {
        'numeric_for': f'''Var Int I S
Assign S 0
For Ef {args.iterations} Vf I
(
Assign S + S % I 17
)
Exit
''',
        'array_while': f'''Var Int I @ A [ 4 ]
Assign I 0
While < I {args.iterations}
(
Assign A [ % I 4 ] + A [ % I 4 ] 1
Assign I + I 1
)
Exit
''',
        'plugin_calls': f'''- Load ( & "math" )
Var Int I
Var Double V
For Ef {args.iterations} Vf I
(
Assign V sqrt ( + I 1 )
)
Exit
''',
    }
    report = {'iterations': args.iterations, 'warm_runs': args.warm_runs,
              'baseline': str(args.baseline),
              'cold_definition': 'First observed launch; OS disk caches were not flushed.',
              'memory_definition': 'Windows Job Object peak process-family committed memory; RSS unmeasured.',
              'tokens': 'Agent tokens unmeasured; source-file size is not used as a proxy.',
              'source_sha256': {path.name: hashlib.sha256(path.read_bytes()).hexdigest()
                                for path in ROOT.iterdir() if path.suffix in ('.cpp', '.h', '.ps1', '.rc')},
              'host_bytes': host.stat().st_size,
              'runtime_bytes': (ROOT / '.cache/runtime.exe').stat().st_size,
              'workloads': {}}
    for name, body in workloads.items():
        interpreted = work / f'{name}.verysh'
        interpreted.write_text(body, encoding='ascii')
        compiled = work / f'{name}_native.verysh'
        compiled.write_text('Var Bool Compile = True\n' + body, encoding='ascii')
        subprocess.run([str(host), '--compile-only', str(compiled)], cwd=ROOT, check=True)
        commands = {'baseline_interpreter': [args.baseline, interpreted],
                    'cached_interpreter': [host, interpreted],
                    'native_exe': [compiled.with_suffix('.exe')],
                    'compile_only': [host, '--compile-only', compiled],
                    'compile_and_run': [host, compiled]}
        entry = {'exe_bytes': compiled.with_suffix('.exe').stat().st_size}
        for mode, command in commands.items():
            cold = measure(command, ROOT)
            warm = [measure(command, ROOT) for _ in range(args.warm_runs)]
            entry[mode] = {'cold': cold, 'warm': warm,
                           'warm_median': {key: statistics.median(x[key] for x in warm)
                                           for key in ('elapsed_ms', 'cpu_ms', 'peak_job_committed_bytes')}}
            print(name, mode, round(entry[mode]['warm_median']['elapsed_ms'], 2), 'ms', flush=True)
        report['workloads'][name] = entry
    destination = ROOT / '.cache/benchmark.json'
    destination.write_text(json.dumps(report, indent=2), encoding='utf8')
    print(destination)


if __name__ == '__main__':
    main()
