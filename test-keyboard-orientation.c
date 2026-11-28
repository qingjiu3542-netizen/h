#include <assert.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include "FVKeyboardOrientationCore.h"
static int near(double a,double b){return fabs(a-b)<1e-7;}
static void rectNear(FVRect a,FVRect b){
 assert(near(a.x,b.x)&&near(a.y,b.y)&&near(a.width,b.width)&&near(a.height,b.height));
}
int main(void){
 const FVKOMatrix identity={1,0,0,1,0,0};
 const FVRect canvases[4]={{100,50,932,430},{100,50,430,932},
  {100,50,932,430},{100,50,430,932}};
 /* CW90: RIGHT strip -> bottom. CW270: LEFT strip -> bottom. */
 const FVRect keys[4]={{100,280,932,200},{330,50,200,932},
  {100,50,932,200},{100,50,200,932}};
 FVRect host={35,81,466,466*16.0/9.0};
 int plans=0,roundtrips=0,rejects=0;
 const double scales[]={.25,.5,1,2};
 for(unsigned q=0;q<4;q++)for(unsigned parentQ=0;parentQ<4;parentQ++)
 for(unsigned s=0;s<4;s++)for(int inner=0;inner<=1;inner++)for(int gap=0;gap<=6;gap+=3){
  FVKOMatrix parent;assert(fvKOQuarterTurn(parentQ,&parent));
  parent.a*=scales[s];parent.b*=scales[s];parent.c*=scales[s];parent.d*=scales[s];
  parent.tx=-70;parent.ty=130;
  FVKOPlan p;assert(fvKOPlan(canvases[q],keys[q],q,host,parent,.5,inner,gap,&p));plans++;
  assert(near(p.scale,.5)&&near(p.keysDock.x,host.x));
  assert(near(p.keysDock.width,466)&&near(p.keysDock.height,100));
  assert(near(p.keysDock.y,inner?host.y+host.height-gap-100:host.y+host.height));
  assert(near(p.reservedLogicalHeight,inner?(100+gap)/.5:0));
  assert(near(p.surfaceDock.width,466)&&near(p.surfaceDock.height,215));
  assert(near(p.surfaceDock.y+p.surfaceDock.height,p.keysDock.y+p.keysDock.height));
  for(int x=0;x<5;x++)for(int y=0;y<5;y++){
   FVKOPoint src={keys[q].x+keys[q].width*(.1+.2*x),keys[q].y+keys[q].height*(.1+.2*y)};
   FVKOPoint pp=fvKOMap(p.sourceToParent,src),dp=fvKOMap(parent,pp);
   FVKOPoint direct=fvKOMap(p.sourceToDock,src),back;
   assert(near(dp.x,direct.x)&&near(dp.y,direct.y));
   assert(fvKOKeyHit(&p,keys[q],pp,&back));
   assert(near(back.x,src.x)&&near(back.y,src.y));roundtrips++;
  }
  FVKOPoint blank={canvases[q].x+canvases[q].width/2,canvases[q].y+canvases[q].height/2},back;
  assert(!fvKOKeyHit(&p,keys[q],fvKOMap(p.sourceToParent,blank),&back));
 }
 /* Axis-aligned landscape and portrait remain identical to the old math. */
 for(int portrait=0;portrait<2;portrait++){
  FVRect c=portrait?(FVRect){-12,34,430,932}:canvases[0];
  FVRect k=portrait?(FVRect){-12,634,430,332}:keys[0];
  FVKeyboardDockPlan old;FVKOPlan p;
  assert(fvKeyboardDockPlanWithGap(c,k,host,.7,1,0,&old));
  assert(fvKOPlan(c,k,0,host,identity,.7,1,0,&p));
  rectNear(old.surface,p.surfaceDock);rectNear(old.keys,p.keysDock);plans++;
 }
 /* Key-height changes: candidate and emoji rows are measured, not constants. */
 for(int h=120;h<=320;h+=40){
  FVKOPlan p;FVRect k={100,480-h,932,h};
  assert(fvKOPlan(canvases[0],k,0,host,identity,.5,1,0,&p));
  assert(near(p.keysDock.height,h*.5));plans++;
 }
 FVKOPlan p;
#define REJECT(c,k,q,h,m,a,i,g) do { p.scale=123; \
 assert(!fvKOPlan(c,k,q,h,m,a,i,g,&p));assert(p.scale==0);rejects++; } while(0)
 REJECT(canvases[0],keys[0],4,host,identity,.5,1,0);
 REJECT(canvases[0],keys[0],1,host,identity,.5,1,0);
 REJECT(canvases[0],keys[0],0,host,identity,.5,2,0);
 REJECT(canvases[0],keys[0],0,host,identity,0,1,0);
 REJECT(canvases[0],keys[0],0,host,identity,NAN,1,0);
 REJECT(canvases[0],keys[0],0,host,identity,.5,1,-1);
 REJECT(canvases[0],keys[0],0,host,identity,.5,1,INFINITY);
 FVRect small={0,0,466,100};
 REJECT(canvases[0],keys[0],0,small,identity,.5,1,0);
 FVRect floating={200,280,400,200},outside={100,279,932,202};
 REJECT(canvases[0],floating,0,host,identity,.5,1,0);
 REJECT(canvases[0],outside,0,host,identity,.5,1,0);
 FVRect bad={DBL_MAX,0,DBL_MAX,430};
 REJECT(bad,keys[0],0,host,identity,.5,1,0);
 FVKOMatrix badMatrices[]={{0,0,0,0,0,0},{1,0,0,2,0,0},
  {-1,0,0,1,0,0},{1,.1,0,1,0,0},{.8,.6,-.6,.8,0,0},
  {1,0,0,1,NAN,0},{DBL_MIN/4,0,0,DBL_MIN/4,0,0}};
 for(unsigned i=0;i<sizeof badMatrices/sizeof *badMatrices;i++){
  REJECT(canvases[0],keys[0],0,host,badMatrices[i],.5,1,0);
 }
 assert(!fvKOPlan(canvases[0],keys[0],0,host,identity,.5,1,0,0));rejects++;
 printf("PASS orientation math: %d plans, %d inverse touch roundtrips, %d rejects\n",plans,roundtrips,rejects);
}
