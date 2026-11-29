from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parent
# Extract exact definitions without rebuilding their decisions.
def extract(s,signature):
 a=s.index(signature);p=s.index('{',a);depth=1;i=p+1
 while depth:
  depth+=(s[i]=='{')-(s[i]=='}');i+=1
 return s[a:i]
source=(R/'FVIndependent16x9.inc').read_text();recovery=(R/'FVNativeAspectRecovery.inc').read_text()
code=r'''#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
typedef void *id;typedef void *Class;
typedef struct{double x,y;}Point;typedef struct{double width,height;}Size;typedef struct{Point origin;Size size;}Rect;
static int fvI169WindowRatioSeen,checks,itemExists=1,imageTrusted=1,abiOK=1,screenExists=1;static int itemTag,hostTag,screenTag;
static const char *className="_TtC12floatingView17FVAppDispatchItem";
static Rect itemBounds={{0,0},{344,611.5555555555555}},screenBounds={{0,0},{430,932}};
static id objc_getClass(const char *name){return (id)name;}
static id fvI169Object(id o,const char *name){(void)o;return !strcmp(name,"superview")?(itemExists?&itemTag:0):!strcmp(name,"mainScreen")?(screenExists?&screenTag:0):0;}
static Class object_getClass(id o){return o;}
static const char *class_getName(Class cls){(void)cls;return className;}
static int fvN169ImageTrusted(Class cls){(void)cls;return imageTrusted;}
static int fvI169ABI(id o,const char *sel,const char *type){(void)o;(void)sel;(void)type;return abiOK;}
static Rect rect(id o,const char *sel){(void)sel;return o==&screenTag?screenBounds:itemBounds;}
static int fvI169RectOK(Rect r){return isfinite(r.origin.x)&&isfinite(r.origin.y)&&isfinite(r.size.width)&&isfinite(r.size.height)&&r.size.width>0&&r.size.height>0;}
#define CHECK(x) do{checks++;assert(x);}while(0)
'''+extract(source,'static int fvI169ReadNativeItemRatio(')+'\n'+extract(recovery,'static int fvN169RecoveryBaseline(')+r'''
int main(void){
 for(int i=1;i<=500;i++){
  itemBounds=(Rect){{0,0},{i,i*16.0/9.0}};CHECK(fvI169ReadNativeItemRatio(&hostTag)==1);CHECK(fvI169WindowRatioSeen==1);
  itemBounds=(Rect){{0,0},{i*16.0/9.0,i}};CHECK(fvI169ReadNativeItemRatio(&hostTag)==1);
 }
 itemBounds=(Rect){{0,0},{344,745.6}};CHECK(fvI169ReadNativeItemRatio(&hostTag)==-1);CHECK(fvI169WindowRatioSeen==-1);
 itemExists=0;CHECK(fvI169ReadNativeItemRatio(&hostTag)==0);itemExists=1;
 imageTrusted=0;CHECK(fvI169ReadNativeItemRatio(&hostTag)==0);imageTrusted=1;
 className="OtherItem";CHECK(fvI169ReadNativeItemRatio(&hostTag)==0);className="_TtC12floatingView17FVAppDispatchItem";
 abiOK=0;CHECK(fvI169ReadNativeItemRatio(&hostTag)==0);abiOK=1;
 itemBounds.size.width=NAN;CHECK(fvI169ReadNativeItemRatio(&hostTag)==0);
 CHECK(fvN169RecoveryBaseline(430.0/932));CHECK(fvN169RecoveryBaseline(932.0/430));CHECK(!fvN169RecoveryBaseline(0.77));CHECK(!fvN169RecoveryBaseline(9.0/16));
 screenBounds=(Rect){{0,0},{414,736}};CHECK(fvN169RecoveryBaseline(9.0/16));CHECK(!fvN169RecoveryBaseline(430.0/932));
 screenBounds.size.height=0;CHECK(!fvN169RecoveryBaseline(9.0/16));screenBounds.size.height=736;
 screenExists=0;CHECK(!fvN169RecoveryBaseline(9.0/16));screenExists=1;abiOK=0;CHECK(!fvN169RecoveryBaseline(9.0/16));
 printf("PASS actual window-boundary and native baseline getters: %d checks; no view writes\n",checks);return 0;
}
'''
with tempfile.TemporaryDirectory(prefix='fv169-startup-') as td:
 p=Path(td)/'test.c';exe=Path(td)/'test';p.write_text(code)
 subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror',str(p),'-lm','-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
main=(R/'FVIndependent.c').read_text()
assert '#elif defined(FV_INDEPENDENT_16X9)\n install(0);' in main
assert '#ifdef FV_INDEPENDENT_16X9\n if(fvN169ImageHeaderTrusted(header))dispatch_async_f(&_dispatch_main_q,0,install);' in main
assert source.index('fvI169ReadNativeItemRatio(host)!=1')<source.index('setrect(copy,"setFrame:",target);')
assert 'fvN169DiscoverExisting();' in source and 'fvN169RecoveryInstall();' in source
assert 'runtime169Status037' in main and 'runtime169Status037' in source
assert 'Swift' in recovery and '*current=0' in recovery
for banned in ('setBounds:','setTransform:','setFrame:','layoutSubviews','onResizeEvent:','UIKeyboardWill'):
 assert banned not in recovery,banned
print('PASS startup wiring: discover pre-existing empty native view, image-triggered retry, no second async hop; Scene changes gated by real 16:9 Item bounds; settings exposes runtime rejection')
