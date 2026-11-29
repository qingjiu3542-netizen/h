#!/usr/bin/env python3
"""Host-only, read-only diagnostics tests using unchanged current production C.
Run: python3 test-independent-diagnostics.py (always GCC AND Clang).
Only runtime/getters/data/queue/log sinks are adapted; no device or hook claims.
"""
from pathlib import Path
import hashlib
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent


def definition(source, signature):
    start = source.index(signature)
    opening = source.index('{', start)
    if ';' in source[start:opening]:
        raise AssertionError('not a definition: ' + signature)
    tokens = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[{}]', re.S)
    depth = 0
    for token in tokens.finditer(source, opening):
        if token.group() == '{':
            depth += 1
        elif token.group() == '}':
            depth -= 1
            if not depth:
                return source[start:token.end()]
    raise AssertionError('unclosed: ' + signature)


def wiring(main_source, independent, diagnostics):
    callback = definition(main_source, 'static void fvDiagnosticNotification(')
    branch = re.search(r'#ifdef FV_INDEPENDENT_16X9(.*?)#else', callback, re.S).group(1)
    assert 'fvI169DiagnosticRequest();' in branch and 'fvDiagnosticRefresh' not in branch
    observe = definition(main_source, 'static void fvDiagnosticObserve(')
    assert re.search(r'if\s*\(fvDiagnosticsOn\(\)\)\s*fvI169DiagnosticRequest\(\)', observe)
    writer = definition(main_source, 'static void fvDiagnosticWrite(')
    assert '#ifdef FV_INDEPENDENT_16X9\n fvI169DiagnosticRequest();' in writer
    assert 'fv196 0.1.37' in main_source and 'runtime169Status037' in main_source
    assert 'runtime169Status037' in diagnostics and 'runtime169Status036' not in diagnostics
    assert '#include "FVIndependent16x9Diagnostics.inc"' in independent
    code = re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"', '', diagnostics, flags=re.S)
    forbidden = r'\b(?:install|fvN169Install|fvN169InstallRecovery|fvN169RecoverEmpty|fvI169Prepare|fvI169Restore|fvN169Publish|setrect|objc_setAssociatedObject|class_replaceMethod)\s*\('
    assert not re.search(forbidden, code), 'diagnostics calls mutation/install/recovery'
    assert not re.search(r'\bfvI169Mode\s*=(?!=)', code), 'diagnostics writes mode'
    assert not re.search(r'"(?:set[^"\n]*:|removeObjectForKey:|addSubview:|updateSettings:)[^"\n]*"', diagnostics)
    assert 'installTerminal=' in diagnostics and 'adapterInstalled=' not in diagnostics
    assert 'char line[1536];' in diagnostics
    print('PASS static wiring: Darwin Request-only; Observe/Write trigger; 037 version/key; no mutation calls/selectors/mode writes; terminal label and 1536 buffer.')


def main():
    paths = ['FVIndependent.c', 'FVIndependent16x9.inc', 'FVIndependent16x9Diagnostics.inc']
    texts = {name: (ROOT / name).read_text() for name in paths}
    main_source, independent = texts[paths[0]], texts[paths[1]]
    wiring(main_source, independent, texts[paths[2]])
    definitions = '\n\n'.join([
        definition(main_source, 'static int fvDiagnosticsOn('),
        definition(main_source, 'static void fvDiagnosticRefresh('),
        definition(main_source, 'static void fvDiagnosticNotification('),
        definition(independent, 'static int fvI169Main('),
        definition(independent, 'static int fvI169RectOK('),
    ])
    assert '#include "FVIndependent16x9Diagnostics.inc"' in independent
    fixture = (ROOT / 'test-independent-diagnostics.fixture').read_text()
    marker = '/* ACTUAL_PRODUCTION_DEFINITIONS */'
    assert fixture.count(marker) == 1
    with tempfile.TemporaryDirectory(prefix='fv-independent-diagnostics-') as directory:
        temporary = Path(directory)
        # Snapshot current real source, not rewritten diagnostics or a stale fixture copy.
        (temporary / paths[2]).write_text(texts[paths[2]])
        unit = temporary / 'diagnostics.c'
        unit.write_text(fixture.replace(marker, definitions))
        for compiler in ('gcc', 'clang'):
            binary = shutil.which(compiler)
            if not binary:
                raise SystemExit('Required strict compiler missing: ' + compiler)
            executable = temporary / compiler
            command = [binary, '-std=c11', '-Wall', '-Wextra', '-Werror',
                       '-Wno-misleading-indentation', '-pedantic', '-pthread',
                       str(unit), '-lm', '-o', str(executable)]
            print('COMPILE ' + ' '.join(command), flush=True)
            subprocess.run(command, check=True)
            subprocess.run([str(executable)], check=True)
    for name, text in texts.items():
        print('SHA256 ' + name + ' ' + hashlib.sha256(text.encode()).hexdigest())
    for name, text in texts.items():
        if (ROOT / name).read_text() != text:
            raise AssertionError('Production changed during run; rerun against latest: ' + name)
    print('PASS: unchanged production diagnostics + actual refresh/Darwin callback/main/rect validator; GCC and Clang.')
    print('Limits: mock Objective-C getters, class trust/storage/canonical/baseline inputs and deterministic main queue; not iOS/Foundation/real Darwin delivery or device geometry.')


if __name__ == '__main__':
    main()
