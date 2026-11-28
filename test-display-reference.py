#!/usr/bin/env python3
"""Run the real FVDisplayReference high-level functions against C ABI mocks.
Only the lowest ObjC/runtime adapters are mocked; source/signature and transaction
wiring checks read the production .inc files directly. This is not UIKit evidence.
"""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent
prod = (ROOT / "FVDisplayReference.inc").read_text()
# Keep fvDRABI itself real; substitute only adapters below it. Extract the high-
# level functions verbatim so changes to their ownership/decision logic are tested.
abi_start = prod.index("static BOOL fvDRABI(")
abi_end = prod.index("static id fvDRGet(", abi_start)
logic_start = prod.index("static Rect fvDRTarget(", abi_end)
logic_end = prod.rindex("#endif")
abi = prod[abi_start:abi_end]
logic = prod[logic_start:logic_end]

# The production file owns the selectors and exact encodings. Catch accidental
# signature drift even though the platform's objc_msgSend ABI is replaced below.
for fragment in (
    'fvDRABI(o,"displayConfiguration","@@:")',
    'fvDRABI(o,"setDisplayConfiguration:","v@:@")',
    'fvDRABI(o,sel,"{CGRect={CGPoint=dd}{CGSize=dd}}@:")',
    'fvDRABI(o,"copyWithOverrideBounds:","@@:{CGRect={CGPoint=dd}{CGSize=dd}}")',
    'fvDRABI(a,"pixelSize","{CGSize=dd}@:")',
):
    assert fragment in prod, f"production ABI signature changed/missing: {fragment}"

prefix = r'''
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef signed char BOOL;
typedef struct { double x,y; } Point;
typedef struct { double width,height; } Size;
typedef struct { Point origin; Size size; } Rect;
typedef struct Obj Obj; typedef Obj *id; typedef Obj *Class;
typedef const char *SEL; typedef const char *Method; typedef unsigned long U;
#define S(x) (x)
#define CGRectSig "{CGRect={CGPoint=dd}{CGSize=dd}}@:"
#define CGSizeSig "{CGSize=dd}@:\n"
struct Obj {
 int refs, kind; /* 1 = display config, 2 = settings/cache holder, 3 = state */
 id display;
 Rect bounds, reference, native;
 Size pixels;
 const char *missing, *badSel, *badEncoding;
};
static Obj original, settings, cached, state, external;
static Obj *objects[] = {&original,&settings,&cached,&state,&external};
static id allocated[64]; static int nallocated, copyFault;
static BOOL near(double a,double b){return fabs(a-b)<.001;}
static BOOL same(Rect a,Rect b){return near(a.origin.x,b.origin.x)&&near(a.origin.y,b.origin.y)&&near(a.size.width,b.size.width)&&near(a.size.height,b.size.height);}
static BOOL validRect(Rect r){return isfinite(r.origin.x)&&isfinite(r.origin.y)&&isfinite(r.size.width)&&isfinite(r.size.height)&&r.size.width>0&&r.size.height>0;}
static void retain(id o){if(o){assert(o->refs>0);o->refs++;}}
static void release(id o){if(o){assert(o->refs>0);o->refs--;}}
static id object_getClass(id o){return o;}
static const char *encoding(const char *sel){
 if(!strcmp(sel,"displayConfiguration"))return "@@:";
 if(!strcmp(sel,"setDisplayConfiguration:"))return "v@:@";
 if(!strcmp(sel,"isEqual:"))return "B@:@";
 if(!strcmp(sel,"bounds")||!strcmp(sel,"referenceBounds")||!strcmp(sel,"_nativeBounds"))return CGRectSig;
 if(!strcmp(sel,"pixelSize"))return "{CGSize=dd}@:";
 if(!strcmp(sel,"copyWithOverrideBounds:"))return "@@:{CGRect={CGPoint=dd}{CGSize=dd}}";
 return NULL;
}
static Method class_getInstanceMethod(Class c,SEL sel){
 if(!c||!sel||(c->missing&&!strcmp(c->missing,sel)))return NULL;
 if(c->badSel&&!strcmp(c->badSel,sel))return c->badEncoding;
 return encoding(sel);
}
static const char *method_getTypeEncoding(Method m){return m;}
'''

adapters = r'''
#define fvGSameRect same
static id slots[3];static unsigned copies, sets;
static int key(const char*k){if(!strcmp(k,"displayOriginal"))return 0;if(!strcmp(k,"displayCacheOriginal"))return 1;if(!strcmp(k,"displayWritten"))return 2;assert(0);return 0;}
static id fvGGet(id d,const char*k){assert(d==&state);return slots[key(k)];}
static void fvGPut(id d,const char*k,id v){assert(d==&state);int i=key(k);retain(v);release(slots[i]);slots[i]=v;}
static id msg(id o,const char*s){if(!strcmp(s,"retain")){retain(o);return o;}assert(!strcmp(s,"release"));release(o);return 0;}
#define SEND(o,s) msg(o,s)
static id fvDRGet(id o){return fvDRABI(o,"displayConfiguration","@@:")?o->display:0;}
static BOOL fvDREqual(id a,id b){return a&&b&&(a==b||(same(a->bounds,b->bounds)&&same(a->reference,b->reference)&&same(a->native,b->native)&&near(a->pixels.width,b->pixels.width)&&near(a->pixels.height,b->pixels.height)));}
static BOOL fvDRSet(id o,id d){if(!d||!fvDRABI(o,"setDisplayConfiguration:","v@:@"))return 0;o->display=d;sets++;return fvDREqual(fvDRGet(o),d);}
static BOOL fvDRRect(id o,const char*s,Rect*out){if(!fvDRABI(o,s,CGRectSig))return 0;*out=!strcmp(s,"bounds")?o->bounds:!strcmp(s,"referenceBounds")?o->reference:o->native;return validRect(*out);}
static id fvDRCopy(id o,Rect b){
 if(!fvDRABI(o,"copyWithOverrideBounds:","@@:{CGRect={CGPoint=dd}{CGSize=dd}}"))return 0;
 assert(nallocated<64);id d=calloc(1,sizeof *d);assert(d);*d=*o;d->refs=1;d->bounds=b;d->reference=b;
 if(copyFault==1)d->reference=o->reference;if(copyFault==2)d->bounds=o->bounds;if(copyFault==3)d->pixels.width++;
 allocated[nallocated++]=d;copies++;return d;
}
static BOOL fvDRPhysical(id a,id b){Rect x,y;return fvDRRect(a,"_nativeBounds",&x)&&fvDRRect(b,"_nativeBounds",&y)&&same(x,y)&&fvDRABI(a,"pixelSize","{CGSize=dd}@:")&&fvDRABI(b,"pixelSize","{CGSize=dd}@:")&&near(a->pixels.width,b->pixels.width)&&near(a->pixels.height,b->pixels.height);}
'''
main = r'''
static void clear(void){
 settings.display=cached.display=&original;
 for(int i=0;i<3;i++){release(slots[i]);slots[i]=0;}
 for(int i=0;i<nallocated;i++){assert(allocated[i]->refs==0);free(allocated[i]);}
 nallocated=0;for(unsigned i=0;i<sizeof objects/sizeof objects[0];i++)assert(objects[i]->refs==1);
}
static void reset(int landscape){
 memset(&original,0,sizeof original);memset(&settings,0,sizeof settings);memset(&cached,0,sizeof cached);memset(&state,0,sizeof state);memset(&external,0,sizeof external);
 for(unsigned i=0;i<sizeof objects/sizeof objects[0];i++)objects[i]->refs=1;
 original.bounds=(Rect){{3,5},{landscape?932:430,landscape?430:932}};original.reference=original.bounds;
 original.native=(Rect){{0,0},{1290,2796}};original.pixels=(Size){1290,2796};
 external=original;external.bounds.size.width+=8;external.reference=external.bounds;
 settings.display=cached.display=&original;copies=sets=0;copyFault=0;
}
int main(void){unsigned cases=0;
 for(int landscape=0;landscape<2;landscape++){
  reset(landscape);Rect r=fvDRTarget(original.bounds);assert(r.origin.x==3&&r.origin.y==5);
  assert(r.size.width==(landscape?764:414)&&r.size.height==(landscape?414:764));
  id w=fvDRPrepare(&state,&settings,&cached);assert(w&&copies==1&&fvDRValid(w,&original));
  assert(fvGGet(&state,"displayOriginal")==&original&&fvGGet(&state,"displayCacheOriginal")==&original);
  assert(fvDRPrepare(&state,&settings,&cached)==w&&copies==1);
  settings.display=w;assert(fvDRAccepted(&state,&settings));assert(fvDRCache(&state,&cached,0)&&cached.display==w);
  assert(!fvDRRestored(&state,&settings));Obj copy=settings;copy.refs=1;
  assert(fvDRRestoreCopy(&state,&settings,&copy)&&copy.display==&original);
  settings.display=copy.display;assert(fvDRRestored(&state,&settings));assert(fvDRCache(&state,&cached,1)&&cached.display==&original);
  clear();cases++;
 }
 for(int fault=1;fault<=3;fault++){
  reset(0);copyFault=fault;assert(!fvDRPrepare(&state,&settings,&cached));assert(!slots[0]&&!slots[1]&&!slots[2]);assert(settings.display==&original);clear();cases++;
 }
 const char *missing[]={"bounds","referenceBounds","_nativeBounds","copyWithOverrideBounds:"};
 for(unsigned i=0;i<4;i++){reset(0);original.missing=missing[i];assert(!fvDRPrepare(&state,&settings,&cached));clear();cases++;}
 reset(0);cached.missing="setDisplayConfiguration:";assert(!fvDRPrepare(&state,&settings,&cached));clear();cases++;
 reset(0);cached.display=&external;assert(!fvDRPrepare(&state,&settings,&cached));clear();cases++;
 reset(0);id w=fvDRPrepare(&state,&settings,&cached);assert(w);settings.display=cached.display=w;
 settings.display=&external;assert(!fvDRPrepare(&state,&settings,&cached));assert(!fvDRAccepted(&state,&settings));
 Obj copy=settings;assert(fvDRRestoreCopy(&state,&settings,&copy)&&copy.display==&external);
 assert(fvDRRestored(&state,&settings));cached.display=&external;assert(fvDRCache(&state,&cached,1)&&cached.display==&external);
 assert(!fvDRCache(&state,&cached,0));clear();cases++;
 reset(0);assert(fvDRRestored(&state,&settings)&&fvDRCache(&state,&cached,1));clear();cases++;
 reset(0);assert(fvDRABI(&original,"bounds",CGRectSig));original.badSel="bounds";original.badEncoding="{CGSize=dd}16@0:8";
 assert(!fvDRABI(&original,"bounds",CGRectSig));original.badEncoding="{CGRect={CGPoint=dd}{CGSize=dd}}16@0:8";
 assert(fvDRABI(&original,"bounds",CGRectSig));original.badEncoding="{CGRect={CGPoint=dd}{CGSize=dd}}16@0:8@16";
 assert(!fvDRABI(&original,"bounds",CGRectSig));clear();cases++;
 printf("PASS actual display-reference decisions: %u cases, exact dimensions, invalid override/ABI, original ownership, external owner, restore, balanced refs\n",cases);
}
'''
with tempfile.TemporaryDirectory(prefix="fv-display-reference-") as td:
    p=Path(td);(p/'test.c').write_text(prefix+abi+adapters+logic+main)
    subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-Wno-misleading-indentation',str(p/'test.c'),'-lm','-o',str(p/'test')],check=True)
    subprocess.run([str(p/'test')],check=True)
g=(ROOT/'FVGeometry.inc').read_text();r=(ROOT/'FVRestore.inc').read_text()
submit=g[g.index('static BOOL fvGSceneFrame('):g.index('typedef struct {Size sceneSize;')]
assert submit.index('setrect(copy,"setFrame:",frame)')<submit.index('fvDRSet(copy,display)')<submit.index('SEND(scene,"updateSettings:withTransitionContext:completion:"')
assert 'fvDRAccepted(state,accepted)' in submit and 'fvDRCache(state,cached,0)' in submit
assert 'fvDRRestoreCopy(c->state,settings,copy)' in r and 'fvDRRestored(c->state,s)' in r
assert '#include "FVDisplayReference.inc"' in g and 'UIScreen' not in submit
print('PASS wiring: same fresh settings transaction, accepted display readback, native/fullscreen/teardown restoration; not a device test')
