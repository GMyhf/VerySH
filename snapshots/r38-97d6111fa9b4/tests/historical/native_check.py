"""Public CLI comparisons, independent EXEs, packaging, ABI and failure cases."""
from pathlib import Path
import argparse
import ctypes as C
from ctypes import wintypes as W
import hashlib
import json
import shutil
import struct
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
HOST = ROOT / 'dist/runtime/vwtcc.exe'
HEADER = b'Var Bool Compile = True\n'
MAGIC = b'VERYSH-X86-AOT1!'


def run(*args, cwd=ROOT, timeout=20):
    return subprocess.run([str(x) for x in args], cwd=cwd, capture_output=True, timeout=timeout)


def check(result, expected=b'', code=0):
    assert result.returncode == code, (result.returncode, result.stdout, result.stderr)
    assert result.stdout == expected, (result.stdout, expected, result.stderr)


def write(path, text):
    path.write_bytes(text.encode('gbk') if isinstance(text, str) else text)
    return path


def child_handle(parent):
    class Entry(C.Structure):
        _fields_ = [('size', W.DWORD), ('usage', W.DWORD), ('pid', W.DWORD),
                    ('heap', C.c_size_t), ('module', W.DWORD), ('threads', W.DWORD),
                    ('parent', W.DWORD), ('priority', C.c_long), ('flags', W.DWORD),
                    ('exe', W.WCHAR * 260)]
    kernel = C.WinDLL('kernel32', use_last_error=True)
    kernel.CreateToolhelp32Snapshot.argtypes = [W.DWORD, W.DWORD]
    kernel.CreateToolhelp32Snapshot.restype = W.HANDLE
    kernel.Process32FirstW.argtypes = [W.HANDLE, C.POINTER(Entry)]
    kernel.Process32NextW.argtypes = [W.HANDLE, C.POINTER(Entry)]
    kernel.OpenProcess.argtypes = [W.DWORD, W.BOOL, W.DWORD]
    kernel.OpenProcess.restype = W.HANDLE
    kernel.CloseHandle.argtypes = [W.HANDLE]
    snapshot = kernel.CreateToolhelp32Snapshot(2, 0)
    assert snapshot != W.HANDLE(-1).value
    try:
        entry = Entry()
        entry.size = C.sizeof(entry)
        found = kernel.Process32FirstW(snapshot, C.byref(entry))
        while found:
            if entry.parent == parent:
                handle = kernel.OpenProcess(0x100001, False, entry.pid)
                if handle:
                    return kernel, handle
            found = kernel.Process32NextW(snapshot, C.byref(entry))
    finally:
        kernel.CloseHandle(snapshot)
    return None


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--compiler', default='D:/Code/Dev-Cpp/MinGW64/bin/g++.exe')
    args = parser.parse_args()
    parent = ROOT / '.cache'
    parent.mkdir(exist_ok=True)
    results = []
    with tempfile.TemporaryDirectory(prefix='native-check-', dir=parent) as temp:
        work = Path(temp)
        (work / 'lib').mkdir()
        for dll in (ROOT / 'lib').glob('*.dll'):
            shutil.copy2(dll, work / 'lib' / dll.name)
        fixture = work / 'lib/ref.dll'
        subprocess.run([args.compiler, '-m32', '-std=c++11', '-O2', '-shared',
                        '-static-libgcc', '-static-libstdc++',
                        str(ROOT / 'tests/fixtures/ref_plugin.cpp'), '-o', str(fixture)], check=True)
        subprocess.run([args.compiler, '-m32', '-shared', '-static-libgcc', '-static-libstdc++', str(ROOT / 'tests/fixtures/dependency.cpp'),
                        '-o', str(work / 'lib/dependency.dll'),
                        '-Wl,--out-implib,' + str(work / 'dependency.a')], check=True)
        subprocess.run([args.compiler, '-m32', '-std=c++11', '-shared', '-static-libgcc', '-static-libstdc++',
                        str(ROOT / 'tests/fixtures/dependent.cpp'), str(work / 'dependency.a'),
                        '-o', str(work / 'lib/dependent.dll')], check=True)
        subprocess.run([args.compiler, '-m64', '-shared', '-static-libgcc', '-static-libstdc++',
                        str(ROOT / 'tests/fixtures/wrong_arch.cpp'), '-o', str(work / 'lib/wrong_arch.dll')], check=True)
        lifecycle = work / 'lifecycle.exe'
        subprocess.run([args.compiler, '-m32', '-std=c++11', '-O2', '-DVERYSH_RUNTIME_ONLY',
                        '-finput-charset=GBK', '-fexec-charset=GBK', '-static-libgcc', '-static-libstdc++',
                        str(ROOT / 'tests/fixtures/lifecycle.cpp'), str(ROOT / 'src/native.cpp'),
                        str(ROOT / 'src/package.cpp'), str(ROOT / 'src/docs.cpp'), str(ROOT / 'src/objects.cpp'), '-o', str(lifecycle), '-luser32', '-lgdi32', '-ladvapi32'], check=True)
        check(run(lifecycle, fixture, cwd=work), b'cleanup retry and partial extraction PASS\r\n')
        results.append('cleanup_retry_and_partial_extraction')
        clean = work / 'standalone'
        clean.mkdir()
        cases = json.loads((ROOT / 'tests/expected.json').read_text(encoding='utf8'))
        for case in cases:
            name = case['case']
            original = (ROOT / f'tests/cases/{name}.verysh').read_bytes()
            expected = case['original']['out'].encode('gbk')
            source = write(work / f'{name}.verysh', original)
            check(run(HOST, source, cwd=work), expected)
            source.write_bytes(HEADER + original)
            check(run(HOST, source, cwd=work), expected)
            executable = source.with_suffix('.exe')
            destination = clean / executable.name
            shutil.copy2(executable, destination)
            source.unlink()
            check(run(destination, cwd=clean), expected)
            results.append(name)
        print(f'{len(cases)} recorded cases: interpreter, compile-and-run, independent EXE PASS', flush=True)

        def compare(name, body, expected):
            source = write(work / f'{name}.verysh', body)
            check(run(HOST, source, cwd=work), expected)
            source.write_bytes(HEADER + source.read_bytes())
            check(run(HOST, source, cwd=work), expected)
            results.append(name)

        compare('references', '''- Load ( & "output" )
- Load ( & "ref" )
Var Int A B
Assign A 1
Assign B 2
- Echo ( $ Update ( A , B ) )
- Echo ( + & "|" + $ A + & "|" $ B )
Assign A 1
- Echo ( + & "|" $ Update ( A , A ) )
- Echo ( + & "|" $ A )
Exit
''', b'33|11|22|32|21')
        compare('registration_cache', '''- Load ( & "output" )
- Load ( & "ref" )
Var Int I
For Ef 2 Vf I
(
- Echo ( $ Zero () )
- Replace ()
)
Exit
''', b'79')
        compare('array_and_string_reference', '''- Load ( & "output" )
- Load ( & "ref" )
Var Int @ A [ 2 ]
Assign A [ 1 ] 1
- Echo ( $ Update ( A [ 1 ] , A [ 1 ] ) )
- Echo ( $ A [ 1 ] )
Var String S
Assign S & "ok"
- Append ( @ S )
- Echo ( @ S )
Exit
''', b'3221ok!')
        compare('graphics_shutdown', '''- Load ( & "teasyx" )
- initg ( 8 , 8 )
- clearcolor ( makergbcolor ( 1 , 2 , 3 ) )
- clearg ()
- colorpoint ( 3 , 4 , makergbcolor ( 10 , 20 , 30 ) )
- closeg ()
Exit
''', b'')
        dependent = write(work / 'dependent.verysh', HEADER + b'- Load ( & "dependent" )\n- Load ( & "output" )\n- Echo ( $ Dependent () )\n')
        check(run(HOST, dependent, cwd=work), b'42')
        shutil.copy2(dependent.with_suffix('.exe'), clean / 'dependent.exe')
        check(run(clean / 'dependent.exe', cwd=clean), b'42')
        results.append('transitive_dll_dependency')
        compare('comment_header', '''# header comment
##
Var Bool Compile = True
##
- Load ( & "output" )
- Echo ( & "OK" )
Exit
''', b'OK')
        compare('nested_control', '''- Load ( & "output" )
Var Int I
For Ef 3 Vf I
(
(
If == I 1
Break
- Echo ( & "A" )
)
- Echo ( & "B" )
)
- Echo ( & "C" )
Exit
''', b'ABBC')
        compare('eager_logic', '''- Load ( & "output" )
- Load ( & "ref" )
Var Int A
Assign A 1
- Echo ( $ && False Update ( A , A ) )
- Echo ( $ A )
Exit
''', b'False21')
        compare('top_level_gap_break', '''- Load ( & "output" )
Gap
- Echo ( & "G" )
Break
- Echo ( & "B" )
Exit
''', b'GB')
        compare('comment_block_boundaries', '''- Load ( & "output" )
For Ef 2
(
##
(
)
(
##
- Echo ( & "A" )
)
For Ef 2
##
ignored
##
- Echo ( & "B" )
Exit
''', b'AAB')
        compare('nested_body_blank_lines', '''- Load ( & "output" )
For Ef 2
If True
# ignored between a control and its body

- Echo ( & "C" )
- Echo ( & "D" )
Exit
''', b'CCD')

        external = write(work / 'external.verysh', HEADER + b'''- Load ( & "output" , False )
Var String Name
Assign Name & "ref"
- Load ( @ Name , False )
- Echo ( $ Zero () )
Exit
''')
        check(run(HOST, external, cwd=work), b'7')
        check(run(external.with_suffix('.exe'), cwd=work), b'7')
        shutil.copy2(external.with_suffix('.exe'), clean / 'external.exe')
        missing = run(clean / 'external.exe', cwd=clean)
        assert missing.returncode == 1 and b'Cannot load' in missing.stderr
        results.append('external_dynamic_load')

        source = write(work / 'compile_only.verysh', HEADER + b'- Load ( & "output" )\n- Echo ( & "RUN" )\n')
        check(run(HOST, '--compile-only', source, cwd=work))
        check(run(source.with_suffix('.exe'), cwd=clean), b'RUN')
        results.append('compile_only')

        fixed = write(work / 'fixed_mode.verysh', '''# before the header

##
header comment
##
Var Bool Compile = True
Assign Compile False
- Load ( & "output" )
- Echo ( $ Compile )
''')
        check(run(HOST, fixed, cwd=work), b'False')
        shutil.copy2(fixed.with_suffix('.exe'), clean / 'fixed_mode.exe')
        check(run(clean / 'fixed_mode.exe', cwd=clean), b'False')
        interpreted = write(work / 'fixed_interpreted.verysh', '''Var Bool Compile = False
Assign Compile True
- Load ( & "output" )
- Echo ( $ Compile )
''')
        check(run(HOST, interpreted, cwd=work), b'True')
        assert not interpreted.with_suffix('.exe').exists()
        results.append('compile_header_fixed_at_start')

        for name, body, message in [
            ('dynamic_pack', HEADER + b'Var String S\nAssign S & "math"\n- Load ( @ S )\n', b'literal library name'),
            ('dynamic_flag', HEADER + b'Var Bool B\n- Load ( & "math" , B )\n', b'packing argument'),
            ('interpreted_pack', b'- Load ( & "math" , True )\n', b'packing requires compile mode'),
            ('bad_header', b'Var Bool Compile = Random\n', b'Compile header requires'),
            ('zero_division', HEADER + b'Var Int A\nAssign A / 1 0\n', b':3: Division by zero'),
            ('bad_reference', HEADER + b'- Load ( & "ref" )\n- Update ( 1 , 2 )\n', b'Variable expected'),
            ('missing_library', HEADER + b'- Load ( & "not-present" )\n', b'Cannot read'),
            ('wrong_architecture', HEADER + b'- Load ( & "wrong_arch" )\n', b'32-bit x86 PE image'),
        ]:
            source = write(work / f'{name}.verysh', body)
            result = run(HOST, source, cwd=work)
            assert result.returncode == 1 and message in result.stderr, (name, result.returncode, result.stderr)
            results.append(name)

        for prefix in (b'', HEADER):
            source = write(work / 'argument_order.verysh', prefix + b'- Load ( & "ref" )\n- First ( String & "bad" , Effect () )\n')
            result = run(HOST, source, cwd=work)
            assert result.returncode == 1 and result.stdout == b'' and b'Numeric value expected' in result.stderr
        results.append('argument_conversion_precedes_later_side_effects')

        # An interpreted, never-executed malformed expression remains harmless.
        source = write(work / 'unreachable.verysh', b'If False\n- /\nExit\n')
        check(run(HOST, source, cwd=work))
        # Compiler rejects before any script side effects, and never executes a stale EXE.
        source = write(work / 'stale.verysh', HEADER + b'- Load ( & "output" )\n- Echo ( & "OLD" )\n')
        check(run(HOST, source, cwd=work), b'OLD')
        old = source.with_suffix('.exe').read_bytes()
        source.write_bytes(HEADER + b'- Unknown (\n')
        failure = run(HOST, source, cwd=work)
        assert failure.returncode == 1 and failure.stdout == b'' and source.with_suffix('.exe').read_bytes() == old
        results.append('compile_failure_preserves_output')

        source = write(work / 'collision.verysh', HEADER + b'Exit\n')
        output = source.with_suffix('.exe')
        output.write_bytes(b'user file')
        result = run(HOST, source, cwd=work)
        assert result.returncode == 1 and b'unrelated output' in result.stderr and output.read_bytes() == b'user file'
        results.append('unrelated_output_preserved')

        # Checksum covers the machine-code payload before it is executable.
        image = bytearray((clean / 'arithmetic.exe').read_bytes())
        assert image[-52:-36] == MAGIC
        size = struct.unpack_from('<I', image, len(image) - 36)[0]
        start = len(image) - 52 - size
        image[start] ^= 1
        corrupt = write(clean / 'corrupt.exe', image)
        result = run(corrupt, cwd=clean)
        assert result.returncode == 1 and b'checksum mismatch' in result.stderr
        # Valid hash, malformed serialization: exercise bounds validation.
        image[start] ^= 1  # Restore the version before testing a different boundary.
        struct.pack_into('<I', image, start + 4, 0xFFFFFFFF)
        image[-32:] = hashlib.sha256(image[start:-52]).digest()
        malformed = write(clean / 'malformed.exe', image)
        result = run(malformed, cwd=clean)
        assert result.returncode == 1 and b'Invalid payload length' in result.stderr
        results.append('payload_corruption_and_bounds')

        source = write(work / 'cancel.verysh', HEADER + b'While True\n(\nVar Int X\n)\n')
        parent_process = subprocess.Popen([str(HOST), str(source)], cwd=work,
                                          stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
        owned_child = None
        try:
            deadline = time.monotonic() + 15
            while time.monotonic() < deadline and parent_process.poll() is None:
                owned_child = child_handle(parent_process.pid)
                if owned_child:
                    break
                time.sleep(0.02)
            assert owned_child, ('Compiled child was not observed', parent_process.poll())
            kernel, handle = owned_child
            kernel.WaitForSingleObject.argtypes = [W.HANDLE, W.DWORD]
            parent_process.kill()
            parent_process.wait(timeout=10)
            assert kernel.WaitForSingleObject(handle, 10000) == 0, 'Compiler cancellation orphaned its child'
            kernel.CloseHandle(handle)
            owned_child = None
        finally:
            if parent_process.poll() is None:
                parent_process.kill()
            if owned_child:
                kernel, handle = owned_child
                kernel.TerminateProcess.argtypes = [W.HANDLE, W.UINT]
                kernel.TerminateProcess(handle, 1)
                owned_child[0].CloseHandle(owned_child[1])
            parent_process.communicate(timeout=10)
        results.append('compiler_cancellation_owns_child')

    report = {'passed': results, 'count': len(results), 'recorded_modes': 3,
              'limits': ['No simulated keyboard/mouse input or speech actions exercised.']}
    (parent / 'native-check.json').write_text(json.dumps(report, indent=2), encoding='utf8')
    print(f'All {len(results)} native workflow scenarios PASS')


if __name__ == '__main__':
    main()
