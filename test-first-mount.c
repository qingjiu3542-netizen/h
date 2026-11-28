#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "FVFirstMountCore.h"
#include "FVRatioActivationCore.h"
int main(void){
 int objects[12]={0};const void *p[10];
 for(int i=0;i<5;i++)p[2*i]=p[2*i+1]=&objects[i];
 int count=0;
 for(long o=1;o<=4;o++){
  assert(fvFirstMountCurrent(p[0],p[1],p[2],p[3],p[4],p[5],p[6],p[7],p[8],p[9],o,o));count++;
  for(int i=0;i<10;i++){
   const void *saved=p[i];p[i]=0;
   assert(!fvFirstMountCurrent(p[0],p[1],p[2],p[3],p[4],p[5],p[6],p[7],p[8],p[9],o,o));count++;
   p[i]=&objects[11];
   assert(!fvFirstMountCurrent(p[0],p[1],p[2],p[3],p[4],p[5],p[6],p[7],p[8],p[9],o,o));count++;
   p[i]=saved;
  }
  for(long n=-1;n<=6;n++)if(n!=o){
   assert(!fvFirstMountCurrent(p[0],p[1],p[2],p[3],p[4],p[5],p[6],p[7],p[8],p[9],o,n));count++;
  }
 }
 double w=0,h=0;
 for(long o=1;o<=4;o++){
  int landscape=o>=3;
  assert(fvRatioSceneSize(landscape?932:430,landscape?430:932,o,&w,&h));
  double visibleW=landscape?h:w;
  double visibleH=landscape?w:h;
  assert(visibleW==414 && visibleH==764);
  assert(__builtin_fabs(visibleH/visibleW-764.0/414.0)<1e-12);
 }
 for(int nw=320;nw<=1024;nw+=32){
  assert(fvRatioSceneSize(nw,nw*2.0,1,&w,&h));
  assert(w==414&&h==764);
  assert(fvRatioSceneSize(nw*2.0,nw,3,&w,&h));
  assert(w==764&&h==414);
 }
 assert(!fvRatioSceneSize(NAN,932,1,&w,&h));
 assert(!fvRatioSceneSize(430,INFINITY,1,&w,&h));
 assert(!fvRatioSceneSize(430,932,1,0,&h));
 assert(!fvRatioSceneSize(932,430,1,&w,&h));
 assert(!fvRatioSceneSize(430,932,4,&w,&h));
 assert(!fvRatioSceneSize(0,932,1,&w,&h));
 assert(!fvRatioSceneSize(430,932,0,&w,&h));
 for(long o=1;o<=4;o++){
  double x=0,y=0,w2=0,h2=0,nw=o>=3?932:430,nh=o>=3?430:932;
  assert(fvRatioSceneBottomAligned(0,0,nw,nh,o,&x,&y,&w2,&h2));
  assert(fabs(x)<1e-12&&fabs(y+h2-nh)<1e-12);
 }
 {
  double x=0,y=0,w2=0,h2=0;
  assert(fvRatioSceneBottomAligned(17,23,932,430,3,&x,&y,&w2,&h2));
  assert(fabs(x-17)<1e-12&&fabs(y-39)<1e-12);
  assert(w2==764&&h2==414);
 }
 assert(!fvRatioSceneBottomAligned(0,0,430,932,0,0,0,0,0));
 assert(!fvRatioSceneBottomAligned(0,0,0,932,1,0,0,0,0));
 for(long o=1;o<=4;o++){
  double sw=o>=3?764:414,sh=o>=3?414:764,hostW=319.5,hostH=hostW*764.0/414.0;
  double scale=hostW/(o>=3?sh:sw),ra,rb,rc,rd;
  ra=o==1?scale:(o==2?-scale:0);rb=o==3?scale:(o==4?-scale:0);rc=-rb;rd=ra;
  assert(fvRatioPresentationMatches(hostW,hostH,hostW,hostH,sw,sh,
   hostW/2,hostH/2,ra,rb,rc,rd,sw,sh,o));
  assert(!fvRatioPresentationMatches(hostW,hostH,hostW,hostH,sw,932,
   hostW/2,hostH/2,ra,rb,rc,rd,sw,sh,o));
 }
 int objects2[8]={0};FVRAMount saved={&objects2[0],0,&objects2[1],&objects2[2],&objects2[3],&objects2[4]};
 FVRAMount live={&objects2[0],0,&objects2[1],&objects2[2],&objects2[3],&objects2[4]};
 assert(fvRAMountRetryCurrent(saved,live,1,0));
 live.scene=&objects2[5];assert(fvRAMountRetryCurrent(saved,live,1,0)); /* first scene arrival */
 saved.scene=&objects2[5];assert(fvRAMountRetryCurrent(saved,live,1,0));
 live.scene=0;assert(!fvRAMountRetryCurrent(saved,live,1,0));
 live.scene=&objects2[7];assert(!fvRAMountRetryCurrent(saved,live,1,0));
 live.scene=&objects2[5];live.token=&objects2[6];assert(!fvRAMountRetryCurrent(saved,live,1,0));
 puts("PASS shared Scene dimensions, first-mount identity and nil-scene retry");
 assert(count==112);return 0;
}
