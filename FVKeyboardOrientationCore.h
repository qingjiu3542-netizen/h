#ifndef FV_KEYBOARD_ORIENTATION_CORE_H
#define FV_KEYBOARD_ORIENTATION_CORE_H
#include "FVKeyboardDockCore.h"
/* Math only. y-down coordinates; x'=a*x+c*y+tx, y'=b*x+d*y+ty.
 * q is an EXPLICIT source-canvas -> docking-axes clockwise quarter turn,
 * NOT UIInterfaceOrientation, Scene orientation, or device orientation.
 * Host is in docking axes. parentToDock maps the actual surface parent to
 * those axes. All rectangles refer to the same immutable geometry snapshot. */
typedef struct { double a,b,c,d,tx,ty; } FVKOMatrix;
typedef struct { double x,y; } FVKOPoint;
typedef struct {
 FVKOMatrix sourceToDock,sourceToParent,parentToSource;
 FVRect surfaceDock,keysDock;
 double scale,reservedLogicalHeight;
} FVKOPlan;
static inline FVKOPoint fvKOMap(FVKOMatrix m,FVKOPoint p){
 return (FVKOPoint){m.a*p.x+m.c*p.y+m.tx,m.b*p.x+m.d*p.y+m.ty};
}
/* Composition: result(p) = outer(inner(p)); no CG concat ambiguity. */
static inline FVKOMatrix fvKOCompose(FVKOMatrix o,FVKOMatrix i){
 return (FVKOMatrix){o.a*i.a+o.c*i.b,o.b*i.a+o.d*i.b,
  o.a*i.c+o.c*i.d,o.b*i.c+o.d*i.d,
  o.a*i.tx+o.c*i.ty+o.tx,o.b*i.tx+o.d*i.ty+o.ty};
}
static inline int fvKOMatrixFinite(FVKOMatrix m){
 return fvKAFinite(m.a)&&fvKAFinite(m.b)&&fvKAFinite(m.c)&&
  fvKAFinite(m.d)&&fvKAFinite(m.tx)&&fvKAFinite(m.ty);
}
/* Exact quarter-turn uniform similarities only: fail closed on skew,
 * reflection, arbitrary angles or anisotropic scale (no AABB approximations). */
static inline int fvKOSimilarity(FVKOMatrix m){
 return fvKOMatrixFinite(m)&&m.a==m.d&&m.b==-m.c&&
  ((m.a!=0&&m.b==0)||(m.a==0&&m.b!=0));
}
static inline int fvKOInverse(FVKOMatrix m,FVKOMatrix *out){
 if(!out)return 0;
 *out=(FVKOMatrix){0};
 if(!fvKOSimilarity(m))return 0;
 /* Avoid squaring a scale, which can overflow/underflow. */
 FVKOMatrix r=m.a!=0?(FVKOMatrix){1/m.a,0,0,1/m.a,0,0}:
  (FVKOMatrix){0,1/m.c,1/m.b,0,0,0};
 r.tx=-(r.a*m.tx+r.c*m.ty);r.ty=-(r.b*m.tx+r.d*m.ty);
 if(!fvKOSimilarity(r))return 0;
 *out=r;return 1;
}
static inline int fvKORectValid(FVRect r){
 return fvKAValidRect(r)&&fvKAFinite(r.x+r.width)&&fvKAFinite(r.y+r.height);
}
/* Transform all FOUR corners of the FULL canvas, including nonzero origin. */
static inline int fvKOBounds(FVKOMatrix m,FVRect r,FVRect *out){
 if(!out)return 0;
 *out=(FVRect){0};
 if(!fvKOMatrixFinite(m)||!fvKORectValid(r))return 0;
 double loX=0,loY=0,hiX=0,hiY=0;
 for(int n=0;n<4;n++){
  FVKOPoint p=fvKOMap(m,(FVKOPoint){r.x+(n&1?r.width:0),r.y+(n&2?r.height:0)});
  if(!fvKAFinite(p.x)||!fvKAFinite(p.y))return 0;
  if(!n){loX=hiX=p.x;loY=hiY=p.y;}
  else {
   if(p.x<loX)loX=p.x;
   if(p.x>hiX)hiX=p.x;
   if(p.y<loY)loY=p.y;
   if(p.y>hiY)hiY=p.y;
  }
 }
 FVRect b={loX,loY,hiX-loX,hiY-loY};
 if(!fvKORectValid(b))return 0;
 *out=b;return 1;
}
static inline int fvKOQuarterTurn(unsigned q,FVKOMatrix *out){
 if(!out)return 0;
 *out=(FVKOMatrix){0};
 const FVKOMatrix r[4]={{1,0,0,1,0,0},{0,1,-1,0,0,0},
  {-1,0,0,-1,0,0},{0,-1,1,0,0,0}};
 if(q>3)return 0;
 *out=r[q];return 1;
}
static inline int fvKOPlan(FVRect canvas,FVRect keys,unsigned q,
 FVRect host,FVKOMatrix parentToDock,double appScale,int inner,double gap,
 FVKOPlan *out){
 if(!out)return 0;
 *out=(FVKOPlan){0};
 FVKOMatrix rotation,dockToParent;
 FVRect rotatedCanvas,rotatedKeys;
 if((inner!=0&&inner!=1)||!fvKOQuarterTurn(q,&rotation)||
    !fvKOInverse(parentToDock,&dockToParent)||!fvKORectValid(host)||
    !fvKORectValid(canvas)||!fvKORectValid(keys))return 0;
 /* Containment before applying the existing half-point docking tolerance. */
 if(keys.x<canvas.x||keys.y<canvas.y||keys.x+keys.width>canvas.x+canvas.width||
    keys.y+keys.height>canvas.y+canvas.height)return 0;
 if(!fvKOBounds(rotation,canvas,&rotatedCanvas)||
    !fvKOBounds(rotation,keys,&rotatedKeys))return 0;
 FVKeyboardDockPlan p;
 if(!fvKeyboardDockPlanWithGap(rotatedCanvas,rotatedKeys,host,appScale,inner,gap,&p))return 0;
 FVKOMatrix fit={p.scale,0,0,p.scale,
  p.surface.x-p.scale*rotatedCanvas.x,p.surface.y-p.scale*rotatedCanvas.y};
 FVKOPlan result={0};
 result.sourceToDock=fvKOCompose(fit,rotation);
 result.sourceToParent=fvKOCompose(dockToParent,result.sourceToDock);
 if(!fvKOSimilarity(result.sourceToDock)||
    !fvKOInverse(result.sourceToParent,&result.parentToSource)||
    !fvKOBounds(result.sourceToDock,canvas,&result.surfaceDock)||
    !fvKOBounds(result.sourceToDock,keys,&result.keysDock))return 0;
 result.scale=p.scale;result.reservedLogicalHeight=p.reservedLogicalHeight;
 *out=result;return 1;
}
/* Pure inverse-coordinate hit math only. Does NOT route remote UIKit events.
 * Caller must pass the SAME source key rect used by the successful plan. */
static inline int fvKOKeyHit(const FVKOPlan *plan,FVRect keys,
 FVKOPoint parentPoint,FVKOPoint *sourcePoint){
 if(!sourcePoint)return 0;
 *sourcePoint=(FVKOPoint){0};
 if(!plan||!fvKORectValid(keys)||!fvKOSimilarity(plan->parentToSource)||
    !fvKAFinite(parentPoint.x)||!fvKAFinite(parentPoint.y))return 0;
 FVKOPoint p=fvKOMap(plan->parentToSource,parentPoint);
 if(!fvKAFinite(p.x)||!fvKAFinite(p.y))return 0;
 *sourcePoint=p;
 return p.x>=keys.x&&p.x<=keys.x+keys.width&&p.y>=keys.y&&p.y<=keys.y+keys.height;
}
#endif
