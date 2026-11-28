from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parent
s=(R/'FVIndependent.c').read_text()
fn='static U fvRatioMainInsertIndex'
a=s.index(fn);b=s.index('\nstatic id mergedSpecs',a);helper=s[a:b].strip()
m=s[b+1:s.index('\nstatic id integratedSpecs',b)]
assert 'U count=(U)SEND(original,"count"),at=count,enableAt=count;' in m
assert 'if(same(SEND(x,"name"),"启用"))enableAt=i;' in m
assert 'at=fvRatioMainInsertIndex(count,enableAt,at);' in m
assert m.index('for(U i=0;i<count;i++)') < m.index('at=fvRatioMainInsertIndex(count,enableAt,at);') < m.index('mutableCopy')
assert 'if(same(SEND(x,"name"),"浮窗设置")' in m
assert 'FVAspectMainEntry' in m and 'insertObject:atIndex:' in m
assert 'preferenceSpecifierNamed:target:set:get:detail:cell:edit:' in m
code='''#include <assert.h>\ntypedef unsigned long U;\n'''+helper+'''\nint main(void){\n assert(fvRatioMainInsertIndex(12,2,9)==2);\n assert(fvRatioMainInsertIndex(12,0,9)==0);\n assert(fvRatioMainInsertIndex(12,12,9)==9);\n assert(fvRatioMainInsertIndex(12,12,12)==12);\n}\n'''
with tempfile.TemporaryDirectory(prefix='fv-ratio-row-') as td:
 c=Path(td)/'test.c';exe=Path(td)/'test';c.write_text(code)
 subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror',str(c),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
print('PASS actual insertion-index helper: window ratio precedes enable when present, fallback retained otherwise')
print('PASS main preference duplicate guard, enable lookup, fallback anchor, and insertion wiring')
