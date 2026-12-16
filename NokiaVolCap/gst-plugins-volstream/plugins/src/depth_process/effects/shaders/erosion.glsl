#version 330 core
in vec2 v_texcoord;
uniform sampler2D tex;
uniform float width;
uniform float height;
uniform int count;
out vec4 outColor;

vec2 offset3[9] = vec2[](
  vec2(-1.0, 1.0), vec2(0.0, 1.0), vec2(1.0, 1.0),
  vec2(-1.0, 0.0), vec2(0.0, 0.0), vec2(1.0, 0.0),
  vec2(-1.0, -1.0), vec2(0.0, -1.0), vec2(1.0,-1.0)
);
vec2 offset5[25] = vec2[](
  vec2(-2.0, 2.0), vec2(-1.0, 2.0), vec2(0.0, 2.0), vec2(1.0, 2.0), vec2(2.0, 2.0),
  vec2(2.0, 1.0), vec2(-1.0, 1.0), vec2(0.0, 1.0), vec2(1.0, 1.0), vec2(2.0, 1.0),
  vec2(-2.0, 0.0), vec2(-1.0, 0.0), vec2(0.0, 0.0), vec2(1.0, 0.0), vec2(2.0, 0.0),
  vec2(-2.0, -1.0), vec2(-1.0, -1.0), vec2(0.0, -1.0), vec2(1.0, -1.0), vec2(2.0, -1.0),
  vec2(-2.0, -2.0), vec2(-1.0, -2.0), vec2(0.0, -2.0), vec2(1.0, -2.0), vec2(2.0, -2.0)
);
vec2 offset7[49] = vec2[](
    vec2(-3.0, 3.0),vec2(-2.0, 3.0), vec2(-1.0, 3.0), vec2(0.0, 3.0), vec2(1.0, 3.0), vec2(2.0, 3.0), vec2(3.0, 3.0),
    vec2(-3.0, 2.0), vec2(-2.0, 2.0), vec2(-1.0, 2.0), vec2(0.0, 2.0), vec2(1.0, 2.0), vec2(2.0, 2.0), vec2(3.0, 2.0),
    vec2(-3.0, 1.0), vec2(-2.0, 1.0), vec2(-1.0, 1.0), vec2(0.0, 1.0), vec2(1.0, 1.0), vec2(2.0, 1.0), vec2(3.0, 1.0),
    vec2(-3.0, 0.0), vec2(-2.0, 0.0), vec2(-1.0, 0.0), vec2(0.0, 0.0), vec2(1.0, 0.0), vec2(2.0, 0.0), vec2(2.0, 0.0),
    vec2(-3.0, -1.0), vec2(-2.0, -1.0), vec2(-1.0, -1.0), vec2(0.0, -1.0), vec2(1.0, -1.0), vec2(2.0, -1.0), vec2(3.0, -1.0),
    vec2(-3.0, -2.0), vec2(-2.0, -2.0), vec2(-1.0, -2.0), vec2(0.0, -2.0), vec2(1.0, -2.0), vec2(2.0, -2.0), vec2(3.0, -2.0),
    vec2(-3.0, -3.0), vec2(-2.0, -3.0), vec2(-1.0, -3.0), vec2(0.0, -3.0), vec2(1.0, -3.0), vec2(2.0, -3.0), vec2(3.0, -3.0)
);

void main() {
  int valid_pixels = 0;
  vec4 minDepth = vec4(1.0);
  vec2 offset[50];
  vec4 origSample = texture(tex, v_texcoord);

  if(origSample.g < 0.95){
    outColor = origSample;
  }

  for (int i = 0; i < count; i++) {
    if (count == 9)
      offset[i] = offset3[i];
    else if (count == 49)
      offset[i] = offset7[i];
    else
      offset[i] = offset5[i];
    vec4 depthSample = texture(tex, v_texcoord + vec2(offset[i].x / width, offset[i].y / height));
    if (depthSample.g < 0.95) {
      valid_pixels += 1;
      minDepth = min(depthSample, minDepth);
    }
  }
  if (valid_pixels > int(count * 0.33)) {
    outColor = vec4(minDepth);
  } else {
    outColor = origSample;
  }
  
}