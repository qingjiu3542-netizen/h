/* Independent 16:9 policy. Never use the keyboard reference as an app size.
 * Native window placement/animation is deliberately absent from this module. */
#ifndef FV_INDEPENDENT_16X9_CORE_H
#define FV_INDEPENDENT_16X9_CORE_H
static inline int fvI169Canvas(double width,double height,long orientation,
 double *outWidth,double *outHeight){
 if(!outWidth||!outHeight||orientation<1||orientation>4||
  !__builtin_isfinite(width)||!__builtin_isfinite(height)||width<=0||height<=0)return 0;
 int landscape=orientation==3||orientation==4;
 if((landscape&&width<height)||(!landscape&&height<width))return 0;
 double shortEdge=landscape?height:width;
 double longEdge=shortEdge*(16.0/9.0);
 if(!__builtin_isfinite(longEdge)||longEdge<=0)return 0;
 *outWidth=landscape?longEdge:shortEdge;
 *outHeight=landscape?shortEdge:longEdge;
 return 1;
}
static inline int fvI169KeyboardReference(long orientation,double *width,double *height){
 if(!width||!height||orientation<1||orientation>4)return 0;
 int landscape=orientation==3||orientation==4;
 *width=landscape?764.0:414.0;
 *height=landscape?414.0:764.0;
 return 1;
}
/* Eligibility is all-or-nothing. A process-wide source match on its own is
 * insufficient: the receiver must also be the existing active keyboard window. */
static inline int fvI169KeyboardEligible(int mainThread,int enabledMode,int originalFinite,
 int exactWindow,int exactSource,int exactScene,int liveMount,int uniqueOwner){
 return mainThread&&enabledMode&&originalFinite&&exactWindow&&exactSource&&exactScene&&liveMount&&uniqueOwner;
}
#endif
