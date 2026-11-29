/* Independent 16:9 experiment. No legacy FVGeometry, displayConfiguration
 * mutation, view-frame/layout hooks, keyboard notifications or custom avoidance.
 * Only the owned App Scene frame is changed, before the original mount runs.
 * Whether the original floatingView presents this Scene at 16:9 needs a device.
 */
#ifndef FV_INDEPENDENT_16X9_INCLUDED
#define FV_INDEPENDENT_16X9_INCLUDED 1
#include "FVIndependent16x9Core.h"
extern id objc_getAssociatedObject(id,const void*);
extern void objc_setAssociatedObject(id,const void*,id,U);
static char fvI169StateKey,fvI169BusyKey;
static id fvI169Hosts;
static IMP fvI169AddOriginal,fvI169SuperviewOriginal,fvI169WindowOriginal,fvI169DidWindowOriginal,fvI169ReferenceOriginal;
static int fvI169Installed,fvI169Attempts,fvI169ReferenceInstalled;
static int fvI169Mode=-1;
static int fvI169Enabled(void){return fvI169Mode==1;}
static int fvI169Hook(Class,const char *,IMP,IMP *,const char *);
static unsigned fvI169ReferenceCalls,fvI169ReferenceApplied,fvI169Epoch;
static _Thread_local int fvI169ReferenceBusy;
static int fvI169Encoding(const char *actual,const char *expected){
 if(!actual||!expected)return 0;
 char out[192];unsigned n=0;int depth=0;
 for(;*actual;actual++){
  char c=*actual;if(!depth&&c>='0'&&c<='9')continue;
  if(n+1>=sizeof(out))return 0;
  out[n++]=c;
  if(c=='{')depth++;else if(c=='}'){if(!depth)return 0;depth--;}
 }
 out[n]=0;return depth==0&&!__builtin_strcmp(out,expected);
}
static int fvI169ABI(id object,const char *name,const char *encoding){
 Method m=object?class_getInstanceMethod(object_getClass(object),S(name)):0;
 return m&&fvI169Encoding(method_getTypeEncoding(m),encoding);
}
static id fvI169Object(id object,const char *name){return fvI169ABI(object,name,"@@:")?SEND(object,name):0;}
extern int pthread_main_np(void);
static int fvI169Main(void){return pthread_main_np()!=0;}
static int fvI169RectOK(Rect r){return __builtin_isfinite(r.origin.x)&&__builtin_isfinite(r.origin.y)&&
 __builtin_isfinite(r.size.width)&&__builtin_isfinite(r.size.height)&&r.size.width>0&&r.size.height>0&&
 fabs(r.origin.x)<1000000&&fabs(r.origin.y)<1000000&&r.size.width<1000000&&r.size.height<1000000;}
static int fvI169Same(Rect a,Rect b){return fabs(a.origin.x-b.origin.x)<0.001&&fabs(a.origin.y-b.origin.y)<0.001&&
 fabs(a.size.width-b.size.width)<0.001&&fabs(a.size.height-b.size.height)<0.001;}
static int fvI169Frame(id object,Rect *out){
 if(!fvI169ABI(object,"frame","{CGRect={CGPoint=dd}{CGSize=dd}}@:"))return 0;
 *out=rect(object,"frame");return fvI169RectOK(*out);
}
static long fvI169Orientation(id settings){return fvI169ABI(settings,"interfaceOrientation","q@:")?
 ((long(*)(id,SEL))objc_msgSend)(settings,S("interfaceOrientation")):0;}
static id fvI169Get(id state,const char *key){return SEND(state,"objectForKey:",str(key));}
static void fvI169Put(id state,const char *key,id value){SEND(state,"setObject:forKey:",value,str(key));}
static id fvI169Box(Rect r){return ((id(*)(id,SEL,Rect))objc_msgSend)(objc_getClass("NSValue"),S("valueWithCGRect:"),r);}
static Rect fvI169Unbox(id state,const char *key){return rect(fvI169Get(state,key),"CGRectValue");}
static void fvI169Pointer(id state,const char *key,id object){fvI169Put(state,key,SEND(objc_getClass("NSValue"),"valueWithPointer:",object));}
static int fvI169Identical(id state,const char *key,id object){return object&&SEND(fvI169Get(state,key),"pointerValue")==object;}
static int fvI169Current(id host,id state,id scene,id cached,id child){
 return fvI169Main()&&host&&state&&scene&&cached&&child&&
 objc_getAssociatedObject(host,&fvI169StateKey)==state&&ivar(host,"appScene")==scene&&
 ivar(host,"appSetting")==cached&&ivar(host,"hostingView")==child&&
 fvI169Identical(state,"scene",scene)&&fvI169Identical(state,"cached",cached)&&fvI169Identical(state,"child",child);
}
/* Native mode, detach and replaced Scene never restore unrelated view fields. */
#include "FVNativeAspectInput.inc"
#include "FVNativeAspectRecovery.inc"
static int fvI169WindowRatioSeen,fvI169InstallReason;
extern int getpid(void);
extern int snprintf(char *,U,const char *,...);
static void fvI169DiagnosticStatus(int,const char *);
static int fvI169ReadNativeItemRatio(id host){
 fvI169WindowRatioSeen=0;id item=fvI169Object(host,"superview");
 if(!item||strcmp(class_getName(object_getClass(item)),"_TtC12floatingView17FVAppDispatchItem")||
  !fvN169ImageTrusted(object_getClass(item))||!fvI169ABI(item,"bounds","{CGRect={CGPoint=dd}{CGSize=dd}}@:"))return 0;
 Rect b=rect(item,"bounds");if(!fvI169RectOK(b))return 0;
 double small=b.size.width<b.size.height?b.size.width:b.size.height;
 double large=b.size.width>b.size.height?b.size.width:b.size.height;
 fvI169WindowRatioSeen=fabs(small/large-9.0/16.0)<0.0001?1:-1;return fvI169WindowRatioSeen;
}
static void fvN169Publish(void){
 static int busy,last=-999;static const char *lastMessage;if(busy||!fvI169Main())return;
 int code;const char *message;
 if(fvI169Mode==0){code=0;message="当前启动为原生模式；切换16:9后须重启SpringBoard";}
 else if(fvN169InstallFailure==2){code=2;message="未应用：原版镜像UUID不匹配，安全检查拒绝写入";}
 else if(fvN169InstallFailure==3||fvI169InstallReason==3){code=3;message="未应用：原版接口签名不匹配";}
 else if(fvI169WindowRatioSeen==1){code=4;message="已读回当前窗口边界为16:9；键盘参考采用情况仍待验证";}
 else if(fvI169WindowRatioSeen==-1){code=5;message=fvN169Ready()?"比例输入已设9:16，但当前窗口边界仍不符合16:9":"当前窗口边界仍非16:9，原版比例输入尚未生效";}
 else if(fvN169Ready()){code=6;message="原版比例输入已读回9:16，等待新窗口边界确认";}
 else if(fvN169RecoveryResult==-1){code=7;message="未补写：已有窗口或集合状态未知；关闭浮窗并重启SpringBoard";}
 else if(fvN169RecoveryResult==-3){code=8;message="未补写：原版侧卡缓存不一致，保留原值";}
 else if(fvN169Installed){code=9;message="挂钩已安装，尚未捕获可安全修改的原版空容器";}
 else{code=10;message="等待原版类与挂钩安装完成";}
 if(code==last&&message==lastMessage)return;busy=1;
 fvI169DiagnosticStatus(code,message);
 char status[512];snprintf(status,sizeof(status),"SpringBoard pid=%d: %s",getpid(),message);
 id p=prefs();
 if(p){SEND(p,"setObject:forKey:",str(status),str("runtime169Status037"));SEND(p,"synchronize");SEND(p,"release");last=code;lastMessage=message;}
 busy=0;
}

static void fvI169Restore(id host){
 id state=objc_getAssociatedObject(host,&fvI169StateKey);
 if(!state||!fvI169Main()||objc_getAssociatedObject(host,&fvI169BusyKey))return;
 SEND(host,"retain");SEND(state,"retain");fvI169Epoch++;
 objc_setAssociatedObject(host,&fvI169BusyKey,state,1);
 id scene=ivar(host,"appScene"),cached=ivar(host,"appSetting"),child=ivar(host,"hostingView");
 id keep[]={scene,cached,child};for(U i=0;i<3;i++)SEND(keep[i],"retain");
 id live=fvI169Object(scene,"settings"),copy=0;SEND(live,"retain");
 Rect current,written=fvI169Unbox(state,"written"),original=fvI169Unbox(state,"original");
 Rect cacheWritten=fvI169Unbox(state,"cacheWritten");int clear=0,sceneRestored=0;
 long orientation=(long)SEND(fvI169Get(state,"orientation"),"longValue");
 if(!fvI169Current(host,state,scene,cached,child))clear=1;
 if(fvI169Current(host,state,scene,cached,child)&&live&&fvI169Orientation(live)==orientation&&fvI169Frame(live,&current)){
  clear=1;
  if(fvI169Same(current,original))sceneRestored=1;
  else if(fvI169Same(current,written)){
   if(fvI169ABI(scene,"updateSettings:withTransitionContext:completion:","v@:@@@")){
    copy=fvI169Object(live,"mutableCopy");
    if(copy&&fvI169ABI(copy,"setFrame:","v@:{CGRect={CGPoint=dd}{CGSize=dd}}")&&
     fvI169Current(host,state,scene,cached,child)&&fvI169Object(scene,"settings")==live){
     setrect(copy,"setFrame:",original);
     if(fvI169Current(host,state,scene,cached,child)&&fvI169Object(scene,"settings")==live)
      SEND(scene,"updateSettings:withTransitionContext:completion:",copy,(id)0,(id)0);
    }
   }
   id accepted=fvI169Object(scene,"settings");
   if(fvI169Current(host,state,scene,cached,child)&&fvI169Orientation(accepted)==orientation&&fvI169Frame(accepted,&current)){
    sceneRestored=fvI169Same(current,original);
    if(!sceneRestored&&fvI169Same(current,written)){
     clear=0;trace("I169 restore pending/unaccepted; owned baseline retained, original callback still forwarded");
    }
   }
  }
  if(sceneRestored&&fvI169Current(host,state,scene,cached,child)&&fvI169Frame(cached,&current)&&
   fvI169Same(current,cacheWritten)&&fvI169ABI(cached,"setFrame:","v@:{CGRect={CGPoint=dd}{CGSize=dd}}"))
   setrect(cached,"setFrame:",fvI169Unbox(state,"cacheOriginal"));
 }
 if(clear&&objc_getAssociatedObject(host,&fvI169StateKey)==state)objc_setAssociatedObject(host,&fvI169StateKey,0,1);
 if(objc_getAssociatedObject(host,&fvI169BusyKey)==state)objc_setAssociatedObject(host,&fvI169BusyKey,0,1);
 if(copy)SEND(copy,"release");SEND(live,"release");
 for(U i=3;i>0;i--)SEND(keep[i-1],"release");
 SEND(state,"release");SEND(host,"release");
}
static int fvI169Prepare(id host,id child){
 if(!fvI169Main()||!fvI169Enabled()||!fvN169Ready()||!host||!child||fvI169ReadNativeItemRatio(host)!=1||ivar(host,"hostingView")!=child||
  objc_getAssociatedObject(host,&fvI169StateKey)||objc_getAssociatedObject(host,&fvI169BusyKey))return 0;
 id scene=ivar(host,"appScene"),cached=ivar(host,"appSetting");
 id live=fvI169Object(scene,"settings");Rect native,cacheNative,target;
 if(!scene||!cached||!live||!fvI169Frame(live,&native)||!fvI169Frame(cached,&cacheNative)||
  !fvI169Same(native,cacheNative)||
  !fvI169ABI(scene,"updateSettings:withTransitionContext:completion:","v@:@@@")||
  !fvI169ABI(cached,"setFrame:","v@:{CGRect={CGPoint=dd}{CGSize=dd}}"))return 0;
 long orientation=fvI169Orientation(live);target=native;
 if(!fvI169Canvas(native.size.width,native.size.height,orientation,&target.size.width,&target.size.height))return 0;
 /* Preserve native origin: no bottom-alignment, keyboard offset or fake safe area. */
 id state=SEND(objc_getClass("NSMutableDictionary"),"dictionary");if(!state)return 0;
 fvI169Pointer(state,"scene",scene);fvI169Pointer(state,"cached",cached);fvI169Pointer(state,"child",child);
 fvI169Put(state,"original",fvI169Box(native));fvI169Put(state,"written",fvI169Box(target));
 fvI169Put(state,"cacheOriginal",fvI169Box(cacheNative));fvI169Put(state,"cacheWritten",fvI169Box(target));
 fvI169Put(state,"orientation",SEND(objc_getClass("NSNumber"),"numberWithLong:",(U)orientation));
 id keep[]={host,child,scene,cached,live,state};
 for(U i=0;i<sizeof keep/sizeof keep[0];i++)SEND(keep[i],"retain");
 fvI169Epoch++;objc_setAssociatedObject(host,&fvI169StateKey,state,1);objc_setAssociatedObject(host,&fvI169BusyKey,state,1);
 int ok=0;id copy=0;
 if(!fvI169Current(host,state,scene,cached,child)||fvI169Object(scene,"settings")!=live)goto done;
 if(!fvI169Same(native,target)){
  copy=fvI169Object(live,"mutableCopy");
  if(!copy||!fvI169ABI(copy,"setFrame:","v@:{CGRect={CGPoint=dd}{CGSize=dd}}")||
   !fvI169Current(host,state,scene,cached,child)||fvI169Object(scene,"settings")!=live)goto done;
  setrect(copy,"setFrame:",target);
  if(!fvI169Current(host,state,scene,cached,child)||fvI169Object(scene,"settings")!=live)goto done;
  SEND(scene,"updateSettings:withTransitionContext:completion:",copy,(id)0,(id)0);
 }
 if(!fvI169Current(host,state,scene,cached,child))goto done;
 id accepted=fvI169Object(scene,"settings");Rect readback;
 if(fvI169Orientation(accepted)!=orientation||!fvI169Frame(accepted,&readback)||!fvI169Same(readback,target))goto done;
 if(!fvI169Current(host,state,scene,cached,child))goto done;
 if(!fvI169Same(cacheNative,target))setrect(cached,"setFrame:",target);
 if(!fvI169Current(host,state,scene,cached,child)||!fvI169Frame(cached,&readback)||!fvI169Same(readback,target))goto done;
 if(!fvI169Hosts)fvI169Hosts=SEND(SEND(objc_getClass("NSHashTable"),"weakObjectsHashTable"),"retain");
 if(fvI169Hosts)SEND(fvI169Hosts,"addObject:",host);
 trace("I169 Scene frame accepted; display reference unchanged; original presentation not yet verified");ok=1;
 done:
 if(copy)SEND(copy,"release");
 if(objc_getAssociatedObject(host,&fvI169BusyKey)==state)objc_setAssociatedObject(host,&fvI169BusyKey,0,1);
 for(U i=sizeof keep/sizeof keep[0];i>0;i--)SEND(keep[i-1],"release");
 if(!ok){trace("I169 preparation incomplete; no custom window geometry fallback");fvI169Restore(host);}
 return ok;
}
static int fvI169Accepted(id host,id state){
 id scene=ivar(host,"appScene"),cached=ivar(host,"appSetting"),child=ivar(host,"hostingView");
 if(!fvI169Current(host,state,scene,cached,child))return 0;
 id live=fvI169Object(scene,"settings");Rect frame,cache;
 long orientation=(long)SEND(fvI169Get(state,"orientation"),"longValue");
 return fvI169Orientation(live)==orientation&&fvI169Frame(live,&frame)&&fvI169Frame(cached,&cache)&&
  fvI169Same(frame,fvI169Unbox(state,"written"))&&fvI169Same(cache,fvI169Unbox(state,"cacheWritten"))&&
  fvI169Current(host,state,scene,cached,child);
}
static void fvI169CaptureMount(id host){
 if(fvI169Main()){fvI169ReadNativeItemRatio(host);fvN169Publish();}
 id state=objc_getAssociatedObject(host,&fvI169StateKey);
 if(!state||!fvI169Main()||!fvI169Accepted(host,state))return;
 SEND(host,"retain");SEND(state,"retain");
 id parent=fvI169Object(host,"superview"),window=fvI169Object(host,"window");
 if(parent&&window&&objc_getAssociatedObject(host,&fvI169StateKey)==state){
  fvI169Pointer(state,"parent",parent);fvI169Pointer(state,"window",window);
 }
 SEND(state,"release");SEND(host,"release");
}
static void fvI169DidWindowHook(id self,SEL cmd){
 ((void(*)(id,SEL))fvI169DidWindowOriginal)(self,cmd);
 if(fvI169Main())fvI169CaptureMount(self);
}
static void fvI169AddHook(id self,SEL cmd,id child){
 int on=fvI169Main()&&fvI169Enabled();
 if(on)fvI169Prepare(self,child);else if(fvI169Main())fvI169Restore(self);
 ((void(*)(id,SEL,id))fvI169AddOriginal)(self,cmd,child);
 if(on&&ivar(self,"hostingView")==child){
  fvI169ReadNativeItemRatio(self);fvN169Publish();
  id state=objc_getAssociatedObject(self,&fvI169StateKey);
  if(state&&fvI169Accepted(self,state)){
   fvI169CaptureMount(self);
   trace("I169 original addSubview forwarded; Scene remains accepted; visible window ratio requires device verification");
  }else trace("I169 original mount did not retain target Scene; no layout/setFrame interception performed");
 }
}
static void fvI169SuperviewHook(id self,SEL cmd,id destination){
 if(fvI169Main()){
  id current=fvI169Object(self,"superview");if(current&&current!=destination)fvI169Restore(self);
 }
 ((void(*)(id,SEL,id))fvI169SuperviewOriginal)(self,cmd,destination);
}
static int fvI169OriginalKeyboardTransfer(id current,id destination){
 if(!current||!destination)return 0;
 const char *a=class_getName(object_getClass(current)),*b=class_getName(object_getClass(destination));
 return (a&&!strcmp(a,"_TtC12floatingView16FVKeyboardWindow"))||
        (b&&!strcmp(b,"_TtC12floatingView16FVKeyboardWindow"));
}
static void fvI169WindowHook(id self,SEL cmd,id destination){
 if(fvI169Main()){
  id current=fvI169Object(self,"window");
  /* A transfer into/out of the original FV keyboard window is not teardown. */
  if(current&&current!=destination&&!fvI169OriginalKeyboardTransfer(current,destination))fvI169Restore(self);
 }
 ((void(*)(id,SEL,id))fvI169WindowOriginal)(self,cmd,destination);
}
static int fvI169String(id object){
 return fvI169ABI(object,"isKindOfClass:","c@:#")?
 ((BOOL(*)(id,SEL,Class))objc_msgSend)(object,S("isKindOfClass:"),objc_getClass("NSString")):
 (fvI169ABI(object,"isKindOfClass:","B@:#")?
 ((_Bool(*)(id,SEL,Class))objc_msgSend)(object,S("isKindOfClass:"),objc_getClass("NSString")):0);
}
static int fvI169EqualString(id a,id b){
 if(!fvI169String(a)||!fvI169String(b))return 0;
 if(fvI169ABI(a,"isEqualToString:","c@:@"))return ((BOOL(*)(id,SEL,id))objc_msgSend)(a,S("isEqualToString:"),b);
 return fvI169ABI(a,"isEqualToString:","B@:@")?((_Bool(*)(id,SEL,id))objc_msgSend)(a,S("isEqualToString:"),b):0;
}
static id fvI169ActiveKeyboard(id screen){
 Class traits=objc_getClass("UIKBScreenTraits");
 if(!screen||!fvI169ABI(traits,"_activeKeyboardWindowForScreen:","@@:@"))return 0;
 /* Existing-window query only; no create/activate/show/layout request. */
 return SEND(traits,"_activeKeyboardWindowForScreen:",screen);
}
static id fvI169KeyboardState(void){
 return fvI169Object(fvI169Object(objc_getClass("_UIRemoteKeyboards"),"sharedRemoteKeyboards"),"currentState");
}
static long fvI169KeyboardOwner(id receiver){
 if(!fvI169Hosts||!fvI169Main()||!fvI169Enabled()||!fvN169Ready())return 0;
 unsigned epoch=fvI169Epoch;
 id screen=fvI169Object(receiver,"screen");if(!screen||fvI169ActiveKeyboard(screen)!=receiver)return 0;
 id keyboardState=fvI169KeyboardState(),source=fvI169Object(keyboardState,"sourceSceneIdentityString");
 if(!fvI169String(source))return 0;
 SEND(screen,"retain");SEND(keyboardState,"retain");SEND(source,"retain");
 id hosts=SEND(SEND(fvI169Hosts,"allObjects"),"copy");long result=0;unsigned matches=0;
 U count=(U)SEND(hosts,"count");
 for(U i=0;i<count;i++){
  id host=SEND(hosts,"objectAtIndex:",i),state=objc_getAssociatedObject(host,&fvI169StateKey);
  if(!state||objc_getAssociatedObject(host,&fvI169BusyKey))continue;
  SEND(state,"retain");
  id scene=ivar(host,"appScene"),cached=ivar(host,"appSetting"),child=ivar(host,"hostingView");
  id keep[]={scene,cached,child};for(U k=0;k<3;k++)SEND(keep[k],"retain");
  id window=fvI169Object(host,"window"),parent=fvI169Object(host,"superview");
  id token=fvI169Object(scene,"identityToken"),identity=fvI169Object(token,"stringRepresentation");
  if(!identity&&fvI169String(token))identity=token;
  if(window&&parent&&fvI169Identical(state,"window",window)&&fvI169Identical(state,"parent",parent)&&
   fvI169Object(child,"superview")==host&&fvI169Object(window,"screen")==screen&&
   fvI169EqualString(identity,source)&&fvI169Accepted(host,state)){
   id settings=fvI169Object(scene,"settings");long orientation=fvI169Orientation(settings);
   if(orientation>=1&&orientation<=4&&fvI169Current(host,state,scene,cached,child)&&
    fvI169Object(host,"window")==window&&fvI169Object(host,"superview")==parent){
    matches++;result=orientation;
   }
  }
  for(U k=3;k>0;k--)SEND(keep[k-1],"release");SEND(state,"release");
 }
 int stable=matches==1&&fvI169ActiveKeyboard(screen)==receiver&&fvI169KeyboardState()==keyboardState&&
  fvI169EqualString(fvI169Object(keyboardState,"sourceSceneIdentityString"),source);
 SEND(hosts,"release");SEND(source,"release");SEND(keyboardState,"release");SEND(screen,"release");
 return fvI169KeyboardEligible(fvI169Main(),fvI169Enabled(),1,stable,stable,epoch==fvI169Epoch,stable,matches==1)?result:0;
}
extern int snprintf(char*,U,const char*,...);
static Size fvI169ReferenceHook(id self,SEL cmd){
 /* Always preserve original side effects, once, even off-main or in native mode. */
 Size original=((Size(*)(id,SEL))fvI169ReferenceOriginal)(self,cmd);
 __atomic_add_fetch(&fvI169ReferenceCalls,1,__ATOMIC_RELAXED);
 if(fvI169ReferenceBusy||!fvI169Main())return original;
 if(!__builtin_isfinite(original.width)||!__builtin_isfinite(original.height)||original.width<=0||original.height<=0)return original;
 unsigned epoch=fvI169Epoch;fvI169ReferenceBusy=1;long orientation=fvI169Enabled()?fvI169KeyboardOwner(self):0;Size result=original;int prepared=0;
 if(orientation&&fvI169KeyboardReference(orientation,&result.width,&result.height)){
  prepared=1;unsigned applied=__atomic_add_fetch(&fvI169ReferenceApplied,1,__ATOMIC_RELAXED);
  if(applied<=16&&fvDiagnosticsOn()){
   char message[224];snprintf(message,sizeof(message),"I169 KB reference prepared: original=%.3fx%.3f returned=%.3fx%.3f call=%u; local getter only, remote consumption unverified",original.width,original.height,result.width,result.height,applied);trace(message);
  }
 }else if(fvDiagnosticsOn()&&__atomic_load_n(&fvI169ReferenceCalls,__ATOMIC_RELAXED)<=8)
  trace("I169 KB reference observed but not applied: ownership/window/source/mode not certified");
 if(!fvI169Enabled()||epoch!=fvI169Epoch){
  if(prepared){
   __atomic_sub_fetch(&fvI169ReferenceApplied,1,__ATOMIC_RELAXED);
   if(fvDiagnosticsOn()&&__atomic_load_n(&fvI169ReferenceCalls,__ATOMIC_RELAXED)<=64)
    trace("I169 KB reference discarded: state changed before return; original reference returned");
  }
  result=original;
 }
 fvI169ReferenceBusy=0;return result;
}
static int fvI169Hook(Class cls,const char *name,IMP replacement,IMP *original,const char *encoding){
 Method method=cls?class_getInstanceMethod(cls,S(name)):0;
 if(!method||!fvI169Encoding(method_getTypeEncoding(method),encoding))return 0;
 IMP previous=method_getImplementation(method);if(!previous||previous==replacement)return 0;
 const char *types=method_getTypeEncoding(method);*original=previous;
 if(!class_addMethod(cls,S(name),replacement,types))class_replaceMethod(cls,S(name),replacement,types);
 return 1;
}
static void install(void *unused){
 (void)unused;if(fvI169Installed||!fvI169Main())return;
 id process=fvI169Object(objc_getClass("NSProcessInfo"),"processInfo");
 if(!fvI169EqualString(fvI169Object(process,"processName"),str("SpringBoard")))return;
 Class host=objc_getClass("_TtC12floatingView24FVAppDispatchHostingView");
 if(!host)host=objc_getClass("floatingView.FVAppDispatchHostingView");
 if(!host){if(fvI169Attempts++<50)dispatch_after_f(dispatch_time(0,100000000),&_dispatch_main_q,0,install);return;}
 if(fvI169Mode<0)fvI169Mode=enabled()?1:0;
 if(!fvI169Enabled()){fvI169Installed=1;fvN169Publish();trace("I169 native mode selected at startup: no aspect, window or keyboard hooks installed");return;}

 /* No layoutSubviews/setFrame:/setBounds: hook, on any window or view. */
 Method add=class_getInstanceMethod(host,S("addSubview:"));
 Method superMove=class_getInstanceMethod(host,S("willMoveToSuperview:"));
 Method windowMove=class_getInstanceMethod(host,S("willMoveToWindow:"));
 Method didWindow=class_getInstanceMethod(host,S("didMoveToWindow"));
 if(!add||!superMove||!windowMove||!didWindow||!fvI169Encoding(method_getTypeEncoding(didWindow),"v@:")||!fvI169Encoding(method_getTypeEncoding(add),"v@:@")||
  !fvI169Encoding(method_getTypeEncoding(superMove),"v@:@")||!fvI169Encoding(method_getTypeEncoding(windowMove),"v@:@")){
  fvI169InstallReason=3;fvN169Publish();trace("I169 native mount ABI unavailable; standalone mode not installed");return;
 }
 if(!fvN169Install()){
  fvN169Publish();
  if(fvN169InstallFailure==1&&fvI169Attempts++<50)dispatch_after_f(dispatch_time(0,100000000),&_dispatch_main_q,0,install);
  else fvI169Installed=1;
  trace("I169 native ratio input unavailable: independent mode not installed, original behavior retained");return;
 }
 fvN169RecoveryInstall();
 fvI169Hook(host,"willMoveToSuperview:",(IMP)fvI169SuperviewHook,&fvI169SuperviewOriginal,"v@:@");
 fvI169Hook(host,"willMoveToWindow:",(IMP)fvI169WindowHook,&fvI169WindowOriginal,"v@:@");
 fvI169Hook(host,"didMoveToWindow",(IMP)fvI169DidWindowHook,&fvI169DidWindowOriginal,"v@:");
 fvI169Hook(host,"addSubview:",(IMP)fvI169AddHook,&fvI169AddOriginal,"v@:@");fvI169Installed=1;
 Class effects=objc_getClass("UITextEffectsWindow");
 fvI169ReferenceInstalled=fvI169Hook(effects,"keyboardScreenReferenceSize",(IMP)fvI169ReferenceHook,&fvI169ReferenceOriginal,"{CGSize=dd}@:");
 trace(fvI169ReferenceInstalled?
  "I169 independent mount adapter installed; keyboard reference getter installed; original view geometry untouched":
  "I169 independent mount adapter installed; keyboard reference getter unavailable, native reference retained");
 fvN169DiscoverExisting();
}
#include "FVIndependent16x9Diagnostics.inc"
#endif
