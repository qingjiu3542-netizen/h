from pathlib import Path
import ast,subprocess
R=Path(__file__).resolve().parent
src=(R/'ci/apple-build.py').read_text();tree=ast.parse(src)
flags=None
for node in ast.walk(tree):
 if isinstance(node,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='flags' for t in node.targets):
  value=node.value.value if isinstance(node.value,ast.Subscript) else node.value
  flags=ast.literal_eval(value);break
assert flags and flags['layout-only']==['-fexceptions','-DFV_LAYOUT_ONLY=1','-DFV_FIRST_MOUNT_MODE=1','-DFV_COMPLETE_MODE=1']
assert not any('FV_KEYBOARD_' in x or 'FV_SCENE_SAFEAREA' in x for x in flags['layout-only'])
p=(R/'FVIndependent.c').read_text();assert '#error FV_LAYOUT_ONLY forbids keyboard hooks and input geometry experiments' in p
assert 'fv196：固定逻辑画布 414×764' in p and 'str("414×764")' in p
assert 'at=fvRatioMainInsertIndex(count,enableAt,at);' in p and 'if(same(SEND(x,"name"),"启用"))enableAt=i;' in p
first=(R/'FVFirstMountCore.h').read_text();display=(R/'FVDisplayReference.inc').read_text();geometry=(R/'FVGeometry.inc').read_text()
assert '*outWidth=landscape?764.0:414.0;' in first and '*outHeight=landscape?414.0:764.0;' in first
assert 'landscape?764:414,landscape?414:764' in display
assert 'fvGComputeVirtual(baseWidth,displayWidth,414.0/764.0,&vg)' in geometry
life=(R/'FVLifecycle.inc').read_text();geo=(R/'FVGeometry.inc').read_text();assert life.count('#ifdef FV_KEYBOARD_AVOIDANCE')>=1 and geo.count('#ifdef FV_KEYBOARD_AVOIDANCE')>=2
# Preprocess the actual shipping mode: keyboard notification/private hooks must vanish.
r=subprocess.run(['clang','-E','-P','-DFV_LAYOUT_ONLY=1','-DFV_FIRST_MOUNT_MODE=1','-DFV_COMPLETE_MODE=1','FVIndependent.c'],cwd=R,capture_output=True,text=True)
assert r.returncode==0,r.stderr[-3500:]
conflict=subprocess.run(['clang','-E','-P','-DFV_LAYOUT_ONLY=1','-DFV_KEYBOARD_AVOIDANCE=1','FVIndependent.c'],cwd=R,capture_output=True,text=True)
assert conflict.returncode!=0 and 'forbids keyboard hooks' in conflict.stderr
for forbidden in ('UIKeyboardWillShowNotification','UIKeyboardWillChangeFrameNotification','_UIKeyboardLayerHostView','_UIKeyboardArbiter','_UIRemoteKeyboards','FVIndependentKeyboardDockObserverV1','FVIndependentKeyboardObserverV2','fvKeyboardDockPlan','fvKGPInstall','fvKDInstall'):
 assert forbidden not in r.stdout,forbidden
print('PASS 414x764 logical geometry, Scene display reference, and ratio row above enable')
print('PASS exact shipping flags exclude keyboard/safe-area experiments; preprocessed image contains no keyboard hooks or dock/avoidance plan')
print('NOTE: launcher-owned native keyboard behavior is untouched; this is preprocessing evidence, not device/UI proof')
