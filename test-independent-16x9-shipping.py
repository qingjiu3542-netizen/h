from pathlib import Path
import ast,subprocess
R=Path(__file__).resolve().parent
flags=None
for node in ast.walk(ast.parse((R/'ci/apple-build.py').read_text())):
 if isinstance(node,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='flags' for t in node.targets):
  flags=ast.literal_eval(node.value.value if isinstance(node.value,ast.Subscript) else node.value)
assert flags['independent-16x9']==['-fexceptions','-DFV_INDEPENDENT_16X9=1']
package=ast.parse((R/'ci/package-fv196.py').read_text());values={}
for node in ast.walk(package):
 if isinstance(node,ast.Assign) and isinstance(node.value,ast.Constant):
  for t in node.targets:
   if isinstance(t,ast.Name):values[t.id]=node.value.value
assert values['MODE']=='independent-16x9' and values['version']=='0.1.37'
command=['clang','-E','-P','-DFV_INDEPENDENT_16X9=1']
r=subprocess.run(command+['FVIndependent.c'],cwd=R,capture_output=True,text=True);assert r.returncode==0,r.stderr
for banned in ('fvGApply','fvKDInstall','fvKGPInstall','fvGCApply','fvKeyboardDockPlan','setDisplayConfiguration:','copyWithOverrideBounds:','UIKeyboardWillShowNotification','UIKeyboardWillChangeFrameNotification','setBounds:','setTransform:','setCenter:','setMaskedCorners:','setPeripheryInsets:','setSafeAreaInsets:'):
 assert banned not in r.stdout,banned
for expected in ('aspect16x9','widthScale_withHeight','keyboardScreenReferenceSize','sourceSceneIdentityString','fvN169Install','fvN169Ready'):
 assert expected in r.stdout,expected
for macro in ('FV_LAYOUT_ONLY','FV_COMPLETE_MODE','FV_FIRST_MOUNT_MODE','FV_KEYBOARD_AVOIDANCE','FV_KEYBOARD_GEOMETRY_PROBE','FV_KEYBOARD_DOCK_EXPERIMENT','FV_KEYBOARD_HOST_ROUTE_PROBE','FV_KEYBOARD_APP_AVOIDANCE_BRIDGE','FV_SCENE_SAFEAREA_EXPERIMENT'):
 q=subprocess.run(command+['-D'+macro+'=1','FVIndependent.c'],cwd=R,capture_output=True,text=True)
 assert q.returncode!=0 and 'forbids the legacy window geometry' in q.stderr,macro
print('PASS actual independent shipping preprocessing: native ratio input + local getter only; no view geometry, notification, display/safe-area/corner backends; nine conflicting legacy flags rejected')
print('NOTE: preprocessing and local getter candidates are not proof of remote keyboard consumption or device/UI behavior')
