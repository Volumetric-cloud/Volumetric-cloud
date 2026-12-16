#version 330 core
in vec2 v_texcoord;
uniform sampler2D tex;
uniform float min_depth;
uniform float max_depth;
uniform int format;
uniform float capture_width;
uniform float capture_height;
out vec4 outColor;

vec4 get_data() {
  vec4 d;
  d = texture(tex, v_texcoord);
  return (d);
}

float get_depth() {
  float a = 0.0;
  vec4 data = get_data();
  if (format == 27) { /* GRAY16_LE */
    vec2 compose_weight = vec2(0.996109, 0.003891);
    a = dot(data.gr, compose_weight);
  } else { /* ARGB64 */
    a = data.g;
  }

  float depth = (a * 65535.0) / 1000.0;
  return (depth);
}

vec4 get_depth_linear() {
  float depth_in = get_depth();
  float min_depth_f = min_depth;
  float max_depth_f = max_depth;
  float offset = min_depth_f;
  float range = max_depth_f - min_depth_f;
  float depth_out = (depth_in - offset) / range;
  vec4 out_data = vec4(1.0, 1.0, 1.0, 1.0);
  if (depth_in >= min_depth_f && depth_in <= max_depth_f) {
    if (depth_out < 0.0) {
      out_data = vec4(1.0, 1.0, 1.0, 1.0);
    } else if (depth_out > 1.0) {
      out_data = vec4(1.0, 1.0, 1.0, 1.0);
    } else {
      out_data = vec4(depth_out, depth_out, depth_out, 1.0);
    }
  } else {
    out_data = vec4(1.0, 1.0, 1.0, 1.0);
  }
  return out_data;
}

void main() {
    outColor = get_depth_linear();
}