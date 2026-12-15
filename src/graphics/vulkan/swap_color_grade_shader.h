// Photo grade on the gamma-corrected image, using the existing swap storage
// descriptor. The FXAA input variant recomputes luma in alpha.
#pragma once
#include <string>

namespace rex::graphics::vulkan {
inline std::string SwapColorGradeSource(bool fxaa) {
  std::string source="#version 450\n";
  if (fxaa) source+="#define XE_GRADE_FXAA 1\n";
  source+=R"glsl(
layout(local_size_x=16,local_size_y=8,local_size_z=1) in;
#ifdef XE_GRADE_FXAA
layout(set=0,binding=0,rgba16f) uniform image2D destination;
#else
layout(set=0,binding=0,rgb10_a2) uniform image2D destination;
#endif
layout(push_constant,std430) uniform Grade {
  uvec2 size;
  float contrast;
  float gamma;
  vec4 row_r;
  vec4 row_g;
  vec4 row_b;
  vec4 shadows;
  vec4 highlights;
  vec4 fade;
} grade;
void main() {
  uvec2 pixel=gl_GlobalInvocationID.xy;
  if(any(greaterThanEqual(pixel,grade.size))) return;
  vec4 texel=imageLoad(destination,ivec2(pixel));
  vec3 c=clamp(vec3(dot(grade.row_r.rgb,texel.rgb)+grade.row_r.w,
                    dot(grade.row_g.rgb,texel.rgb)+grade.row_g.w,
                    dot(grade.row_b.rgb,texel.rgb)+grade.row_b.w),0.0,1.0);
  float p=clamp(grade.shadows.w,0.05,0.95);
  vec3 lo=p*pow(max(c/p,vec3(1e-6)),vec3(grade.contrast));
  vec3 hi=1.0-(1.0-p)*pow(max((1.0-c)/(1.0-p),vec3(1e-6)),vec3(grade.contrast));
  c=mix(hi,lo,lessThan(c,vec3(p)));
  c=pow(max(c,vec3(1e-5)),vec3(grade.gamma));
  float luma=dot(c,vec3(0.2126,0.7152,0.0722));
  c+=grade.shadows.rgb*(1.0-luma)*(1.0-luma)+grade.highlights.rgb*luma*luma;
  c=clamp(mix(c,grade.fade.rgb,grade.fade.w),0.0,1.0);
#ifdef XE_GRADE_FXAA
  texel.a=dot(c,vec3(0.299,0.587,0.114));
#endif
  imageStore(destination,ivec2(pixel),vec4(c,texel.a));
}
)glsl";
  return source;
}
}  // namespace rex::graphics::vulkan
