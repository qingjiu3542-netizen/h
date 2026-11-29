#!/usr/bin/env python3
"""Execute production 16:9 wrappers against a standalone C mock adapter.
No generated production code, Apple runtime, device geometry or CI changes.
Run: python3 test-independent-16x9-runtime.py
"""
from pathlib import Path
import hashlib
import os
import re
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent
SOURCE = ROOT / 'FVIndependent16x9.inc'

def definition(source, signature):
    """Extract an exact definition, balancing C braces outside strings/comments."""
    start = source.index(signature)
    opening = source.index('{', start)
    if ';' in source[start:opening]:
        raise AssertionError('forward declaration instead of definition: ' + signature)
    token = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[{}]', re.S)
    depth = 0
    for match in token.finditer(source, opening):
        if match.group() == '{':
            depth += 1
        elif match.group() == '}':
            depth -= 1
            if depth == 0:
                return source[start:match.end()]
    raise AssertionError('unterminated definition: ' + signature)

def main():
    source = SOURCE.read_text()
    signatures = [
        'static int fvI169Enabled(', 'static int fvI169Main(',
        'static int fvI169RectOK(', 'static int fvI169Same(',
        'static int fvI169Frame(', 'static int fvI169Current(',
        'static void fvI169Restore(', 'static int fvI169Accepted(',
        'static long fvI169KeyboardOwner(', 'static Size fvI169ReferenceHook(',
    ]
    declarations = []
    for pattern in (
        r'static int fvI169Mode\s*=\s*-1;',
        r'static unsigned fvI169ReferenceCalls,fvI169ReferenceApplied,fvI169Epoch;',
        r'static _Thread_local int fvI169ReferenceBusy;',
    ):
        match = re.search(pattern, source)
        if not match:
            raise AssertionError('production declaration changed: ' + pattern)
        declarations.append(match.group())
    actual = '\n\n'.join(declarations + [definition(source, name) for name in signatures])
    install_signatures = ['static int fvI169Enabled(', 'static int fvI169Encoding(', 'static void install(']
    install_actual = '\n\n'.join([declarations[0]] + [definition(source, name) for name in install_signatures])
    cases = [('runtime', actual), ('runtime-install', install_actual)]
    with tempfile.TemporaryDirectory(prefix='fv-independent169-runtime-') as directory:
        for name, definitions in cases:
            fixture = (ROOT / ('test-independent-16x9-' + name + '.fixture')).read_text()
            assert fixture.count('/* ACTUAL_PRODUCTION_DEFINITIONS */') == 1
            generated = fixture.replace('/* ACTUAL_PRODUCTION_DEFINITIONS */', definitions)
            cfile, executable = Path(directory) / (name + '.c'), Path(directory) / name
            cfile.write_text(generated)
            command = shlex.split(os.environ.get('CC', 'cc'))
            command += ['-std=c11', '-Wall', '-Wextra', '-Werror', '-Wno-misleading-indentation',
                        '-pthread', '-I', str(ROOT), str(cfile), '-lm', '-o', str(executable)]
            subprocess.run(command, check=True)
            subprocess.run([str(executable)], check=True)
    print('PASS extracted unchanged production functions: ' + ', '.join(dict.fromkeys(signatures + install_signatures)))
    print('Source SHA256: ' + hashlib.sha256(source.encode()).hexdigest())
    print('Scope: real C wrapper/owner/restore logic; fake Objective-C adapters, not an iOS device test.')

if __name__ == '__main__':
    main()
