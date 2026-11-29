from pathlib import Path
import subprocess, struct, json, hashlib
R=Path(__file__).resolve().parents[1]; B=R/'out'; B.mkdir(exist_ok=True)
def run(*args):
 print('+',*map(str,args),flush=True)
 subprocess.run(list(map(str,args)),cwd=R,check=True)
def capture(*args):
 return subprocess.check_output(list(map(str,args)),cwd=R,text=True).strip()
sdk=capture('xcrun','--sdk','iphoneos','--show-sdk-path')
(B/'toolchain.txt').write_text(capture('xcodebuild','-version')+'\n'+capture('xcrun','clang','--version')+'\nSDK: '+sdk+'\n')
for test in ('test-first-mount','test-first-presentation','test-restore','test-keyboard-avoidance','test-ratio-activation','test-keyboard-mode','test-presentation-commit','test-keyboard-dock','test-keyboard-native-flags','test-keyboard-app-frame','test-keyboard-native-layout','test-keyboard-measured','test-keyboard-first-event','test-keyboard-app-status','test-keyboard-host-route','test-keyboard-orientation','test-keyboard-view-placement','test-independent-16x9'):
 exe=B/test
 run('xcrun','clang','-std=c11','-Wall','-Wextra','-Werror',R/(test+'.c'),'-o',exe)
 run(exe)
run('python3',R/'test-host-corners.py')
run('python3',R/'test-keyboard-inner-native.py')
run('python3',R/'test-main-ratio-order.py')
run('python3',R/'test-layout-only.py')
run('python3',R/'test-native-aspect-input.py')
run('python3',R/'test-native-aspect-startup.py')
run('python3',R/'test-native-aspect-recovery.py')
run('python3',R/'test-independent-16x9-shipping.py')
run('python3',R/'test-independent-16x9-runtime.py')
run('python3',R/'test-host-corners.py')
run('python3',R/'test-display-reference.py')
run('python3',R/'test-diagnostics-gate.py')
run('python3',R/'test-independent-diagnostics.py')
run('python3',R/'test-scene-commit-reentry.py')
run('python3',R/'test-scene-settings-freshness.py')
run('python3',R/'test-keyboard-native-adapter.py')
run('python3',R/'test-keyboard-app-forwarding.py')
run('python3',R/'test-keyboard-app-filter.py')
run('python3',R/'test-keyboard-app-ticket-path.py')
run('python3',R/'test-keyboard-native-layout-hooks.py')
run('python3',R/'test-keyboard-ticket-open.py')
run('python3',R/'test-keyboard-measured-adapter.py')
run('python3',R/'test-keyboard-first-event-adapter.py')
run('python3',R/'test-keyboard-first-event-hooks.py')
run('python3',R/'test-keyboard-app-status.py')
run('python3',R/'test-keyboard-host-route-hooks.py')
run('python3',R/'test-keyboard-host-route-uihost.py')
run('python3',R/'test-keyboard-host-route-segments.py')
run('python3',R/'test-fullscreen-safety.py')
for test in ('test-keyboard-host-route-abi.py','test-keyboard-host-route-correlation.py','test-keyboard-host-route-iav.py','test-host-route-log.py','test-scene-safearea.py','test-scene-safearea-field.py','test-scene-safearea-policy.py'):
 run('python3',R/test)
summary=[]
for mode in ('independent-16x9','layout-only','baseline','probe','first-mount','keyboard-experiment','keyboard-geometry-probe','keyboard-dock-experiment','portrait-avoidance-experiment','keyboard-app-avoidance','host-route-probe','host-safearea-experiment'):
 for arch in ('arm64','arm64e'):
  out=B/(mode+'-'+arch+'.dylib')
  flags={'independent-16x9':['-fexceptions','-DFV_INDEPENDENT_16X9=1'],
          'layout-only':['-fexceptions','-DFV_LAYOUT_ONLY=1','-DFV_FIRST_MOUNT_MODE=1','-DFV_COMPLETE_MODE=1'],
         'probe':['-DFV_FIRST_PRESENTATION_PROBE=1'],
         'first-mount':['-DFV_DIRECT_ENTRY=1','-DFV_FIRST_MOUNT_MODE=1'],
         'keyboard-experiment':['-DFV_FIRST_MOUNT_MODE=1','-DFV_COMPLETE_MODE=1','-DFV_KEYBOARD_AVOIDANCE=1'],
         'keyboard-geometry-probe':['-DFV_FIRST_MOUNT_MODE=1','-DFV_COMPLETE_MODE=1','-DFV_KEYBOARD_GEOMETRY_PROBE=1'],
         'keyboard-dock-experiment':['-DFV_FIRST_MOUNT_MODE=1','-DFV_COMPLETE_MODE=1','-DFV_KEYBOARD_GEOMETRY_PROBE=1','-DFV_KEYBOARD_DOCK_EXPERIMENT=1'],
         'portrait-avoidance-experiment':['-DFV_FIRST_MOUNT_MODE=1','-DFV_COMPLETE_MODE=1','-DFV_KEYBOARD_GEOMETRY_PROBE=1','-DFV_KEYBOARD_DOCK_EXPERIMENT=1','-DFV_KEYBOARD_APP_AVOIDANCE_BRIDGE=1'],
         'host-route-probe':['-fexceptions','-DFV_FIRST_MOUNT_MODE=1','-DFV_COMPLETE_MODE=1','-DFV_KEYBOARD_GEOMETRY_PROBE=1','-DFV_KEYBOARD_DOCK_EXPERIMENT=1','-DFV_KEYBOARD_HOST_ROUTE_PROBE=1'],
         'host-safearea-experiment':['-fexceptions','-DFV_FIRST_MOUNT_MODE=1','-DFV_COMPLETE_MODE=1','-DFV_KEYBOARD_GEOMETRY_PROBE=1','-DFV_KEYBOARD_DOCK_EXPERIMENT=1','-DFV_KEYBOARD_HOST_ROUTE_PROBE=1','-DFV_SCENE_SAFEAREA_EXPERIMENT=1'],
         'keyboard-app-avoidance':['-fexceptions'],
         'baseline':['-DFV_DIRECT_ENTRY=1']}[mode]
  source=R/('FVKeyboardAppAvoidance.c' if mode=='keyboard-app-avoidance' else 'FVIndependent.c')
  run('xcrun','--sdk','iphoneos','clang','-arch',arch,'-isysroot',sdk,
      '-miphoneos-version-min=14.0','-dynamiclib','-fPIC','-O2','-g',
      '-Werror=implicit-function-declaration',*flags,source,
      '-framework','Foundation','-framework','CoreFoundation','-lobjc','-Wl,-undefined,error',
      '-Wl,-install_name,@rpath/FVIndependent-'+mode+'.dylib','-o',out)
  data=out.read_bytes();magic,cpu,sub=struct.unpack_from('<III',data)
  assert magic==0xfeedfacf and cpu==0x100000c
  assert sub&0xffffff==(2 if arch=='arm64e' else 0),(arch,hex(sub))
  # No header edits, cross-architecture fallback, or dynamic-lookup imports.
  report=capture('xcrun','otool','-hv',out)+'\n'+capture('xcrun','otool','-L',out)+'\n'+capture('xcrun','otool','-l',out)
  (B/(mode+'-'+arch+'-macho.txt')).write_text(report)
  symbols=capture('xcrun','nm','-m','-u',out)
  assert 'dynamically looked up' not in symbols,symbols
  (B/(mode+'-'+arch+'-imports.txt')).write_text(symbols+'\n')
  run('codesign','--force','--sign','-','--timestamp=none',out)
  run('codesign','--verify','--strict','--verbose=2',out)
  summary.append({'mode':mode,'arch':arch,'subtype':hex(sub),'sha256':hashlib.sha256(out.read_bytes()).hexdigest()})
 run('xcrun','lipo','-create',B/(mode+'-arm64.dylib'),B/(mode+'-arm64e.dylib'),'-output',B/('FVIndependent-'+mode+'.dylib'))
 run('xcrun','lipo','-info',B/('FVIndependent-'+mode+'.dylib'))
(B/'build-results.json').write_text(json.dumps(summary,indent=2)+'\n')
(B/'NOT-FOR-INSTALLATION.txt').write_text('Apple toolchain validation artifacts only. No deb or runtime repair claim. First-frame client relayout, landscape integration, keyboard avoidance and device loading remain unverified.\n')
print('PASS Apple build and CPU subtype checks. No deb generated.',flush=True)
