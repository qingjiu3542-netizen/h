/* Per-app Scene display reference; never mutate UIScreen or a shared display.
 * copyWithOverrideBounds: preserves physical mode/pixels; verify both logical
 * bounds and referenceBounds on this runtime before submitting any mutation. */
#ifndef FV_DISPLAY_REFERENCE_INCLUDED
#define FV_DISPLAY_REFERENCE_INCLUDED 1
static BOOL fvDRABI(id o,const char *sel,const char *want){
 if(!o)return 0;Method m=class_getInstanceMethod(object_getClass(o),S(sel));
 const char *s=m?method_getTypeEncoding(m):0;char out[192];unsigned n=0;int depth=0;
 if(!s)return 0;
 for(;*s;s++){
  char c=*s;if(c=='\"'){while(s[1]&&s[1]!='\"')s++;if(s[1])s++;continue;}
  if(!depth&&c>='0'&&c<='9')continue;
  if(n+1>=sizeof out)return 0;out[n++]=c;
  if(c=='{')depth++;else if(c=='}'){if(!depth)return 0;depth--;}
 }
 out[n]=0;return !depth&&!__builtin_strcmp(out,want);
}
static id fvDRGet(id o){return fvDRABI(o,"displayConfiguration","@@:")?SEND(o,"displayConfiguration"):0;}
static BOOL fvDREqual(id a,id b){
 if(a==b)return a!=0;if(!a||!b)return 0;
 return (fvDRABI(a,"isEqual:","B@:@")||fvDRABI(a,"isEqual:","c@:@"))&&
  ((BOOL(*)(id,SEL,id))objc_msgSend)(a,S("isEqual:"),b);
}
static BOOL fvDRSet(id o,id display){
 if(!display||!fvDRABI(o,"setDisplayConfiguration:","v@:@"))return 0;
 SEND(o,"setDisplayConfiguration:",display);return fvDREqual(fvDRGet(o),display);
}
static BOOL fvDRRect(id o,const char *sel,Rect *out){
 if(!fvDRABI(o,sel,"{CGRect={CGPoint=dd}{CGSize=dd}}@:"))return 0;
 *out=rect(o,sel);return fvGRect(*out);
}
static id fvDRCopy(id o,Rect bounds){
 if(!fvDRABI(o,"copyWithOverrideBounds:","@@:{CGRect={CGPoint=dd}{CGSize=dd}}"))return 0;
 return ((id(*)(id,SEL,Rect))objc_msgSend)(o,S("copyWithOverrideBounds:"),bounds);
}
static BOOL fvDRPhysical(id a,id b){
 Rect x,y;if(!fvDRRect(a,"_nativeBounds",&x)||!fvDRRect(b,"_nativeBounds",&y)||!fvGSameRect(x,y))return 0;
 if(!fvDRABI(a,"pixelSize","{CGSize=dd}@:")||!fvDRABI(b,"pixelSize","{CGSize=dd}@:"))return 0;
 Size p=((Size(*)(id,SEL))objc_msgSend)(a,S("pixelSize"));
 Size q=((Size(*)(id,SEL))objc_msgSend)(b,S("pixelSize"));
 return fvGNear(p.width,q.width)&&fvGNear(p.height,q.height)&&p.width>0&&p.height>0;
}
static Rect fvDRTarget(Rect r){
 /* Display axes, unlike Scene axes, keep their own orientation. */
 BOOL landscape=r.size.width>r.size.height;
 r.size=(Size){landscape?736:414,landscape?414:736};return r;
}
static BOOL fvDRValid(id display,id original){
 Rect b,r,ob,orr;
 return fvDRRect(display,"bounds",&b)&&fvDRRect(display,"referenceBounds",&r)&&
  fvDRRect(original,"bounds",&ob)&&fvDRRect(original,"referenceBounds",&orr)&&
  fvGSameRect(b,fvDRTarget(ob))&&fvGSameRect(r,fvDRTarget(orr))&&fvDRPhysical(display,original);
}
static id fvDRPrepare(id state,id settings,id cached){
 id current=SEND(fvDRGet(settings),"retain"),cache=SEND(fvDRGet(cached),"retain"),copy=0,result=0;
 id original=fvGGet(state,"displayOriginal"),written=fvGGet(state,"displayWritten");
 if(!current||!cache)goto done;
 if(original){
  id co=fvGGet(state,"displayCacheOriginal");
  if((!fvDREqual(current,original)&&!fvDREqual(current,written))||
     (!fvDREqual(cache,co)&&!fvDREqual(cache,written)))goto done;
  if(written&&fvDRValid(written,original))result=written;
  goto done;
 }
 if(!fvDREqual(current,cache)||!fvDRABI(cached,"setDisplayConfiguration:","v@:@"))goto done;
 Rect bounds;if(!fvDRRect(current,"bounds",&bounds))goto done;
 copy=fvDRCopy(current,fvDRTarget(bounds));
 if(copy&&fvDRValid(copy,current)&&fvDREqual(fvDRGet(settings),current)&&fvDREqual(fvDRGet(cached),cache)){
  fvGPut(state,"displayOriginal",current);fvGPut(state,"displayCacheOriginal",cache);fvGPut(state,"displayWritten",copy);
  result=fvGGet(state,"displayWritten");
 }
 done:
 if(copy)SEND(copy,"release");SEND(cache,"release");SEND(current,"release");return result;
}
static BOOL fvDRAccepted(id state,id settings){
 SEND(settings,"retain");id current=SEND(fvDRGet(settings),"retain");
 id o=fvGGet(state,"displayOriginal"),w=fvGGet(state,"displayWritten");
 BOOL ok=o&&w&&fvDREqual(current,w)&&fvDRValid(current,o)&&fvDREqual(fvDRGet(settings),current);
 SEND(current,"release");SEND(settings,"release");return ok;
}
static BOOL fvDRCache(id state,id cached,BOOL restore){
 id current=fvDRGet(cached),w=fvGGet(state,"displayWritten");
 id original=fvGGet(state,"displayCacheOriginal");
 if(!w||!original)return restore;
 if(restore){
  /* A newer external owner wins: do not overwrite its configuration. */
  return !fvDREqual(current,w)||fvDRSet(cached,original);
 }
 if(!fvDREqual(current,original)&&!fvDREqual(current,w))return 0;
 return fvDREqual(current,w)||fvDRSet(cached,w);
}
static BOOL fvDRRestoreCopy(id state,id settings,id copy){
 id original=fvGGet(state,"displayOriginal"),w=fvGGet(state,"displayWritten");
 if(!original||!w)return 1;
 id current=fvDRGet(settings);
 if(!current)return 0;
 return !fvDREqual(current,w)||fvDRSet(copy,original);
}
static BOOL fvDRRestored(id state,id settings){
 id original=fvGGet(state,"displayOriginal"),w=fvGGet(state,"displayWritten");
 if(!original||!w)return 1;
 id current=fvDRGet(settings);
 return current&&(fvDREqual(current,original)||!fvDREqual(current,w));
}
#endif
