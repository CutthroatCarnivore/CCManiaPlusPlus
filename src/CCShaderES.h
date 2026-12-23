#ifndef CC_SHADER_ES_H
#define CC_SHADER_ES_H

#include <string>
#include <vector>

// CC fork: rewrites desktop GLSL 1.20 (what NotITG effects are written in) into
// the subset OpenGL ES 2 accepts: no uniform initializers and no implicit
// int-to-float conversion. Used on phones, where the renderer runs on gl4es.
struct CCUniformDefault {
  std::string sName;
  bool bInt = false;
  std::vector<float> v;
};

std::string CCConvertShaderToES(
    const std::string& sSource, std::vector<CCUniformDefault>& vDefaults);

#endif
