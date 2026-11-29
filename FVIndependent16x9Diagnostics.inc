/* Read-only observability for independent 16:9. Never installs hooks, recovers
 * storage, changes preferences/mode, writes geometry, or updates Scene state.
 * Darwin callbacks only coalesce a main-queue refresh; no Foundation off-main.
 */
#ifndef FV_INDEPENDENT_16X9_DIAGNOSTICS_INCLUDED
#define FV_INDEPENDENT_16X9_DIAGNOSTICS_INCLUDED 1
extern int getpid(void);
extern int (snprintf)(char *,U,const char *,...);
static volatile int fvI169DiagnosticPending;
static int fvI169DiagnosticBusy;
static unsigned fvI169DiagnosticSequence;
static void fvI169DiagnosticStatus(int code,const char *message){
 if(!fvDiagnosticsOn()||!fvI169Main())return;
 char line[768];snprintf(line,sizeof(line),"I169 STATUS version=0.1.37 pid=%d code=%d latchedMode=%d installTerminal=%d nativeHooks=%d recoveryHooks=%d nativeFailure=%d mountFailure=%d recoveryResult=%d lastItemRatio=%d message=%s",getpid(),code,fvI169Mode,fvI169Installed,fvN169Installed,fvN169RecoveryInstalled,fvN169InstallFailure,fvI169InstallReason,fvN169RecoveryResult,fvI169WindowRatioSeen,message);
 trace(line);
}
typedef struct {
 unsigned budget,visited,dispatches,items,samples,limits;
 Class dispatchClass,itemClass;
} FVI169DiagnosticWalk;
static void fvI169DiagnosticDescribe(id view,int isDispatch,FVI169DiagnosticWalk *walk){
 if(walk->samples>=16){walk->limits=1;return;}walk->samples++;
 char line[640];
 if(isDispatch){
  double ratio=0,width=0,height=0;long offset=0,wo=0,ho=0;
  int trusted=fvN169ImageTrusted(object_getClass(view));
  int valid=fvN169Read(view,&ratio),hasOffset=fvN169Offset(view,&offset);
  int caches=fvN169ExtraOffset(view,"sideCardMinWidth",8,&wo)&&fvN169ExtraOffset(view,"sideCardMinHeight",16,&ho);
  if(caches){memcpy(&width,(const char *)view+wo,8);memcpy(&height,(const char *)view+ho,8);}
  int cacheRelation=-2;
  if(valid&&caches&&__builtin_isfinite(width)&&width>0&&__builtin_isfinite(height)&&height>=0){
   double expected=width/ratio,tolerance=fabs(expected)*0.00000001+0.00000001;
   cacheRelation=height==0?0:(fabs(height-expected)<=tolerance?1:-1);
  }
  snprintf(line,sizeof(line),"I169 DISPATCH version=0.1.37 pid=%d sample=%u imageTrusted=%d ratioValid=%d ratio=%.9f offsetValid=%d runtimeOffset=%ld canonicalEmpty=%d proofPresent=%d nativeBaseline=%d cacheReadable=%d minWidth=%.9f minHeight=%.9f cacheRelation=%d; readOnly=1 cacheRelation:-2=unknown,-1=foreign,0=unset,1=matches-ratio",getpid(),walk->samples,trusted,valid,ratio,hasOffset,offset,fvN169KnownEmpty(view),objc_getAssociatedObject(view,&fvN169ProofKey)!=0,valid?fvN169RecoveryBaseline(ratio):0,caches,width,height,cacheRelation);
 }else{
  Rect bounds={{0,0},{0,0}};int valid=fvN169ImageTrusted(object_getClass(view))&&fvI169ABI(view,"bounds","{CGRect={CGPoint=dd}{CGSize=dd}}@:");
  if(valid){bounds=rect(view,"bounds");valid=fvI169RectOK(bounds);}
  double small=bounds.size.width<bounds.size.height?bounds.size.width:bounds.size.height;
  double large=bounds.size.width>bounds.size.height?bounds.size.width:bounds.size.height;
  int matches=valid&&fabs(small/large-9.0/16.0)<0.0001;
  snprintf(line,sizeof(line),"I169 ITEM version=0.1.37 pid=%d sample=%u boundsValid=%d width=%.9f height=%.9f matches16x9=%d; readOnly=1 noSceneAcceptanceOrKeyboardConsumptionClaim=1",getpid(),walk->samples,valid,bounds.size.width,bounds.size.height,matches);
 }
 trace(line);
}
static void fvI169DiagnosticWalkView(id view,unsigned depth,FVI169DiagnosticWalk *walk){
 if(!view||depth>32||!walk->budget){if(view)walk->limits=1;return;}
 walk->budget--;walk->visited++;Class cls=object_getClass(view);
 if(walk->dispatchClass&&cls==walk->dispatchClass){walk->dispatches++;fvI169DiagnosticDescribe(view,1,walk);}
 if(walk->itemClass&&cls==walk->itemClass){walk->items++;fvI169DiagnosticDescribe(view,0,walk);}
 if(walk->samples>=16){walk->limits=1;return;}
 id children=SEND(SEND(view,"subviews"),"copy");U count=(U)SEND(children,"count");
 if(count<=2048){for(U i=0;i<count&&walk->budget;i++)fvI169DiagnosticWalkView(SEND(children,"objectAtIndex:",i),depth+1,walk);if(count&&!walk->budget)walk->limits=1;}
 else walk->limits=1;
 SEND(children,"release");
}
static void fvI169DiagnosticSnapshot(void){
 if(!fvI169Main()||!fvDiagnosticsOn()||fvI169DiagnosticBusy||fvI169DiagnosticSequence>=64)return;
 fvI169DiagnosticBusy=1;unsigned seq=++fvI169DiagnosticSequence;
 id process=fvI169Object(objc_getClass("NSProcessInfo"),"processInfo");
 id name=fvI169Object(process,"processName");
 int springboard=fvI169EqualString(name,str("SpringBoard"));
 const char *role=springboard?"SpringBoard":(fvI169EqualString(name,str("Preferences"))?"Preferences":"other");
 id p=prefs();int preference=-1;if(p){SEND(p,"synchronize");preference=(int)((long(*)(id,SEL,id))objc_msgSend)(p,S("integerForKey:"),str("aspect16x9"));}
 char line[1536];
 snprintf(line,sizeof(line),"I169 SNAPSHOT version=0.1.37 pid=%d role=%s seq=%u pref16x9=%d latchedMode=%d installTerminal=%d nativeHooks=%d recoveryHooks=%d keyboardGetterHook=%d attempts=%d nativeFailure=%d mountFailure=%d recoveryResult=%d recoveryAccepted=%u lastItemRatio=%d; readOnly=1 mode:-1=not-latched,0=native,1=16x9 nativeFailure:0=none-recorded,1=class-missing,2=image-rejected,3=ABI-rejected recoveryResult:0=not-attempted,1=accepted,2=owned,-1=noncanonical-or-nonempty,-2=storage-rejected,-3=baseline-or-cache-rejected,-4=reentrant-or-changed",getpid(),role,seq,preference,fvI169Mode,fvI169Installed,fvN169Installed,fvN169RecoveryInstalled,fvI169ReferenceInstalled,fvI169Attempts,fvN169InstallFailure,fvI169InstallReason,fvN169RecoveryResult,fvN169RecoveryAccepted,fvI169WindowRatioSeen);
 trace(line);
 id saved=p?SEND(p,"objectForKey:",str("runtime169Status037")):0;
 if(fvI169String(saved)){const char *text=(const char *)SEND(saved,"UTF8String");snprintf(line,sizeof(line),"I169 CACHED_STATUS version=0.1.37 readerPid=%d role=%s persistedOnly=1 liveSpringBoardReply=0 text=%s",getpid(),role,text?text:"unavailable");trace(line);}
 if(p)SEND(p,"release");
 if(springboard){
  Class native=objc_getClass("_TtC12floatingView17FVAppDispatchView");
  Class host=objc_getClass("_TtC12floatingView24FVAppDispatchHostingView");
  snprintf(line,sizeof(line),"I169 CLASSES version=0.1.37 pid=%d dispatchPresent=%d dispatchImageTrusted=%d hostPresent=%d; availabilityIsNotHookSuccess=1",getpid(),native!=0,native?fvN169ImageTrusted(native):0,host!=0);trace(line);
  FVI169DiagnosticWalk walk={4096,0,0,0,0,0,native,objc_getClass("_TtC12floatingView17FVAppDispatchItem")};
  id application=fvI169Object(objc_getClass("UIApplication"),"sharedApplication");
  id windows=SEND(SEND(application,"windows"),"copy");U count=(U)SEND(windows,"count");
  if(count<=128){for(U i=0;i<count&&walk.budget;i++)fvI169DiagnosticWalkView(SEND(windows,"objectAtIndex:",i),0,&walk);if(count&&!walk.budget)walk.limits=1;}
  else walk.limits=1;
  SEND(windows,"release");
  snprintf(line,sizeof(line),"I169 TREE version=0.1.37 pid=%d seq=%u windows=%lu visited=%u dispatches=%u items=%u samples=%u limitReached=%u; readOnly=1 absentFromTreeDoesNotProveSingletonAbsent=1",getpid(),seq,count,walk.visited,walk.dispatches,walk.items,walk.samples,walk.limits);trace(line);
 }
 snprintf(line,sizeof(line),"I169 SNAPSHOT_END version=0.1.37 pid=%d role=%s seq=%u",getpid(),role,seq);trace(line);
 fvI169DiagnosticBusy=0;
}
static void fvI169DiagnosticReplay(void *unused){
 (void)unused;
 /* Coalesce queued work, not running work: an ON/OFF notification arriving
  * during readback must enqueue a fresh refresh rather than be lost. */
 __atomic_store_n(&fvI169DiagnosticPending,0,__ATOMIC_RELEASE);
 if(fvI169Main()){fvDiagnosticRefresh();fvI169DiagnosticSnapshot();}
}
static void fvI169DiagnosticRequest(void){
 if(__atomic_exchange_n(&fvI169DiagnosticPending,1,__ATOMIC_ACQ_REL))return;
 dispatch_async_f(&_dispatch_main_q,0,fvI169DiagnosticReplay);
}
#endif
