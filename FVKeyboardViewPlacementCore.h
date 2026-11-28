#ifndef FV_KEYBOARD_VIEW_PLACEMENT_CORE_H
#define FV_KEYBOARD_VIEW_PLACEMENT_CORE_H
#include "FVKeyboardOrientationCore.h"
/* Converts an absolute bounds-coordinate -> parent-coordinate map to a
 * UIView linear transform and center. Only the UIKit default anchor (0.5,
 * 0.5), zero anchorPointZ and an affine identity layer sublayerTransform are
 * supported by this contract. Caller MUST verify those runtime properties.
 * Source coordinates must already be the view's bounds coordinates; this
 * function does not infer a screen/source orientation or overwrite bounds.
 * No UIView frame setter is meaningful with the resulting rotated transform.
 */
typedef struct {
 FVKOMatrix transform; /* translation deliberately zero */
 FVKOPoint center;
} FVKVPlacement;
static inline int fvKVPlacement(FVRect bounds,FVKOMatrix boundsToParent,
 FVKOPoint anchor,int layerGeometryVerified,FVKVPlacement *out){
 if(!out)return 0;
 *out=(FVKVPlacement){0};
 if(layerGeometryVerified!=1||anchor.x!=0.5||anchor.y!=0.5||
    !fvKORectValid(bounds)||!fvKOSimilarity(boundsToParent))return 0;
 FVKOPoint middle={bounds.x+bounds.width/2,bounds.y+bounds.height/2};
 FVKOPoint center=fvKOMap(boundsToParent,middle);
 if(!fvKAFinite(middle.x)||!fvKAFinite(middle.y)||
    !fvKAFinite(center.x)||!fvKAFinite(center.y))return 0;
 FVKOMatrix linear=boundsToParent;linear.tx=linear.ty=0;
 *out=(FVKVPlacement){linear,center};return 1;
}
/* Independent reconstruction of UIKit's default-anchor affine point map:
 * parentPoint = center + linear * (boundsPoint - boundsMidpoint).
 * Useful for readback validation; not an event forwarding implementation. */
static inline int fvKVReconstruct(FVRect bounds,FVKVPlacement placement,
 FVKOMatrix *out){
 if(!out)return 0;
 *out=(FVKOMatrix){0};
 if(!fvKORectValid(bounds)||!fvKOSimilarity(placement.transform)||
    placement.transform.tx!=0||placement.transform.ty!=0||
    !fvKAFinite(placement.center.x)||!fvKAFinite(placement.center.y))return 0;
 FVKOPoint offset=fvKOMap(placement.transform,(FVKOPoint){
  bounds.x+bounds.width/2,bounds.y+bounds.height/2});
 FVKOMatrix m=placement.transform;
 m.tx=placement.center.x-offset.x;m.ty=placement.center.y-offset.y;
 if(!fvKOMatrixFinite(m))return 0;
 *out=m;return 1;
}
#endif
