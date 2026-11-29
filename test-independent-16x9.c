#include <assert.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include "FVIndependent16x9Core.h"
int main(void){
 unsigned cases=0;const double widths[]={320,375,390,414,430};
 for(unsigned i=0;i<5;i++)for(long o=1;o<=4;o++){
  int landscape=o>2;double w=landscape?932:widths[i],h=landscape?widths[i]:932,a=0,b=0,k=0,l=0;
  assert(fvI169Canvas(w,h,o,&a,&b));
  assert(fabs((landscape?a/b:b/a)-16.0/9.0)<1e-12);
  assert((landscape?b:a)==widths[i]);
  assert(fvI169KeyboardReference(o,&k,&l));
  assert(k==(landscape?764:414)&&l==(landscape?414:764));
  assert(fabs((landscape?k/l:l/k)-16.0/9.0)>0.01);cases++;
 }
 double a=0,b=0;
 assert(!fvI169Canvas(NAN,932,1,&a,&b));
 assert(!fvI169Canvas(430,INFINITY,1,&a,&b));
 assert(!fvI169Canvas(932,430,1,&a,&b));
 assert(!fvI169Canvas(430,932,3,&a,&b));
 assert(!fvI169Canvas(DBL_MAX,DBL_MAX,1,&a,&b));
 assert(!fvI169Canvas(430,932,0,&a,&b));
 assert(!fvI169Canvas(430,932,1,0,&b));cases+=7;
 for(long o=-1;o<7;o++){
  int ok=fvI169KeyboardReference(o,&a,&b);assert(ok==(o>=1&&o<=4));cases++;
 }
 for(unsigned mask=0;mask<256;mask++){
  int ok=fvI169KeyboardEligible(mask&1,mask&2,mask&4,mask&8,mask&16,mask&32,mask&64,mask&128);
  assert(ok==(mask==255));cases++;
 }
 printf("PASS independent 16:9 policy: %u canvas/reference separation and exact-owner cases\n",cases);
 return 0;
}
