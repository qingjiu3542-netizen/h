#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <float.h>
#include "FVKeyboardViewPlacementCore.h"
static int near(double a,double b){return fabs(a-b)<1e-8;}
static void same(FVKOPoint a,FVKOPoint b){assert(near(a.x,b.x));assert(near(a.y,b.y));}
int main(void){
 unsigned cases=0,points=0;
 const FVRect bounds[]={{0,0,430,932},{-31,17,430,932},{89,-241,932,430}};
 const double scales[]={0.25,0.742,1,2};
 for(unsigned bi=0;bi<3;bi++)for(unsigned q=0;q<4;q++)
 for(unsigned si=0;si<4;si++){
  FVKOMatrix rotation;assert(fvKOQuarterTurn(q,&rotation));
  FVKOMatrix m=fvKOCompose((FVKOMatrix){scales[si],0,0,scales[si],-79,131},rotation);
  FVKVPlacement p;assert(fvKVPlacement(bounds[bi],m,(FVKOPoint){.5,.5},1,&p));
  assert(p.transform.tx==0&&p.transform.ty==0);
  FVKOMatrix rebuilt;assert(fvKVReconstruct(bounds[bi],p,&rebuilt));
  for(unsigned x=0;x<7;x++)for(unsigned y=0;y<7;y++){
   FVKOPoint local={bounds[bi].x+bounds[bi].width*x/6,
                   bounds[bi].y+bounds[bi].height*y/6};
   same(fvKOMap(m,local),fvKOMap(rebuilt,local));points++;
  }
  /* Nonzero bounds origin cannot be dropped when finding the anchor. */
  same(fvKOMap(m,(FVKOPoint){bounds[bi].x+bounds[bi].width/2,
                           bounds[bi].y+bounds[bi].height/2}),p.center);
  cases++;
 }
 FVKVPlacement p;
 FVKOMatrix id={1,0,0,1,0,0};FVRect b={0,0,430,932};
 assert(!fvKVPlacement(b,id,(FVKOPoint){0,.5},1,&p));
 assert(!fvKVPlacement(b,id,(FVKOPoint){.5,1},1,&p));
 assert(!fvKVPlacement(b,id,(FVKOPoint){.5,.5},0,&p));
 assert(!fvKVPlacement(b,id,(FVKOPoint){.5,.5},2,&p));
 assert(!fvKVPlacement(b,(FVKOMatrix){1,0,0,2,0,0},(FVKOPoint){.5,.5},1,&p));
 assert(!fvKVPlacement(b,(FVKOMatrix){-1,0,0,1,0,0},(FVKOPoint){.5,.5},1,&p));
 assert(!fvKVPlacement(b,(FVKOMatrix){1,0,0,1,NAN,0},(FVKOPoint){.5,.5},1,&p));
 assert(!fvKVPlacement((FVRect){0,0,-1,932},id,(FVKOPoint){.5,.5},1,&p));
 assert(!fvKVPlacement(b,id,(FVKOPoint){.5,.5},1,0));
 assert(!fvKVReconstruct(b,(FVKVPlacement){{1,0,0,1,2,0},{0,0}},&id));
 printf("PASS view placement: %u maps, %u independently reconstructed points, 10 rejects\n",cases,points);
 return 0;
}
