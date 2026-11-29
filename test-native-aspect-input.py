from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parent
s=(R/'FVIndependent16x9.inc').read_text()
def function(name):
 p=s.index('static ',s.index(name)-20);a=s.index('{',p);depth=1;i=a+1
 while depth:
  depth+=(s[i]=='{')-(s[i]=='}');i+=1
 return s[p:i]
# Definitions, not forward declarations.
def definition(signature):
 p=s.index(signature);a=s.index('{',p);depth=1;i=a+1
 while depth:
  depth+=(s[i]=='{')-(s[i]=='}');i+=1
 return s[p:i]
body=(R/'test-native-aspect-input.fixture').read_text().replace('@@ACTUAL_ENCODING@@',definition('static int fvI169Encoding(')).replace('@@ACTUAL_HOOK@@',definition('static int fvI169Hook(Class cls,'))
with tempfile.TemporaryDirectory(prefix='fv-native169-') as t:
 p=Path(t)/'test.c';exe=Path(t)/'test';p.write_text(body)
 subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-I',str(R),str(p),'-lm','-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
# No private Swift call, fixed file offset, frame/layout/gesture/keyboard-notification hooks.
native=(R/'FVNativeAspectInput.inc').read_text()
for banned in ('0xb7d58','0xabd58','setFrame:','setBounds:','setTransform:','layoutSubviews','onResizeEvent:', 'UIKeyboardWill','mainBounds='):
 assert banned not in native,banned
assert 'ivar_getOffset(field)' in native and 'class_getInstanceSize' in native
assert 'fvN169Ready()' in s and 'fvI169Mode=enabled()?1:0' in s
print('PASS native input boundary: runtime offsets only; image/type/ownership guards; no window geometry, gestures or keyboard notification interception')
