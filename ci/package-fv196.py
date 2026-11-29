from pathlib import Path
import ast,hashlib,json,plistlib,struct,subprocess,tempfile,zipfile
R=Path(__file__).resolve().parents[1]
status=json.loads((R/'ci/fv196-run.json').read_text())
COMMIT=subprocess.check_output(['git','rev-parse','HEAD'],cwd=R,text=True).strip()
assert status['head_sha']==COMMIT and status['conclusion']=='success'
ARCHIVE=Path(status['archive']);ARCHES=[('arm64',0),('arm64e',0x80000002)]
def sha(b):return hashlib.sha256(b).hexdigest()
assert sha(ARCHIVE.read_bytes())==status['sha256']
# Reuse only audited pure Mach-O verification functions, never execute the
# old safe-area packager or reuse any old artifact/source/version metadata.
module=ast.parse((R/'ci/package-safearea29.py').read_text())
functions=[n for n in module.body if isinstance(n,ast.FunctionDef) and n.name in ('signature','fat_slices')]
assert len(functions)==2
exec(compile(ast.Module(body=functions,type_ignores=[]),'signature-verifiers','exec'),globals())
MODE='independent-16x9';NAME='zzFVIndependentKeyboardRouteProbe'
with zipfile.ZipFile(ARCHIVE) as z:
 assert len(z.namelist())==len(set(z.namelist()))
 rows=json.loads(z.read('build-results.json'));manifest={(x['mode'],x['arch']):x['sha256'] for x in rows}
 assert len(rows)==len(manifest)==24
 for row in rows:assert sha(z.read(row['mode']+'-'+row['arch']+'.dylib'))==row['sha256']
 slices={};signed={}
 for arch,subtype in ARCHES:
  b=z.read(MODE+'-'+arch+'.dylib');assert sha(b)==manifest[(MODE,arch)]
  assert b'FV196 independent16x9=1 appAspect=16/9 keyboardReference=414x764 sceneDisplayWrites=0 viewGeometryWrites=0' in b
  assert '启用'.encode() in b and b'FVAspectMainEntry' in b and b'aspect16x9' in b
  assert all(k in b for k in (b'widthScale_withHeight',b'initWithFrame:',b'keyboardScreenReferenceSize',b'sourceSceneIdentityString'))
  assert b'I169 existing empty native container recovered=9/16' in b and b'runtime169Status037' in b
  assert all(k in b for k in (b'I169 SNAPSHOT version=0.1.37',b'I169 DISPATCH version=0.1.37',b'I169 ITEM version=0.1.37',b'I169 SNAPSHOT_END version=0.1.37',b'persistedOnly=1 liveSpringBoardReply=0'))
  assert b'I169 native ratio input accepted=9/16' in b and b'I169 KB reference prepared' in b
  for banned in (b'copyWithOverrideBounds:',b'setDisplayConfiguration:',b'setMaskedCorners:',b'setMasksToBounds:',b'setCornerRadius:',b'SA29 A1',b'KB app bridge',b'portrait real-event adapter installed',b'KB dock',b'_UIKeyboardLayerHostView',b'_UIKeyboardArbiter',b'UIKeyboardWillShowNotification',b'UIKeyboardWillChangeFrameNotification',b'FVIndependentKeyboard',b'setPeripheryInsets:',b'setSafeAreaInsets:'):
   assert banned not in b,banned
  assert b'dynamically looked up' not in z.read(MODE+'-'+arch+'-imports.txt')
  signed[arch]=signature(b,subtype);slices[arch]=b
 fat=z.read('FVIndependent-'+MODE+'.dylib');assert fat_slices(fat)==slices
 toolchain=z.read('toolchain.txt').decode()
package='com.yanchu.fv196';version='0.1.37'
out=R/(package+'_'+version+'_iphoneos-arm64e.deb')
control=f'''Package: {package}
Name: fv196
Version: {version}
Architecture: iphoneos-arm64e
Maintainer: yanchu
Section: Tweaks
Depends: com.be-huge.floating-view (>= 1.6.0-6), firmware (>= 16.1)
Conflicts: com.minis.floatingview.keyboard-host-route-test
Replaces: com.minis.floatingview.keyboard-host-route-test
Description: 增加fv16:9比例
'''
with tempfile.TemporaryDirectory() as td:
 stage=Path(td)/'stage';lib=stage/'Library/MobileSubstrate/DynamicLibraries';deb=stage/'DEBIAN';lib.mkdir(parents=True);deb.mkdir()
 (deb/'control').write_text(control)
 (lib/(NAME+'.dylib')).write_bytes(fat)
 plist=plistlib.dumps({'Filter':{'Bundles':['com.apple.springboard','com.apple.Preferences']}})
 (lib/(NAME+'.plist')).write_bytes(plist)
 candidate=Path(td)/out.name
 subprocess.run(['dpkg-deb','--root-owner-group','-Zgzip','-b',str(stage),str(candidate)],check=True)
 check=Path(td)/'check';subprocess.run(['dpkg-deb','-R',str(candidate),str(check)],check=True)
 expected={str(p.relative_to(stage)):p.read_bytes() for p in stage.rglob('*') if p.is_file()}
 actual={str(p.relative_to(check)):p.read_bytes() for p in check.rglob('*') if p.is_file()}
 assert expected==actual and len(actual)==3
 assert plistlib.loads(actual['Library/MobileSubstrate/DynamicLibraries/'+NAME+'.plist'])=={'Filter':{'Bundles':['com.apple.springboard','com.apple.Preferences']}}
 assert fat_slices(actual['Library/MobileSubstrate/DynamicLibraries/'+NAME+'.dylib'])==slices
 for arch,subtype in ARCHES:assert signature(slices[arch],subtype)==signed[arch]
 for field,value in [('Package',package),('Name','fv196'),('Version',version),('Description','增加fv16:9比例'),('Architecture','iphoneos-arm64e')]:
  assert subprocess.check_output(['dpkg-deb','-f',str(candidate),field],text=True).strip()==value
 listing=subprocess.check_output(['dpkg-deb','-c',str(candidate)],text=True)
 assert all('root/root' in line for line in listing.splitlines())
 out.write_bytes(candidate.read_bytes())
evidence={'commit':COMMIT,'ci':status,'package':package,'name':'fv196','description':'增加fv16:9比例','version':version,'deb':{'path':str(out),'bytes':out.stat().st_size,'sha256':sha(out.read_bytes())},'slices':signed,'verified_manifest_entries':len(rows),'filter_bundles':['com.apple.springboard','com.apple.Preferences'],'toolchain':toolchain,'device_validation':False,'independent_16x9_native_input':True,'keyboard_reference_getter_candidate':True,'keyboard_reference_portrait':[414,764],'keyboard_reference_landscape':[764,414],'additional_keyboard_offsets':False,'view_geometry_hooks':False,'scene_display_reference_changed':False,'global_screen_or_physical_resolution_changed':False,'window_ratio_above_enable_row':True,'new_mode_preference':'aspect16x9','legacy_preference_migrated':False,'mode_change_requires_respring':True,'captures_existing_empty_native_container':True,'runtime_status_in_settings':True,'actual_device_ratio_fix_confirmed':False,'diagnostic_enable_replays_current_state':True,'diagnostic_geometry_mutations':False,'diagnostics_default':False,'confirmed_keyboard_reference_consumption':False}
(R/'ci/fv196-delivery-evidence.json').write_text(json.dumps(evidence,ensure_ascii=False,indent=2)+'\n')
print(json.dumps(evidence['deb'],ensure_ascii=False));print('PASS exact source Apple artifact, all 24 manifests, signed original arm64/arm64e slices, exact payload/filter/control. Device behavior not verified.')
