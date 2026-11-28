from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parent
p=R/'FVKeyboardDock.inc';s=p.read_text()
marker=' if(mode==FVKAOriginalModeUnknown)return;'
start=s.index(marker)+len(marker)
outer=' if(mode==FVKAOriginalModeOuter){'
end=s.index(outer,start)
guard=s[start:end]
assert 'fvKDReport("KB dock inner: legacy lift disabled; original geometry retained");return;' in guard
assert guard.count('if(mode==FVKAOriginalModeInner)')==1
assert not any(x in guard for x in ('fvGSetTransform','fvGSetCenter','setFrame:','setBounds:','reservedLogicalHeight','setPeripheryInsets'))
# The layer's prior add-on transform is restored before this mode gate, and
# stale mount/scene work is rejected before we return to native inner layout.
fn=s[s.index('static void fvKDDock(id work){'):s.index('\nstatic void fvKDRestoreLayersForHost',s.index('static void fvKDDock(id work){'))]
assert fn.index('fvKDRestore(layer);') < fn.index('if(!fvKDCurrent(work,parent,window))return;',fn.index('fvKDRestore(layer);')) < fn.index('if(mode==FVKAOriginalModeUnknown)return;') < fn.index(outer)
# The outer keyboard path must be byte-identical to the last shipped baseline.
base=subprocess.check_output(['git','show','HEAD:FVKeyboardDock.inc'],cwd=R,text=True)
def outer_tail(text):
 f=text.index('static void fvKDDock(id work){')
 a=text.index(outer,f)
 b=text.index('\nstatic void fvKDRestoreLayersForHost',a)
 return text[a:b]
assert outer_tail(s)==outer_tail(base)
# Compile and execute the exact production guard block, with only its logger mocked.
code='''#include <assert.h>\n#include <string.h>\nenum { FVKAOriginalModeUnknown=0, FVKAOriginalModeInner=1, FVKAOriginalModeOuter=2 };\nstatic int reports,fellThrough; static const char *last;\nstatic void fvKDReport(const char *s){reports++;last=s;}\nstatic void run(int mode){\n'''+guard+''' fellThrough++;\n}\nint main(void){\n reports=fellThrough=0;run(FVKAOriginalModeInner);assert(reports==1&&fellThrough==0);assert(!strcmp(last,\"KB dock inner: legacy lift disabled; original geometry retained\"));\n reports=fellThrough=0;run(FVKAOriginalModeOuter);assert(reports==0&&fellThrough==1);\n reports=fellThrough=0;run(FVKAOriginalModeUnknown);assert(reports==0&&fellThrough==1);\n}\n'''
with tempfile.TemporaryDirectory(prefix='fv-inner-native-') as td:
 c=Path(td)/'test.c';exe=Path(td)/'test';c.write_text(code)
 subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror',str(c),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
assert 'fvKDRecordMeasuredKeys(host,fvKDKeys,logical,version,fvKDKeysStamp)' in fn
assert 'fvKDPublishHost(host)' in fn
print('PASS actual inner-keyboard guard: owned lift is restored then disabled; outer path unchanged; no inset/Scene mutation')
print('PASS existing avoidance-ticket publication remains intact; static/runtime-mock only, device placement still requires user test')
