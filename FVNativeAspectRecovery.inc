/* Recovery for a native dispatch view constructed BEFORE our queued installer.
 * No singleton Swift call and no global address: locate the exact UIView through
 * the existing window tree / native lifecycle. Only the audited EMPTY storage
 * identity is admitted. A populated/unknown Swift Array is never interpreted.
 */
#ifndef FV_NATIVE_ASPECT_RECOVERY_INCLUDED
#define FV_NATIVE_ASPECT_RECOVERY_INCLUDED 1
extern void *dlsym(void *,const char *);
static IMP fvN169WillWindowOriginal,fvN169DidWindowOriginal;
static int fvN169RecoveryInstalled,fvN169RecoveryBusy,fvN169RecoveryResult;
static unsigned fvN169RecoveryAccepted;
/* 1 accepted, 2 already owned, -1 nonempty/unknown collection, -2 storage,
 * -3 native cache foreign, -4 reentry/changed identity. */
static int fvN169ExtraOffset(id object,const char *name,long relative,long *out){
 long ratio;if(!fvN169Offset(object,&ratio))return 0;
 void *v=class_getInstanceVariable(fvN169Class,name);if(!v)return 0;
 const char *type=ivar_getTypeEncoding(v);if(!type||(*type&&strcmp(type,"d")))return 0;
 long off=ivar_getOffset(v);U size=class_getInstanceSize(fvN169Class);
 if(off<8||off%8||off-ratio!=relative||(U)off>size||size-(U)off<8)return 0;
 *out=off;return 1;
}
static int fvN169KnownEmpty(id object){
 long offset;if(!fvN169ExtraOffset(object,"cardViews",-16,&offset))return 0;
 /* The audited initializer directly stores &_swiftEmptyArrayStorage here.
  * Compare the raw identity ONLY; do not inspect Swift object headers/counts. */
 void *empty=dlsym((void *)-2,"_swiftEmptyArrayStorage"),*current=0;
 if(!empty)return 0;
 memcpy(&current,(const char *)object+offset,8);return current==empty;
}
static int fvN169RecoveryBaseline(double ratio){
 id screen=fvI169Object(objc_getClass("UIScreen"),"mainScreen");
 if(!screen||!fvI169ABI(screen,"bounds","{CGRect={CGPoint=dd}{CGSize=dd}}@:"))return 0;
 Rect bounds=rect(screen,"bounds");if(!fvI169RectOK(bounds))return 0;
 double maxX=bounds.origin.x+bounds.size.width,maxY=bounds.origin.y+bounds.size.height;
 if(maxX<=0||maxY<=0)return 0;
 double native=maxX/maxY;
 return fabs(ratio-native)<0.00000001||fabs(ratio-1.0/native)<0.00000001;
}
static int fvN169RecoverEmpty(id object){
 if(!fvI169Main()||!fvI169Enabled()||!fvN169Installed||!object)return -4;
 if(fvN169Owned(object))return 2;
 if(fvN169RecoveryBusy)return -4;
 fvN169RecoveryBusy=1;int result=-2;long ro,wo,ho,ao;double ratio,width,height;
 if(!fvN169Offset(object,&ro)||!fvN169Read(object,&ratio)||
  !fvN169ExtraOffset(object,"sideCardMinWidth",8,&wo)||
  !fvN169ExtraOffset(object,"sideCardMinHeight",16,&ho)||
  !fvN169ExtraOffset(object,"angle",24,&ao))goto done;
 (void)ao;
 if(!fvN169KnownEmpty(object)){result=-1;goto done;}
 if(!fvN169RecoveryBaseline(ratio)){result=-3;goto done;}
 memcpy(&width,(const char *)object+wo,8);memcpy(&height,(const char *)object+ho,8);
 if(!__builtin_isfinite(width)||width<=0||width>10000||!__builtin_isfinite(height)||height<0){result=-3;goto done;}
 /* Zero means original setup has not computed the side-card cache yet.
  * Otherwise update only an exact native-derived cache, never a custom value. */
 double expected=width/ratio,tolerance=fabs(expected)*0.00000001+0.00000001;
 if(height!=0&&fabs(height-expected)>tolerance){result=-3;goto done;}
 double desired=9.0/16.0,newHeight=height==0?0:width/desired;
 id baseline=((id(*)(id,SEL,double))objc_msgSend)(objc_getClass("NSNumber"),S("numberWithDouble:"),ratio);
 if(!baseline){result=-4;goto done;}
 /* Reentrant NSNumber callbacks may create an item. Certify again immediately
  * before the bounded raw writes; there are no ObjC sends between the writes. */
 long checkOffset;double checkRatio,checkWidth,checkHeight;
 if(!fvI169Enabled()||!fvN169Offset(object,&checkOffset)||checkOffset!=ro||!fvN169KnownEmpty(object)||
  objc_getAssociatedObject(object,&fvN169ProofKey)){result=-4;goto done;}
 memcpy(&checkRatio,(const char *)object+ro,8);memcpy(&checkWidth,(const char *)object+wo,8);memcpy(&checkHeight,(const char *)object+ho,8);
 if(checkRatio!=ratio||checkWidth!=width||checkHeight!=height){result=-4;goto done;}
 memcpy((char *)object+ro,&desired,8);
 if(height!=0)memcpy((char *)object+ho,&newHeight,8);
 double accepted,acceptedHeight;memcpy(&accepted,(const char *)object+ro,8);memcpy(&acceptedHeight,(const char *)object+ho,8);
 if(accepted!=desired||acceptedHeight!=newHeight){
  if(accepted==desired)memcpy((char *)object+ro,&ratio,8);
  if(height!=0&&acceptedHeight==newHeight)memcpy((char *)object+ho,&height,8);
  result=-4;goto done;
 }
 objc_setAssociatedObject(object,&fvN169ProofKey,baseline,1);SEND(fvN169Containers,"addObject:",object);
 fvN169RecoveryAccepted++;result=1;
 trace("I169 existing empty native container recovered=9/16; original side-card cache synchronized; no view geometry changed");
 done:
 fvN169RecoveryResult=result;fvN169RecoveryBusy=0;return result;
}
static void fvN169Publish(void);
static void fvN169WillWindowHook(id self,SEL cmd,id destination){
 if(fvI169Main()&&fvI169Enabled())fvN169RecoverEmpty(self);
 ((void(*)(id,SEL,id))fvN169WillWindowOriginal)(self,cmd,destination);
 if(fvI169Main())fvN169Publish();
}
static void fvN169DidWindowHook(id self,SEL cmd){
 ((void(*)(id,SEL))fvN169DidWindowOriginal)(self,cmd);
 if(fvI169Main()&&fvI169Enabled())fvN169RecoverEmpty(self);
 if(fvI169Main())fvN169Publish();
}
static int fvN169RecoveryInstall(void){
 if(fvN169RecoveryInstalled)return 1;
 Method will=class_getInstanceMethod(fvN169Class,S("willMoveToWindow:")),did=class_getInstanceMethod(fvN169Class,S("didMoveToWindow"));
 if(!will||!did||!fvI169Encoding(method_getTypeEncoding(will),"v@:@")||!fvI169Encoding(method_getTypeEncoding(did),"v@:"))return 0;
 if(!fvI169Hook(fvN169Class,"willMoveToWindow:",(IMP)fvN169WillWindowHook,&fvN169WillWindowOriginal,"v@:@")||
  !fvI169Hook(fvN169Class,"didMoveToWindow",(IMP)fvN169DidWindowHook,&fvN169DidWindowOriginal,"v@:"))return 0;
 fvN169RecoveryInstalled=1;return 1;
}
static void fvN169WalkExisting(id view,unsigned depth,unsigned *budget){
 if(!view||depth>32||!*budget)return;(*budget)--;
 if(object_getClass(view)==fvN169Class)fvN169RecoverEmpty(view);
 id children=SEND(SEND(view,"subviews"),"copy");U count=(U)SEND(children,"count");
 if(count<=2048)for(U i=0;i<count&&*budget;i++)fvN169WalkExisting(SEND(children,"objectAtIndex:",i),depth+1,budget);
 SEND(children,"release");
}
static void fvN169DiscoverExisting(void){
 if(!fvI169Main()||!fvI169Enabled()||!fvN169Installed)return;
 id application=SEND(objc_getClass("UIApplication"),"sharedApplication");
 id windows=SEND(SEND(application,"windows"),"copy");U count=(U)SEND(windows,"count");unsigned budget=4096;
 if(count<=128)for(U i=0;i<count&&budget;i++)fvN169WalkExisting(SEND(windows,"objectAtIndex:",i),0,&budget);
 SEND(windows,"release");fvN169Publish();
}
#endif
