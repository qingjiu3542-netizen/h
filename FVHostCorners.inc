/* Host-local clipping follows CALayer's LIVE bounds, not the remote canvas.
 * Never touch the item (shadow/gestures), remote view, custom mask or hit tests.
 * The private data holds identities only: no retained Scene/view ownership cycle.
 * Include after fvGPAssign; fvGCRestore is declared before FVRestore.inc. */
static char fvGCStateKey,fvGCBusyKey,fvGCRestoreKey;
enum {FVGCAllCorners=15}; /* kCALayer{Min,Max}X{Min,Max}YCorner */
typedef struct {
 id geometry,parent,remote,scene,cached,window,layer;
 double savedRadius,radius;
 U savedCorners;
 BOOL savedClips;
 unsigned owned;
} FVHostCornerState;
/* Scalar ABI adapters: CGFloat=double, CACornerMask=NSUInteger, BOOL=signed char. */
static double fvGCRadius(id l){return ((double(*)(id,SEL))objc_msgSend)(l,S("cornerRadius"));}
static U fvGCCorners(id l){return ((U(*)(id,SEL))objc_msgSend)(l,S("maskedCorners"));}
static BOOL fvGCClips(id l){return ((BOOL(*)(id,SEL))objc_msgSend)(l,S("masksToBounds"));}
static void fvGCSetRadius(id l,double v){((void(*)(id,SEL,double))objc_msgSend)(l,S("setCornerRadius:"),v);}
static void fvGCSetCorners(id l,U v){((void(*)(id,SEL,U))objc_msgSend)(l,S("setMaskedCorners:"),v);}
static void fvGCSetClips(id l,BOOL v){((void(*)(id,SEL,BOOL))objc_msgSend)(l,S("setMasksToBounds:"),v);}
/* End scalar ABI adapters. */
static BOOL fvGCLayerCurrent(id h,id data,id l,id token){
 return objc_getAssociatedObject(h,&fvGCBusyKey)==token&&
  objc_getAssociatedObject(h,&fvGCStateKey)==data&&SEND(h,"layer")==l&&
  objc_getAssociatedObject(h,&fvGCStateKey)==data&&objc_getAssociatedObject(h,&fvGCBusyKey)==token;
}
static BOOL fvGCReady(FVPresentationContext *c,id data,id l,id token,Rect bounds){
 if(!fvGPCurrent(c)||objc_getAssociatedObject(c->host,&fvGCRestoreKey)==token)return 0;
 for(unsigned i=0;i<5;i++)if(!fvGPMatches(c,i))return 0;
 if(!fvGFirstPresentationMatches(c->host,c->scene,c->cached,c->remote,c->parent,c->state,c->orientation)||
    !fvGSameRect(rect(c->host,"bounds"),bounds)||SEND(l,"mask"))return 0;
 return fvGCLayerCurrent(c->host,data,l,token)&&fvGPCurrent(c)&&
  objc_getAssociatedObject(c->host,&fvGCRestoreKey)!=token;
}
static BOOL fvGCRadiusValid(double r,Rect b){
 return fvGNumber(r)&&r>0&&r<=b.size.width/2&&r<=b.size.height/2;
}
static BOOL fvGCValueMatches(FVHostCornerState *s,id l,unsigned i,BOOL applied){
 switch(i){
 case 0:return fvGCRadius(l)==(applied?s->radius:s->savedRadius);
 case 1:return fvGCCorners(l)==(applied?FVGCAllCorners:s->savedCorners);
 default:return fvGCClips(l)==(applied?1:s->savedClips);
 }
}
static void fvGCWrite(FVHostCornerState *s,id l,unsigned i,BOOL applied){
 switch(i){
 case 0:fvGCSetRadius(l,applied?s->radius:s->savedRadius);break;
 case 1:fvGCSetCorners(l,applied?FVGCAllCorners:s->savedCorners);break;
 default:fvGCSetClips(l,applied?1:s->savedClips);break;
 }
}
static void fvGCRestore(id h){
 if(!fvGMain()||!h)return;
 id busy=objc_getAssociatedObject(h,&fvGCBusyKey);
 if(busy){objc_setAssociatedObject(h,&fvGCRestoreKey,busy,1);return;}
 id data=objc_getAssociatedObject(h,&fvGCStateKey);if(!data)return;
 SEND(h,"retain");SEND(data,"retain");
 id token=SEND(objc_getClass("NSObject"),"new");
 id prior=objc_getAssociatedObject(h,&fvGBusyKey);SEND(prior,"retain");
 objc_setAssociatedObject(h,&fvGCBusyKey,token,1);
 objc_setAssociatedObject(h,&fvGBusyKey,token,1);
 FVHostCornerState *s=(FVHostCornerState*)SEND(data,"mutableBytes");
 id l=SEND(h,"layer");SEND(l,"retain");
 /* Scene/attachment may already be gone. Restore only this exact host layer,
  * property by property, and only while it still equals OUR last write.
  * Clear ownership BEFORE the setter; nested restore is deferred, never replayed. */
 if(l==s->layer)for(int i=2;i>=0;i--){
  unsigned bit=1u<<i;
  if(!fvGCLayerCurrent(h,data,l,token))break;
  BOOL own=(s->owned&bit)&&fvGCValueMatches(s,l,(unsigned)i,1);
  if(!fvGCLayerCurrent(h,data,l,token))break;
  s->owned&=~bit;
  if(own)fvGCWrite(s,l,(unsigned)i,0);
 }
 if(objc_getAssociatedObject(h,&fvGCStateKey)==data)objc_setAssociatedObject(h,&fvGCStateKey,0,1);
 if(objc_getAssociatedObject(h,&fvGCRestoreKey)==token)objc_setAssociatedObject(h,&fvGCRestoreKey,0,1);
 if(objc_getAssociatedObject(h,&fvGBusyKey)==token)objc_setAssociatedObject(h,&fvGBusyKey,prior,1);
 if(objc_getAssociatedObject(h,&fvGCBusyKey)==token)objc_setAssociatedObject(h,&fvGCBusyKey,0,1);
 SEND(l,"release");SEND(prior,"release");SEND(token,"release");SEND(data,"release");SEND(h,"release");
}
static void fvGCApply(FVPresentationContext *c){
 id h=c->host;
 if(!fvGMain()||!fvGPCurrent(c)||objc_getAssociatedObject(h,&fvGCBusyKey))return;
 id token=SEND(objc_getClass("NSObject"),"new");
 objc_setAssociatedObject(h,&fvGCBusyKey,token,1);
 id l=SEND(h,"layer");SEND(l,"retain");
 id data=objc_getAssociatedObject(h,&fvGCStateKey);SEND(data,"retain");
 FVHostCornerState *s=data?(FVHostCornerState*)SEND(data,"mutableBytes"):0;
 BOOL accepted=0;
 Rect b=rect(h,"bounds");
 if(!fvGRect(b)||!fvGNear(b.size.height,b.size.width*16.0/9.0)||
    !fvGIdentical(c->state,"parent",c->parent)||!fvGIdentical(c->state,"remote",c->remote))goto done;
 const char *selectors[]={"cornerRadius","setCornerRadius:","maskedCorners","setMaskedCorners:","masksToBounds","setMasksToBounds:","mask"};
 for(U i=0;i<sizeof selectors/sizeof selectors[0];i++)if(!fvGHas(l,selectors[i]))goto done;
 if(SEND(l,"mask"))goto done; /* A nonempty native/custom mask is never replaced. */
 if(s&&(s->geometry!=c->state||s->parent!=c->parent||s->remote!=c->remote||
    s->scene!=c->scene||s->cached!=c->cached||s->window!=SEND(h,"window")||s->layer!=l))goto done;
 if(!s){
  data=SEND(objc_getClass("NSMutableData"),"dataWithLength:",(U)sizeof(FVHostCornerState));
  if(!data)goto done;SEND(data,"retain");s=(FVHostCornerState*)SEND(data,"mutableBytes");
  *s=(FVHostCornerState){c->state,c->parent,c->remote,c->scene,c->cached,SEND(h,"window"),l,
   fvGCRadius(l),0,fvGCCorners(l),fvGCClips(l),0};
  s->radius=s->savedRadius;
  if(!fvGNumber(s->savedRadius)||s->savedRadius<0)goto done;
  objc_setAssociatedObject(h,&fvGCStateKey,data,1);
 }
 if(!fvGCReady(c,data,l,token,b))goto done;
 /* Prefer the nearest original host radius. If zero, sample the current item
  * radius without scaling/enlarging it. Never recycle our own applied radius. */
 double radius=s->savedRadius;
 if(!fvGCRadiusValid(radius,b)){
  id itemLayer=SEND(c->parent,"layer");SEND(itemLayer,"retain");
  radius=fvGHas(itemLayer,"cornerRadius")?fvGCRadius(itemLayer):0;
  if(SEND(c->parent,"layer")!=itemLayer)radius=0;
  SEND(itemLayer,"release");
 }
 if(!fvGCRadiusValid(radius,b))goto done;
 for(unsigned i=0;i<3;i++){
  unsigned bit=1u<<i;
  BOOL expected=fvGCValueMatches(s,l,i,(s->owned&bit)!=0);
  if(!fvGCReady(c,data,l,token,b)||!expected)goto done;
  /* Do not retire the previous radius write until a newer sample is sent. */
  double previous=s->radius;
  BOOL same=i==0?fvGCRadius(l)==radius:fvGCValueMatches(s,l,i,1);
  if(!fvGCReady(c,data,l,token,b))goto done;
  if(i==0)s->radius=radius;
  if(!same){s->owned|=bit;fvGCWrite(s,l,i,1);}
  BOOL matches=fvGCValueMatches(s,l,i,1);
  if(!matches&&i==0&&fvGCRadius(l)==previous)s->radius=previous;
  if(!matches||!fvGCReady(c,data,l,token,b))goto done;
 }
 for(unsigned i=0;i<3;i++)if(!fvGCValueMatches(s,l,i,1)||!fvGCReady(c,data,l,token,b))goto done;
 accepted=1;
 done:
 if(objc_getAssociatedObject(h,&fvGCRestoreKey)==token)accepted=0;
 if(objc_getAssociatedObject(h,&fvGCRestoreKey)==token)objc_setAssociatedObject(h,&fvGCRestoreKey,0,1);
 if(objc_getAssociatedObject(h,&fvGCBusyKey)==token)objc_setAssociatedObject(h,&fvGCBusyKey,0,1);
 /* A detach/restore reentered a getter or setter: roll back the still-owned
  * subset even if Scene restoration is unavailable. Never finish the clip. */
 if(!accepted&&data&&objc_getAssociatedObject(h,&fvGCStateKey)==data)fvGCRestore(h);
 SEND(data,"release");SEND(l,"release");SEND(token,"release");
}
