#!/usr/bin/env python3
"""Execute FVHostCorners.inc; replace only the six scalar ObjC ABI adapters.
No UIKit rendering/device evidence: all identity, ownership and rollback code is real.
"""
from pathlib import Path
import subprocess
import tempfile

R = Path(__file__).resolve().parent
source = (R / 'FVHostCorners.inc').read_text()
a = source.index('/* Scalar ABI adapters:')
b = source.index('/* End scalar ABI adapters. */') + len('/* End scalar ABI adapters. */')
source = source[:a] + source[b:]
prefix = r'''
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
typedef unsigned long U;typedef signed char BOOL;
typedef struct{double x,y;}Point;typedef struct{double width,height;}Size;
typedef struct{Point origin;Size size;}Rect;
typedef struct Obj Obj;typedef Obj* id;
struct Obj {int refs,automatic;id layer,parent,remote,scene,cached,state,window,mask;
 double radius;U corners;BOOL clips;Rect bounds;int writes[3];void*bytes;
 struct{const void*key;id value;}assoc[8];};
static Obj H,P,R,SC,CACHE,STATE,W,L,PL,L2,R2,SC2,CACHE2,STATE2,W2,MASK,NS,MD;
static id allocated[256];static int allocations,deadMessages,ratio,geometryOK,sceneOK,mainThread,rejectField;
static char fvGCStateKey,fvGCBusyKey,fvGCRestoreKey,fvGBusyKey;
static void fvGCRestore(id h);
static const char *trigger,*missing;static int action,occurrence,eventCount,fired;
static void fire(const char*event){
 if(!trigger||strcmp(event,trigger)||++eventCount!=occurrence)return;
 fired=1;trigger=0;
 switch(action){
 case 1:fvGCRestore(&H);break;case 2:H.remote=&R2;break;case 3:H.scene=&SC2;break;
 case 4:H.parent=0;break;case 5:H.state=&STATE2;break;case 6:H.layer=&L2;break;
 case 7:H.window=&W2;break;case 8:L.mask=&MASK;break;case 9:L.radius=7;break;
 case 10:geometryOK=0;break;case 11:ratio=0;break;case 12:H.cached=&CACHE2;break;
 default:assert(0);
 }
}
static id objc_getAssociatedObject(id o,const void*k){
 if(!o)return 0;for(int i=0;i<8;i++)if(o->assoc[i].key==k)return o->assoc[i].value;return 0;
}
static void objc_setAssociatedObject(id o,const void*k,id v,U policy){
 (void)policy;assert(o);int i=0;for(;i<8;i++)if(!o->assoc[i].key||o->assoc[i].key==k)break;
 assert(i<8);id old=o->assoc[i].value;if(v){assert(v->refs>0);v->refs++;}
 o->assoc[i].key=k;o->assoc[i].value=v;if(old){assert(old->refs>0);old->refs--;}
}
static id make(int automatic,U length){
 assert(allocations<256);id o=calloc(1,sizeof(Obj));assert(o);o->refs=1;o->automatic=automatic;
 if(length){o->bytes=calloc(1,length);assert(o->bytes);}allocated[allocations++]=o;return o;
}
static id objc_getClass(const char*n){if(!strcmp(n,"NSObject"))return &NS;assert(!strcmp(n,"NSMutableData"));return &MD;}
static id send(id o,const char*s,...){
 if(!o)return 0;if(o->refs<=0)deadMessages++;
 if(!strcmp(s,"retain")){o->refs++;return o;}if(!strcmp(s,"release")){o->refs--;assert(o->refs>=0);return 0;}
 if(!strcmp(s,"new"))return make(0,0);
 if(!strcmp(s,"dataWithLength:")){va_list ap;va_start(ap,s);U n=va_arg(ap,U);va_end(ap);return make(1,n);}
 if(!strcmp(s,"mutableBytes"))return (id)o->bytes;
 if(!strcmp(s,"layer")){id v=o->layer;fire(o==&H?"hostLayer":"itemLayer");return v;}
 if(!strcmp(s,"mask")){id v=o->mask;fire("mask");return v;}
 if(!strcmp(s,"window")){id v=o->window;fire("window");return v;}
 assert(!"unexpected selector");return 0;
}
#define SEND(o,s,...) send((o),(s),##__VA_ARGS__)
static BOOL fvGMain(void){return mainThread;}
static BOOL fvGNumber(double x){return isfinite(x)&&fabs(x)<1000000;}
static BOOL fvGNear(double a,double b){return fabs(a-b)<.001;}
static BOOL fvGRect(Rect b){return fvGNumber(b.origin.x)&&fvGNumber(b.origin.y)&&fvGNumber(b.size.width)&&fvGNumber(b.size.height)&&b.size.width>0&&b.size.height>0;}
static BOOL fvGSameRect(Rect a,Rect b){return fvGNear(a.origin.x,b.origin.x)&&fvGNear(a.origin.y,b.origin.y)&&fvGNear(a.size.width,b.size.width)&&fvGNear(a.size.height,b.size.height);}
static Rect rect(id o,const char*s){assert(!strcmp(s,"bounds"));Rect b=o->bounds;fire("bounds");return b;}
static BOOL fvGHas(id o,const char*s){return o&&(!missing||strcmp(missing,s));}
static BOOL fvGIdentical(id s,const char*k,id v){return (!strcmp(k,"parent")?s->parent:s->remote)==v;}
typedef struct {id host,scene,cached,remote,parent,state;long orientation;}FVPresentationContext;
static BOOL fvGPCurrent(void*v){FVPresentationContext*c=v;fire("current");return ratio&&H.state==c->state&&H.parent==c->parent&&H.remote==c->remote&&H.scene==c->scene&&H.cached==c->cached&&H.window==&W;}
static BOOL fvGPMatches(void*v,unsigned field){(void)v;(void)field;fire("matches");return geometryOK;}
static BOOL fvGFirstPresentationMatches(id h,id sc,id cache,id r,id p,id st,long o){(void)h;(void)sc;(void)cache;(void)r;(void)p;(void)st;(void)o;fire("presentation");return sceneOK&&geometryOK;}
static double fvGCRadius(id l){double v=l->radius;fire("radius");return v;}
static U fvGCCorners(id l){U v=l->corners;fire("corners");return v;}
static BOOL fvGCClips(id l){BOOL v=l->clips;fire("clips");return v;}
static void fvGCSetRadius(id l,double v){l->writes[0]++;fire("beforeRadius");if(rejectField!=0)l->radius=v;fire("setRadius");}
static void fvGCSetCorners(id l,U v){l->writes[1]++;fire("beforeCorners");if(rejectField!=1)l->corners=v;fire("setCorners");}
static void fvGCSetClips(id l,BOOL v){l->writes[2]++;fire("beforeClips");if(rejectField!=2)l->clips=v;fire("setClips");}
'''
main = r'''
static Obj* objects[]={&H,&P,&R,&SC,&CACHE,&STATE,&W,&L,&PL,&L2,&R2,&SC2,&CACHE2,&STATE2,&W2,&MASK,&NS,&MD};
static FVPresentationContext context(void){return (FVPresentationContext){&H,&SC,&CACHE,&R,&P,&STATE,1};}
static int writes(id o){return o->writes[0]+o->writes[1]+o->writes[2];}
static void finish(void){
 trigger=0;rejectField=-1;fvGCRestore(&H);
 assert(!objc_getAssociatedObject(&H,&fvGCStateKey));assert(!objc_getAssociatedObject(&H,&fvGCBusyKey));
 assert(!objc_getAssociatedObject(&H,&fvGCRestoreKey));assert(!objc_getAssociatedObject(&H,&fvGBusyKey));
 for(unsigned i=0;i<sizeof objects/sizeof objects[0];i++)assert(objects[i]->refs==1);
 for(int i=0;i<allocations;i++){id o=allocated[i];if(o->automatic)o->refs--;assert(o->refs==0);free(o->bytes);free(o);}
 assert(!deadMessages);allocations=0;
 assert(!writes(&PL)&&!writes(&R)&&!writes(&P));
}
static void reset(void){
 assert(allocations==0);for(unsigned i=0;i<sizeof objects/sizeof objects[0];i++){memset(objects[i],0,sizeof(Obj));objects[i]->refs=1;}
 H.layer=&L;P.layer=&PL;H.parent=&P;H.remote=&R;H.scene=&SC;H.cached=&CACHE;H.state=&STATE;H.window=&W;
 STATE.parent=&P;STATE.remote=&R;H.bounds=(Rect){{17,29},{180,320}};
 PL.radius=9;L.corners=L2.corners=3;ratio=geometryOK=sceneOK=mainThread=1;rejectField=-1;
 trigger=missing=0;fired=eventCount=deadMessages=0;occurrence=1;
}
static void apply(void){FVPresentationContext c=context();fvGCApply(&c);}
static void arm(const char*event,int a,int n){trigger=event;action=a;occurrence=n;eventCount=fired=0;}
static void baseline(void){assert(L.radius==0&&L.corners==3&&!L.clips);}
int main(void){
 int cases=0;
 reset();Rect before=H.bounds;apply();assert(L.radius==9&&L.corners==15&&L.clips&&writes(&L)==3);
 assert(fvGSameRect(before,H.bounds)&&!L.mask);apply();assert(writes(&L)==3);
 H.bounds=(Rect){{-12,8},{270,480}};apply();assert(writes(&L)==3&&!L.mask);
 PL.radius=8;apply();assert(L.radius==8&&writes(&L)==4);fvGCRestore(&H);baseline();finish();cases++;
 reset();L.radius=6;PL.radius=12;apply();assert(L.radius==6&&writes(&L)==2);fvGCRestore(&H);
 assert(L.radius==6&&L.corners==3&&!L.clips&&!L.writes[0]);finish();cases++;
 reset();L.radius=6;L.corners=15;L.clips=1;apply();assert(!writes(&L));finish();assert(!writes(&L));cases++;
 for(int n=0;n<7;n++){
  reset();switch(n){case 0:ratio=0;break;case 1:mainThread=0;break;case 2:geometryOK=0;break;
  case 3:sceneOK=0;break;case 4:H.bounds.size.height=932;break;case 5:H.bounds.size.width=NAN;break;case 6:PL.radius=0;break;}
  apply();assert(!writes(&L));finish();cases++;
 }
 const char* selectors[]={"cornerRadius","setCornerRadius:","maskedCorners","setMaskedCorners:","masksToBounds","setMasksToBounds:","mask"};
 for(unsigned i=0;i<sizeof selectors/sizeof selectors[0];i++){reset();missing=selectors[i];apply();assert(!writes(&L));finish();cases++;}
 reset();L.mask=&MASK;apply();assert(!writes(&L)&&L.mask==&MASK);finish();cases++;
 for(int n=0;n<3;n++){reset();PL.radius=n==0?NAN:n==1?INFINITY:1000;apply();assert(!writes(&L));finish();cases++;}
 for(int field=0;field<3;field++){
  reset();apply();if(field==0)L.radius=7;if(field==1)L.corners=5;if(field==2)L.clips=0;
  int count=L.writes[field];fvGCRestore(&H);assert(L.writes[field]==count);
  assert(L.radius==(field==0?7:0)&&L.corners==(U)(field==1?5:3)&&!L.clips);finish();cases++;
 }
 reset();apply();L.radius=7;L.corners=5;L.clips=0;fvGCRestore(&H);assert(writes(&L)==3);finish();cases++;
 reset();apply();L.mask=&MASK;fvGCRestore(&H);baseline();assert(L.mask==&MASK);finish();cases++;
 reset();apply();H.layer=&L2;fvGCRestore(&H);assert(writes(&L)==3&&!writes(&L2));finish();cases++;
 reset();apply();H.scene=0;H.parent=0;H.remote=0;H.state=0;H.window=0;fvGCRestore(&H);baseline();finish();cases++;
 reset();apply();PL.radius=8;rejectField=0;apply();assert(!objc_getAssociatedObject(&H,&fvGCStateKey));
 assert(L.corners==3&&!L.clips);rejectField=-1;finish();cases++;
 for(int field=0;field<3;field++){
  reset();rejectField=field;apply();assert(!objc_getAssociatedObject(&H,&fvGCStateKey));
  baseline();finish();cases++;
 }
 const char* setters[]={"beforeRadius","setRadius","beforeCorners","setCorners","beforeClips","setClips"};
 for(unsigned k=0;k<sizeof setters/sizeof setters[0];k++)for(int a=1;a<=12;a++){
  reset();arm(setters[k],a,1);apply();assert(fired);
  /* A same-scalar mutation INSIDE setCornerRadius:, before that setter's
   * own assignment, is overwritten by the setter and has no observable
   * readback. Do not pretend a post-setter ownership check can detect it. */
  if(k==0&&a==9){
   assert(L.radius==9&&L.corners==15&&L.clips);
   fvGCRestore(&H);baseline();finish();cases++;continue;
  }
  assert(!objc_getAssociatedObject(&H,&fvGCStateKey));
  assert(!writes(&L2)&&!L2.clips&&L2.corners==3);
  if(a!=6){assert(L.radius==(a==9?7:0)&&L.corners==3&&!L.clips);}
  if(a==8)assert(L.mask==&MASK);finish();cases++;
 }
 const char* getters[]={"hostLayer","itemLayer","mask","bounds","radius","corners","clips","window","matches","presentation"};
 for(unsigned k=0;k<sizeof getters/sizeof getters[0];k++){
  for(int n=1;n<120;n++){
   reset();arm(getters[k],1,n);apply();int hit=fired;trigger=0;
   if(hit){baseline();assert(!objc_getAssociatedObject(&H,&fvGCStateKey));cases++;}
   finish();if(!hit)break;
  }
 }
 const char* restores[]={"setRadius","setCorners","setClips"};
 for(unsigned k=0;k<sizeof restores/sizeof restores[0];k++){
  reset();apply();arm(restores[k],1,1);fvGCRestore(&H);assert(fired);baseline();finish();cases++;
 }
 reset();apply();L.radius=7;apply();assert(L.radius==7&&L.corners==3&&!L.clips);
 apply();assert(L.radius==7&&L.corners==15&&L.clips);fvGCRestore(&H);assert(L.radius==7&&L.corners==3&&!L.clips);finish();cases++;
 printf("PASS actual FVHostCorners.inc: %d mock cases; live bounds/radius, custom masks, per-property ownership, identity, setter/getter reentry, balanced lifetimes\\n",cases);
 return 0;
}
'''
with tempfile.TemporaryDirectory(prefix='fv-host-corners-') as td:
    c = Path(td) / 'test.c'
    exe = Path(td) / 'test'
    c.write_text(prefix + source + main)
    subprocess.run(['cc', '-std=c11', '-Wall', '-Wextra', '-Werror',
                    '-Wno-misleading-indentation', str(c), '-lm', '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)

geometry = (R / 'FVGeometry.inc').read_text()
restore = (R / 'FVRestore.inc').read_text()
assert geometry.index('int committed=fvPresentationCommit(&ops);') < geometry.index('fvGCApply(&presentation);')
assert geometry.index('fvGCApply(&presentation);') < geometry.index('SEND(state,"release");SEND(p,"release");')
entry = restore[restore.index('static FVRestoreResult fvGRestore('):]
assert entry.index('fvGCRestore(h);') < entry.index('if(!state)return FVRestoreDone;')
assert 'fvGRestore(h,1)' in geometry and 'fvGRestore(h,2)' in (R / 'FVLifecycle.inc').read_text()
assert 'setMask:' not in source and 'hitTest:' not in source and 'pointInside:' not in source
print('PASS integration: verified geometry only; restore before Scene availability; fullscreen/detach routes; no mask or touch overrides')
