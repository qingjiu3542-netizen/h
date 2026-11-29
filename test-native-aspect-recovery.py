#!/usr/bin/env python3
"""Compile actual native recovery with an independent mock runtime; no source edits."""
from pathlib import Path
import os
import re
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent

def definition(source, name):
    # Skip declarations and balance C tokens, not braces inside strings/comments.
    match = re.search(r'^static [^\n;{]*\b' + re.escape(name) + r'\([^;{]*\)\s*\{', source, re.M)
    if not match:
        raise AssertionError('production definition missing: ' + name)
    depth = 0
    token = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[{}]', re.S)
    start = source.index('{', match.start())
    for item in token.finditer(source, start):
        if item.group() == '{':
            depth += 1
        elif item.group() == '}':
            depth -= 1
            if not depth:
                return source[match.start():item.end()]
    raise AssertionError('unbalanced production function: ' + name)

native = (ROOT / 'FVNativeAspectInput.inc').read_text()
main = (ROOT / 'FVIndependent16x9.inc').read_text()
recovery = (ROOT / 'FVNativeAspectRecovery.inc').read_text()
# These are compiled verbatim by the include below, never modelled in the fixture.
for name in ('fvN169ExtraOffset', 'fvN169KnownEmpty', 'fvN169RecoverEmpty',
             'fvN169WillWindowHook', 'fvN169DidWindowHook',
             'fvN169WalkExisting', 'fvN169DiscoverExisting'):
    definition(recovery, name)
input_names = ['fvN169ImageTrusted', 'fvN169Offset', 'fvN169Read', 'fvN169Owned']
if re.search(r'^static int fvN169ImageHeaderTrusted\(', native, re.M):
    input_names.insert(0, 'fvN169ImageHeaderTrusted')
actual = '\n\n'.join(definition(native, name) for name in input_names)
actual += '\n\n' + '\n\n'.join(definition(main, name) for name in (
    'fvI169Encoding', 'fvI169Hook', 'fvI169RectOK'))
fixture = (ROOT / 'test-native-aspect-recovery.fixture').read_text()
assert fixture.count('@@ACTUAL_INPUT_AND_HOOKS@@') == 1
body = fixture.replace('@@ACTUAL_INPUT_AND_HOOKS@@', actual)
with tempfile.TemporaryDirectory(prefix='fv-native-recovery-') as tmp:
    source = Path(tmp) / 'test.c'
    executable = Path(tmp) / 'test'
    source.write_text(body)
    subprocess.run(shlex.split(os.environ.get('CC', 'cc')) + [
        '-std=c11', '-O0', '-Wall', '-Wextra', '-Werror',
        '-Wno-cast-function-type', '-Wno-misleading-indentation', '-I', str(ROOT),
        str(source), '-lm', '-o', str(executable)], check=True)
    subprocess.run([str(executable)], check=True)
