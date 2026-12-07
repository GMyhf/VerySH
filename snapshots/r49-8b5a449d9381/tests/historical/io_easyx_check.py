"""Real console pipes, plugin help, and official EasyX in both execution modes."""
import argparse
import ctypes as C
from ctypes import wintypes as W
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
import time

ROOT=Path(__file__).resolve().parents[1]
HOST=ROOT/'dist/runtime/vwtcc.exe'
HEADER='Var Bool Compile = True\n'


def run(*command,cwd=ROOT,input=b'',timeout=30):
    return subprocess.run([str(x) for x in command],cwd=cwd,input=input,capture_output=True,timeout=timeout)


def check(result,expected=None):
    assert result.returncode==0,(result.returncode,result.stdout,result.stderr)
    if expected is not None:
        assert result.stdout==expected,(result.stdout,expected,result.stderr)


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--compiler',default='D:/Code/Dev-Cpp/MinGW64/bin/g++.exe')
    args=parser.parse_args()
    results=[]
    cache=ROOT/'.cache'
    cache.mkdir(exist_ok=True)
    subprocess.run(['python',str(ROOT/'tools/easyx_catalog.py'),'--check'],check=True,cwd=ROOT)
    with tempfile.TemporaryDirectory(prefix='io-easyx-',dir=cache) as temporary:
        work=Path(temporary)
        (work/'lib').mkdir()
        for file in (ROOT/'lib').glob('*.dll'):
            shutil.copy2(file,work/'lib'/file.name)
        subprocess.run([args.compiler,'-m32','-std=c++11','-shared','-static-libgcc','-static-libstdc++',
                        str(ROOT/'tests/fixtures/ref_plugin.cpp'),'-o',str(work/'lib/ref.dll')],check=True)
        clean=work/'standalone'
        clean.mkdir()

        def modes(name,body,data=b'',expected=None):
            source=work/(name+'.verysh')
            source.write_text(body,encoding='gbk')
            interpreted=run(HOST,source,cwd=work,input=data)
            check(interpreted,expected)
            source.write_text(HEADER+body,encoding='gbk')
            compiled=run(HOST,source,cwd=work,input=data)
            check(compiled,interpreted.stdout)
            target=clean/(name+'.exe')
            shutil.copy2(source.with_suffix('.exe'),target)
            independent=run(target,cwd=clean,input=data)
            check(independent,interpreted.stdout)
            results.append(name)
            return interpreted.stdout

        modes('read_line', '''- Load ( & "console" )
Var String S
Assign S ReadLine ()
- EchoLine ( + & "line=" @ S )
- Echo ( ReadToken () )
Exit
''', '中文 input line\nnext\n'.encode('gbk'), 'line=中文 input line\r\nnext'.encode('gbk'))
        modes('read_numbers', '''- Load ( & "console" )
- Echo ( $ ReadInt () )
- Echo ( + & "|" $ ReadDouble () )
- Echo ( + & "|" $ ReadBool () )
- DiscardLine ()
- Echo ( + & "|" ReadLine () )
- Echo ( $ ReadChar () )
Exit
''', b'42 2.5 True\nwhole line\nX',b'42|2.5|True|whole lineX')
        modes('alias_shared_input', '''- Load ( & "CONSOLE" )
- Echo ( $ ReadInt () )
- Load ( & "Output" )
- Echo ( + & "|" $ ReadInt () )
Exit
''',b'12 34\n',b'12|34')
        modes('try_input', '''- Load ( & "console" )
Var Int N
Assign N 7
- Echo ( $ TryReadInt ( N ) )
- Echo ( $ N )
- Echo ( $ TryReadInt ( N ) )
- Echo ( $ N )
- Echo ( $ TryReadInt ( N ) )
- Echo ( $ N )
- Echo ( $ InputEOF () )
Exit
''',b'bad 31',b'False7True31False31True')
        modes('input_survives_graphics', '''- Load ( & "console" )
- Echo ( ReadToken () )
- Load ( & "teasyx" )
- initg ( 16 , 16 )
- Echo ( + & "|" ReadToken () )
- closegraph ()
- Echo ( + & "|" ReadToken () )
Exit
''',b'first second third',b'first|second|third')
        modes('late_console_after_graphics', '''- Load ( & "teasyx" )
- initg ( 16 , 16 )
- Load ( & "console" )
- Echo ( ReadLine () )
- closegraph ()
- Echo ( ReadLine () )
Exit
''',b'early\r\nlate\r\n',b'earlylate')
        modes('try_string_bool_char', '''- Load ( & "console" )
Var String S
Var Bool B
Var Double D
Var Char C
- Echo ( $ TryReadLine ( @ S ) )
- Echo ( @ S )
- Echo ( $ TryReadBool ( B ) )
- Echo ( $ B )
- Echo ( $ TryReadDouble ( D ) )
- Echo ( $ D )
- DiscardLine ()
- Echo ( $ TryReadChar ( C ) )
- Echo ( $ C )
- Echo ( $ TryReadChar ( C ) )
- Echo ( $ C )
Exit
''',b'first line\nFalse 1.25\nQ',b'Truefirst lineTrueFalseTrue1.25TrueQFalseQ')
        documentation=modes('script_documentation', '''- Load ( & "console" )
- RegisterDoc ( & "topic" , & "自定义说明$n参数: value$n例子: Help ( topic )" )
- Echo ( Doc ( & "topic" ) )
- Help ( & "ReadLine" )
Exit
''')
        assert '自定义说明'.encode('gbk') in documentation and b'read one line including spaces' in documentation
        results.append('documentation_contents')
        reload_docs=modes('documentation_reload', '''- Load ( & "console" )
- RegisterDoc ( & "ReadLine" , & "custom marker" )
- Help ( & "ReadLine" )
- Load ( & "output" )
- Help ( & "ReadLine" )
Exit
''')
        assert b'custom marker' in reload_docs and b'read one line including spaces' in reload_docs
        check(run(HOST,'--help','console','ReadLine',cwd=work))
        help_result=run(HOST,'--help','teasyx','RED',cwd=work)
        check(help_result,b'RED = 170\r\n')
        check(run(HOST,'--help','math','sqrt',cwd=work))
        results.append('cli_plugin_and_constant_help')
        help_all=run(HOST,'--help','teasyx',cwd=work)
        check(help_all)
        import sys
        sys.path.insert(0,str(ROOT/'tools'))
        from easyx_catalog import entries
        for entry in entries():
            assert (entry['name']+' ( ').encode('ascii') in help_all.stdout,entry['name']
        results.append('every_binding_registered_at_runtime')
        replaced=modes('legacy_plugin_replacement_help', '''- Load ( & "ref" )
- RegisterDoc ( & "Zero" , & "old marker" )
- Replace ()
- Help ( & "ref" )
- Help ( & "Zero" )
Exit
''')
        assert b'Zero (' in replaced and b'old marker' not in replaced and b'No extended documentation' in replaced

        graphics=modes('official_graphics', '''- Load ( & "console" )
- Load ( & "teasyx" )
- EchoLine ( GetEasyXVer () )
- initg ( 64 , 64 )
- BeginBatchDraw ()
- setbkcolor ( BLACK )
- cleardevice ()
- setfillcolor ( RGB ( 255 , 0 , 0 ) )
- solidrectangle ( 2 , 2 , 20 , 20 )
- setlinecolor ( RGB ( 0 , 255 , 0 ) )
- line ( 1 , 30 , 50 , 30 )
- putpixel ( 3 , 40 , RGB ( 1 , 2 , 3 ) )
- EchoLine ( $ getpixel ( 3 , 40 ) )
- EndBatchDraw ()
- saveimage ( & "graphics.png" , 0 )
- closeg ()
Exit
''')
        assert b'26.9.25' in graphics and b'197121' in graphics,graphics
        from PIL import Image
        image=Image.open(clean/'graphics.png').convert('RGB')
        assert image.size==(64,64)
        assert image.getpixel((5,5))==(255,0,0)
        assert image.getpixel((5,30))==(0,255,0)
        assert image.getpixel((3,40))==(1,2,3)
        shutil.copy2(clean/'graphics.png',cache/'easyx-verified.png')
        results.append('pixel_and_png_readback')

        modes('image_handles', '''- Load ( & "console" )
- Load ( & "teasyx" )
- initg ( 32 , 32 )
Var Int Img Buf Loaded
Assign Img ImageCreate ( 8 , 8 )
- SetWorkingImage ( Img )
- setbkcolor ( BLACK )
- cleardevice ()
Assign Buf GetImageBuffer ( Img )
- BufferSet ( Buf , 0 , 1122867 )
- Echo ( $ getpixel ( 0 , 0 ) )
- Echo ( + & "|" $ BufferSize ( Buf ) )
- Resize ( Img , 4 , 4 )
- Echo ( + & "|" $ BufferSize ( Buf ) )
- saveimage ( & "owned.bmp" , Img )
Assign Loaded ImageCreate ( 0 , 0 )
- loadimage ( Loaded , & "owned.bmp" )
- Echo ( + & "|" $ GetObjectInt ( Loaded , & "width" ) )
- SetWorkingImage ( 0 )
- putimage ( 0 , 0 , Loaded )
- ReleaseObject ( Buf )
- ReleaseObject ( Img )
- ReleaseObject ( Loaded )
- closeg ()
Exit
''',expected=b'3351057|64|16|4')
        modes('styles_points_regions', '''- Load ( & "console" )
- Load ( & "teasyx" )
- initg ( 48 , 48 )
Var Int Points Rgn Style Font Rect Pattern Fill
Assign Points CreatePoints ( 3 )
- SetPoint ( Points , 0 , 0 , 0 )
- SetPoint ( Points , 1 , 20 , 0 )
- SetPoint ( Points , 2 , 10 , 20 )
- setfillcolor ( WHITE )
- solidpolygon ( Points )
- Echo ( $ GetPointX ( Points , 2 ) )
Assign Rgn CreateRectRegion ( 0 , 0 , 8 , 8 )
- setcliprgn ( Rgn )
- setfillcolor ( RED )
- solidrectangle ( 0 , 0 , 30 , 30 )
- clearcliprgn ()
Assign Style getlinestyle ()
- SetObjectInt ( Style , & "thickness" , 2 )
- setlinestyle_object ( Style )
Assign Font gettextstyle ()
- SetObjectInt ( Font , & "height" , 18 )
- SetFontFace ( Font , & "Arial" )
- settextstyle_font ( Font )
- Echo ( + & "|" $ > textwidth ( & "ABC" ) 0 )
Assign Rect CreateRect ( 0 , 0 , 40 , 40 )
- drawtext ( & "ABC" , Rect , DT_CALCRECT )
- Echo ( + & "|" $ > GetObjectInt ( Rect , & "right" ) 0 )
Assign Pattern CreateBuffer ( 2 )
- BufferSet ( Pattern , 0 , 2 )
- BufferSet ( Pattern , 1 , 2 )
- SetObjectInt ( Style , & "style" , PS_USERSTYLE )
- LineStyleSetPattern ( Style , Pattern , 2 )
- setlinestyle_object ( Style )
Assign Fill getfillstyle ()
- setfillstyle_object ( Fill )
- LegacyFillStyle ( & "DOT_FILL" )
- closeg ()
Exit
''',expected=b'10|True|True')
        modes('screen_buffer_has_own_bounds', '''- Load ( & "console" )
- Load ( & "teasyx" )
- initg ( 8 , 8 )
Var Int Img Buf
Assign Img ImageCreate ( 16 , 16 )
- SetWorkingImage ( Img )
Assign Buf GetImageBuffer ( 0 )
- Echo ( $ BufferSize ( Buf ) )
- BufferSet ( Buf , 63 , 1122867 )
- SetWorkingImage ( 0 )
- Echo ( + & "|" $ getpixel ( 7 , 7 ) )
- closeg ()
Exit
''',expected=b'64|3351057')
        pattern_output=modes('image_pattern_lifetime', '''- Load ( & "console" )
- Load ( & "teasyx" )
- initg ( 16 , 16 )
Var Int Img Fill Copy
Assign Img ImageCreate ( 2 , 2 )
- SetWorkingImage ( Img )
- setbkcolor ( RGB ( 10 , 20 , 30 ) )
- cleardevice ()
- SetWorkingImage ( 0 )
- setfillstyle_ex ( BS_DIBPATTERN , HS_DIAGCROSS , Img )
- ReleaseObject ( Img )
- solidrectangle ( 0 , 0 , 15 , 15 )
- Echo ( $ getpixel ( 1 , 1 ) )
Assign Fill getfillstyle ()
Assign Copy FillStyleImage ( Fill )
- Echo ( + & "|" $ > GetObjectInt ( Copy , & "width" ) 0 )
- closeg ()
- Help ( & "GetEasyXVer" )
Exit
''')
        assert pattern_output.startswith(b'1971210|True'),pattern_output

        for name,body,data,reason in [
            ('bad_int','- Load ( & "console" )\n- ReadInt ()\n',b'12x',b'console numeric token'),
            ('missing_doc','- Help ( & "missing topic" )\n',b'',b'No registered help'),
            ('released_handle','- Load ( & "teasyx" )\nVar Int I\nAssign I ImageCreate ( 1 , 1 )\n- ReleaseObject ( I )\n- GetObjectInt ( I , & "width" )\n',b'',b'Invalid or released'),
            ('buffer_bounds','- Load ( & "teasyx" )\nVar Int B\nAssign B CreateBuffer ( 2 )\n- BufferGet ( B , 2 )\n',b'',b'Buffer index out of range'),
            ('wrong_handle_kind','- Load ( & "teasyx" )\nVar Int R\nAssign R CreateRect ( 0 , 0 , 1 , 1 )\n- Resize ( R , 2 , 2 )\n',b'',b'Invalid or released'),
            ('stale_screen_buffer','- Load ( & "teasyx" )\n- initg ( 8 , 8 )\nVar Int B\nAssign B GetImageBuffer ( 0 )\n- closegraph ()\n- initg ( 8 , 8 )\n- BufferSize ( B )\n',b'',b'Invalid or released'),
        ]:
            source=work/(name+'.verysh')
            for prefix in ('',HEADER):
                source.write_text(prefix+body,encoding='gbk')
                result=run(HOST,source,cwd=work,input=data)
                assert result.returncode==1 and reason in result.stderr,(name,result.returncode,result.stderr)
            results.append(name)

        # Send WM_CHAR only to this test's own live graphics window.
        source=work/'message.verysh'
        source.write_text('''- Load ( & "console" )
- Load ( & "teasyx" )
- initg ( 24 , 24 )
- EchoLine ( $ GetHWnd () )
- Flush ()
Var Int M
Assign M getmessage_filter ( EX_CHAR )
- Echo ( $ GetObjectInt ( M , & "message" ) )
- Echo ( + & "|" $ GetObjectInt ( M , & "ch" ) )
- closeg ()
Exit
''',encoding='gbk')
        original=source.read_text(encoding='gbk')
        for compiled in (False,True):
            command=[HOST,source]
            if compiled:
                source.write_text(HEADER+original,encoding='gbk')
                check(run(HOST,'--compile-only',source,cwd=work))
                command=[source.with_suffix('.exe')]
            process=subprocess.Popen([str(x) for x in command],cwd=work,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
            try:
                # read with a bounded worker, so a bad launch cannot hang the suite.
                import concurrent.futures
                with concurrent.futures.ThreadPoolExecutor(max_workers=1) as pool:
                    future=pool.submit(process.stdout.readline)
                    try:line=future.result(timeout=15)
                    except BaseException:
                        process.kill()
                        raise
                hwnd=int(line.strip())&0xFFFFFFFF
                user=C.WinDLL('user32',use_last_error=True)
                user.GetWindowThreadProcessId.argtypes=[W.HWND,C.POINTER(W.DWORD)]
                user.PostMessageW.argtypes=[W.HWND,W.UINT,W.WPARAM,W.LPARAM]
                pid=W.DWORD()
                assert user.GetWindowThreadProcessId(hwnd,C.byref(pid)) and pid.value==process.pid
                assert user.PostMessageW(hwnd,0x0102,ord('Z'),1)
                out,err=process.communicate(timeout=15)
                assert process.returncode==0 and out==b'258|90',(out,err)
            finally:
                if process.poll() is None:
                    process.kill()
                process.communicate(timeout=15)
        results.append('owned_window_character_messages')

    report={'count':len(results),'passed':results,'sdk':'26.9.25',
            'footprint_bytes':{p.name:p.stat().st_size for p in [HOST,ROOT/'.cache/runtime.exe',ROOT/'lib/io.dll',ROOT/'lib/teasyx.dll']},
            'not_exercised':['Interactive GetKey/KeyHit, InputBox dialogs, physical mouse input, legacy Text/Speak external actions.',
                             'All SDK argument/overload combinations are compiled and exposed but not exhaustively runtime-tested.']}
    (cache/'io-easyx-check.json').write_text(json.dumps(report,indent=2),encoding='utf8')
    print(f'All {len(results)} console/help/official-EasyX scenarios PASS',flush=True)


if __name__=='__main__':
    main()
