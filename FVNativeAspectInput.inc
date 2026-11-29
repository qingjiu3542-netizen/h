/* Native aspect input only. No Swift entrypoints, item/view geometry setters,
 * global screen writes, gesture handlers or keyboard notifications.
 * Untyped Swift storage is accepted only for the two audited original images;
 * offsets are ALWAYS obtained from the live ObjC runtime (never file offsets).
 * Mode is latched at process start: change preference, then respring. */
#ifndef FV_NATIVE_ASPECT_INPUT_INCLUDED
#define FV_NATIVE_ASPECT_INPUT_INCLUDED 1
extern long ivar_getOffset(void *);
extern const char *ivar_getTypeEncoding(void *);
extern const char *class_getName(Class);
extern const char *class_getImageName(Class);
extern U class_getInstanceSize(Class);
extern unsigned _dyld_image_count(void);
extern const char *_dyld_get_image_name(unsigned);
extern const void *_dyld_get_image_header(unsigned);
extern void *(memcpy)(void *,const void *,U);
extern int strcmp(const char *,const char *);
static Class fvN169Class;
static id fvN169Containers;
static IMP fvN169InitOriginal,fvN169FrameOriginal,fvN169CoderOriginal;
static char fvN169ProofKey;
static _Thread_local id fvN169InitStack[16];
static _Thread_local unsigned fvN169InitDepth;
static int fvN169Installed,fvN169InstallFailure;
static int fvN169ImageHeaderTrusted(const void *image){
 static const unsigned char arm64[16]={0x41,0x44,0x74,0x09,0x72,0x39,0x33,0x3b,0xb1,0xa1,0x0a,0xbf,0x37,0x62,0x0b,0x4c};
 static const unsigned char arm64e[16]={0x9e,0x04,0x29,0x2c,0xb4,0x45,0x38,0x58,0xae,0x18,0x00,0x8e,0x29,0x37,0x5b,0xc3};
 const unsigned *h=image;
 if(!h||h[0]!=0xfeedfacf||h[1]!=0x100000c||h[4]>512||h[5]>65536)return 0;
 unsigned sub=h[2]&0xffffff;if(sub!=0&&sub!=2)return 0;
 const unsigned char *p=(const unsigned char *)(h+8),*end=p+h[5];unsigned found=0;
 for(unsigned j=0;j<h[4];j++){
  if((U)(end-p)<8)return 0;
  unsigned cmd,sz;memcpy(&cmd,p,4);memcpy(&sz,p+4,4);
  if(sz<8||sz>(U)(end-p))return 0;
  if(cmd==0x1b){
   if(sz!=24||found++)return 0;
   const unsigned char *expect=sub==2?arm64e:arm64;
   for(unsigned k=0;k<16;k++)if(p[8+k]!=expect[k])return 0;
  }
  p+=sz;
 }
 return found==1&&p==end;
}
static int fvN169ImageTrusted(Class cls){
 const char *path=class_getImageName(cls);if(!path)return 0;
 unsigned count=_dyld_image_count();if(count>4096)return 0;
 for(unsigned i=0;i<count;i++){
  const char *name=_dyld_get_image_name(i);if(!name||strcmp(name,path))continue;
  return fvN169ImageHeaderTrusted(_dyld_get_image_header(i));
 }
 return 0;
}
static int fvN169Offset(id object,long *out){
 if(!object||!out||object_getClass(object)!=fvN169Class||
  strcmp(class_getName(fvN169Class),"_TtC12floatingView17FVAppDispatchView")||!fvN169ImageTrusted(fvN169Class))return 0;
 void *field=class_getInstanceVariable(fvN169Class,"widthScale_withHeight");
 void *before=class_getInstanceVariable(fvN169Class,"spacing"),*after=class_getInstanceVariable(fvN169Class,"sideCardMinWidth");
 if(!field||!before||!after)return 0;
 const char *type=ivar_getTypeEncoding(field);
 /* The audited Swift images encode this stored Double as an empty string.
  * No arbitrary untyped field or another original build is admitted. */
 if(!type||(*type&&strcmp(type,"d")))return 0;
 long off=ivar_getOffset(field),lo=ivar_getOffset(before),hi=ivar_getOffset(after);
 U size=class_getInstanceSize(fvN169Class);
 if(off<8||off%8||lo<0||hi<0||off-lo!=8||hi-off!=8||(U)off>size||size-(U)off<8)return 0;
 *out=off;return 1;
}
static int fvN169Read(id object,double *out){
 long off;if(!out||!fvN169Offset(object,&off))return 0;
 memcpy(out,(const char *)object+off,8);
 return __builtin_isfinite(*out)&&*out>0.05&&*out<20;
}
static int fvN169Owned(id object){
 if(!objc_getAssociatedObject(object,&fvN169ProofKey))return 0;
 double value;return fvN169Read(object,&value)&&fabs(value-9.0/16.0)<0.00000001;
}
static void fvN169Apply(id object){
 if(!fvI169Main()||!fvI169Enabled()||!object)return;
 if(objc_getAssociatedObject(object,&fvN169ProofKey))return;
 long off;double original;
 if(!fvN169Offset(object,&off)||!fvN169Read(object,&original)){
  trace("I169 native input rejected: image/type/runtime storage unavailable; no geometry fallback");return;
 }
 /* A constructor initializes the scalar before its original return. The
  * completed object is still local to the caller; no field address is cached. */
 /* Box before writing; reentrant callbacks may not replace a foreign value. */
 id baseline=((id(*)(id,SEL,double))objc_msgSend)(objc_getClass("NSNumber"),S("numberWithDouble:"),original);
 double check;long checkOffset;
 if(!baseline||!fvN169Offset(object,&checkOffset)||checkOffset!=off||!fvN169Read(object,&check)||check!=original)return;
 double desired=9.0/16.0;memcpy((char *)object+off,&desired,8);
 double accepted;
 if(!fvN169Read(object,&accepted)||fabs(accepted-desired)>0.00000001){
  /* Restore only if the exact bytes we wrote are still ours. */
  double current;memcpy(&current,(char *)object+off,8);
  if(current==desired)memcpy((char *)object+off,&original,8);
  trace("I169 native input readback failed; no custom frame/layout fallback");return;
 }
 objc_setAssociatedObject(object,&fvN169ProofKey,baseline,1);SEND(fvN169Containers,"addObject:",object);
 trace("I169 native ratio input accepted=9/16; original factory owns item size, gestures and keyboard layout");
}
static int fvN169Ready(void){
 if(!fvN169Installed||!fvI169Main()||!fvI169Enabled()||!fvN169Containers)return 0;
 id objects=SEND(fvN169Containers,"allObjects");U count=(U)SEND(objects,"count");
 if(!count||count>16)return 0;
 for(U i=0;i<count;i++)if(!fvN169Owned(SEND(objects,"objectAtIndex:",i)))return 0;
 return 1;
}
static int fvN169Enter(id object){
 if(!fvI169Main()||fvN169InitDepth>=16)return -1;
 int slot=(int)fvN169InitDepth++;fvN169InitStack[slot]=object;return slot;
}
static void fvN169Leave(id result,int slot){
 if(slot<0)return;
 if(fvN169InitDepth!=(unsigned)slot+1)return;
 fvN169InitStack[slot]=0;fvN169InitDepth--;
 for(unsigned i=0;i<fvN169InitDepth;i++)if(fvN169InitStack[i]==result)return;
 fvN169Apply(result);
}
static id fvN169InitHook(id self,SEL cmd){
 int slot=fvN169Enter(self);id result=((id(*)(id,SEL))fvN169InitOriginal)(self,cmd);fvN169Leave(result,slot);return result;
}
static id fvN169FrameHook(id self,SEL cmd,Rect frame){
 int slot=fvN169Enter(self);id result=((id(*)(id,SEL,Rect))fvN169FrameOriginal)(self,cmd,frame);fvN169Leave(result,slot);return result;
}
static id fvN169CoderHook(id self,SEL cmd,id coder){
 int slot=fvN169Enter(self);id result=((id(*)(id,SEL,id))fvN169CoderOriginal)(self,cmd,coder);fvN169Leave(result,slot);return result;
}
static int fvN169Install(void){
 if(fvN169Installed)return 1;
 fvN169Class=objc_getClass("_TtC12floatingView17FVAppDispatchView");
 if(!fvN169Class){fvN169InstallFailure=1;return 0;}
 if(!fvN169ImageTrusted(fvN169Class)){fvN169InstallFailure=2;return 0;}
 const char *names[]={"init","initWithFrame:","initWithCoder:"};
 const char *types[]={"@@:","@@:{CGRect={CGPoint=dd}{CGSize=dd}}","@@:@"};
 for(unsigned i=0;i<3;i++){
  Method m=class_getInstanceMethod(fvN169Class,S(names[i]));
  if(!m||!fvI169Encoding(method_getTypeEncoding(m),types[i])){fvN169InstallFailure=3;return 0;}
 }
 fvN169Containers=SEND(SEND(objc_getClass("NSHashTable"),"weakObjectsHashTable"),"retain");if(!fvN169Containers)return 0;
 if(!fvI169Hook(fvN169Class,names[0],(IMP)fvN169InitHook,&fvN169InitOriginal,types[0])||
  !fvI169Hook(fvN169Class,names[1],(IMP)fvN169FrameHook,&fvN169FrameOriginal,types[1])||
  !fvI169Hook(fvN169Class,names[2],(IMP)fvN169CoderHook,&fvN169CoderOriginal,types[2]))return 0;
 fvN169InstallFailure=0;fvN169Installed=1;trace("I169 native input hooks installed; mode latched until respring; live offsets and audited image only");return 1;
}
#endif
