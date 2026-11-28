from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parent
s=(R/'FVIndependent.c').read_text();h=(R/'FVKeyboardHostRouteProbe.inc').read_text();g=(R/'FVKeyboardGeometryProbe.inc').read_text()
start=s.index('static volatile int fvDiagnosticState;');end=s.index('static id prefs(void)',start)
code=s[start:end]
a=h.index('static void fvKHLog(');b=h.index('static unsigned char fvKHCorrelationSalt;',a);code+=h[a:b]
prefix=r'''
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <assert.h>
typedef unsigned long U;typedef const char *id;
static unsigned opens,writes,closes,nslogs,strings;
static int open(const char*p,int flags,...){(void)p;(void)flags;opens++;return 9;}
static long write(int fd,const void*p,U n){(void)fd;(void)p;writes++;return (long)n;}
static int close(int fd){(void)fd;closes++;return 0;}
static id str(const char*s){strings++;return s;}
static void NSLog(id fmt,...){(void)fmt;nslogs++;}
'''
main=r'''
int main(void){
 assert(!fvDiagnosticsOn());rawTrace("constructor");trace("off");fvKHLog("off");
 assert(!opens&&!writes&&!closes&&!nslogs&&!strings);
 __atomic_store_n(&fvDiagnosticState,1,__ATOMIC_RELEASE);
 rawTrace("on");trace("on");fvKHLog("on");assert(opens==6&&writes==10&&closes==6&&nslogs==1&&strings==1);
 __atomic_store_n(&fvDiagnosticState,0,__ATOMIC_RELEASE);
 for(int i=0;i<100;i++){rawTrace("off");trace("off");fvKHLog("off");}
 assert(opens==6&&writes==10&&closes==6&&nslogs==1&&strings==1);
 puts("PASS actual raw/trace/KH gates: default no file opens, on appends, off zero writes or Foundation log calls");
}
'''
with tempfile.TemporaryDirectory(prefix='fv-diagnostics-') as td:
 p=Path(td);(p/'gate.c').write_text(prefix+code+main)
 subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror',str(p/'gate.c'),'-o',str(p/'gate')],check=True)
 subprocess.run([str(p/'gate')],check=True)
for sel,imp,typ in [('fvDiagnosticRead:','fvDiagnosticRead','@@:@'),('fvDiagnosticWrite:specifier:','fvDiagnosticWrite','v@:@@')]:
 assert f'class_addMethod(ratioController,S("{sel}"),(IMP){imp},"{typ}")' in s
assert 'diagnosticDefault=SEND(objc_getClass("NSNumber"),"numberWithBool:",0)' in s
assert 'com.minis.floatingview.aspect.diagnostics.changed' in s and 'CFNotificationCenterPostNotification' in s
body=s[s.index('static void startOnMain('):s.index('__attribute__((constructor))')]
assert body.index('fvDiagnosticObserve();')<body.index('trace(')
ctor=s[s.index('__attribute__((constructor))'):];assert 'prefs()' not in ctor and 'fvDiagnosticRefresh' not in ctor
report=g[g.index('static void fvKGPReport('):g.index('static void fvKGPSample(')]
assert report.index('if(!fvDiagnosticsOn())return;')<report.index('fvGGet(work,')
assert 'fvKDNativeFrame(layer);' in g and 'fvKDDock(work);' in g and 'fvKDQueue(work);' in g
assert '#ifndef FV_KEYBOARD_DOCK_EXPERIMENT\n if(!fvDiagnosticsOn()||!fvKGPBudget)return;' in g
record=h[h.index('static void fvKHRecord('):h.index('static FVKHBool fvKHShow(')]
assert record.index('fvSAEvent(kind,receiver,state)')<record.index('if(!fvDiagnosticsOn())return;')<record.index('int isMain=fvGMain()')
assert h.count('if(fvKHRecordsOn()&&!(scope.previous&')==9
assert 'unlink(' not in s and 'removeItemAtPath' not in s
print('PASS settings selector registration, main-queue cache initialization, Darwin refresh, no diagnostics tree scan when off; functional dock and cleanup preserved')
