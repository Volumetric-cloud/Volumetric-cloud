#version 330 core
in vec2 v_texcoord;
uniform sampler2D tex;
uniform float width;
uniform float height;
uniform int count;
uniform int dilation_mode;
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

vec4 dilate_max() {
  int valid_pixels = 0;
  vec4 maxDepth = vec4(0.0);
  vec2 offset[50];
  vec4 origSample = texture(tex, v_texcoord);

  if(origSample.g < 0.95){
    return origSample;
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
      maxDepth.g = max(depthSample.g, maxDepth.g);
    }
  }
  if (valid_pixels > int(count * 0.33))
    outColor = vec4(maxDepth.g);
  else
    outColor = origSample; 
  return (outColor);
}

vec4 dilate_min() {
  int valid_pixels = 0;
  vec4 minDepth = vec4(1.0);
  vec2 offset[50];
  vec4 origSample = texture(tex, v_texcoord);

  if(origSample.g < 0.95){
    return origSample;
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
      minDepth.g = min(depthSample.g, minDepth.g);
    }
  }
  if (valid_pixels > int(count * 0.33))
    outColor = vec4(minDepth.g);
  else
    outColor = origSample;
  return (outColor);
}

vec4 dilate_median() {
  int valid_pixels = 0;
  vec4 depthValues[49];
  vec2 offset[50];

  vec4 origSample = texture(tex, v_texcoord);
  
  if(origSample.g < 0.95){
    return origSample;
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
      depthValues[valid_pixels] = depthSample;
      valid_pixels += 1;
    }
  }
  if (valid_pixels > int(count * 0.33)) {
    for (int i = 0; i < valid_pixels - 1; i++) {
      for (int j = i + 1; j < valid_pixels; j++) {
        if (depthValues[j].g < depthValues[i].g) {
          vec4 temp = depthValues[i];
          depthValues[i] = depthValues[j];
          depthValues[j] = temp;
        }
      }
    }
    outColor = depthValues[int(valid_pixels / 2)];
    //outColor = vec4(1.0, 0.5, 0.5, 1.0);
  } else {
    outColor = origSample;
  }
  
  return (outColor);
}

void main() {
  if (dilation_mode == 0) {
    outColor = dilate_min();
  } else if (dilation_mode == 1) {
    outColor = dilate_max();
  } else if (dilation_mode == 2) {
    outColor = dilate_median();
  }
}