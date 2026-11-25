#version 330 core
in vec2 v_texcoord;
uniform sampler2D tex;
uniform float min_depth;
uniform float max_depth;
uniform float min_depth_color;
uniform float max_depth_color;
uniform float fx;
uniform float fy;
uniform float cx;
uniform float cy;
uniform mat4 extrinsics;
uniform int depth_mode;
uniform int format;
uniform float capture_width;
uniform float capture_height;
uniform vec3 ellipse_origin;
uniform float ellipse_radius;
uniform float ellipse_aspect_ration;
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
float is_valid_depth() {
  float tx = v_texcoord.x * capture_width;
  float ty = v_texcoord.y * capture_height;
  vec4 pos_cs = vec4(0.0, 0.0, 0.0, 1.0);
  pos_cs.z = get_depth();
  pos_cs.x = (pos_cs.z / fx) * (tx + 0.5 - cx);
  pos_cs.y = (pos_cs.z / fy) * (ty + 0.5 - cy);
  vec4 pos_ws = extrinsics * pos_cs;
  pos_ws = pos_ws / pos_ws.w;
  pos_ws.xz = pos_ws.xz * ellipse_aspect_ration;
  float dist = distance(ellipse_origin, pos_ws.xyz);
  float is_valid = 0.0;
  if (dist < ellipse_radius) {
    is_valid = 1.0;
  }
  return is_valid;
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
      float ivd = is_valid_depth();
      if (ivd == 1.0) {
        out_data = vec4(depth_out, depth_out, depth_out, 1.0);
      }
    }
  } else {
    out_data = vec4(1.0, 1.0, 1.0, 1.0);
  }
  return (out_data);
}
vec4 get_depth_inverse() {
  float depth_in = get_depth();
  float min_depth_f = min_depth;
  float max_depth_f = max_depth;
  float offset = 1.0 / max_depth_f;
  float scale = (1.0 / min_depth_f - 1.0 / max_depth_f);
  float depth_out = (1.0 / depth_in - offset) / scale;
  vec4 out_data = vec4(1.0, 1.0, 1.0, 1.0);
  if (depth_in >= min_depth_f && depth_in <= max_depth_f) {
    if (depth_out < 0.0) {
      out_data = vec4(1.0, 1.0, 1.0, 1.0);
    } else if (depth_out > 1.0) {
      out_data = vec4(1.0, 1.0, 1.0, 1.0);
    } else {
      float ivd = is_valid_depth();
      if (ivd == 1.0) {
        out_data = vec4(depth_out, depth_out, depth_out, 1.0);
      }
    }
  } else {
    out_data = vec4(1.0, 1.0, 1.0, 1.0);
  }
  return (out_data);
}
vec4 get_depth_colorized() {
  float depth = get_depth();
  float min = min_depth_color;
  float max = max_depth_color;
  float depth_n = ((depth - min) / (max - min)) * 1529.0;
  vec4 color = vec4(0.0, 0.0, 0.0, 1.0);
  if (((depth_n >= 0.0) && (depth_n <= 255.0)) ||
    ((depth_n > 1275.0) && (depth_n <= 1529.0))) {
    color.r = 1.0;
  }
  if ((depth_n > 255.0) && (depth_n <= 510.0)) {
    color.r = (510.0 - depth_n) / 255.0;
  }
  if ((depth_n > 510.0) && (depth_n <= 1020.0)) {
    color.r = 0.0;
  }
  if ((depth_n > 1020.0) && (depth_n <= 1275.0)) {
    color.r = (depth_n - 1020.0) / 255.0;
  }
  if ((depth_n > 0.0) && (depth_n <= 255.0)) {
    color.g = depth_n / 255.0;
  }
  if ((depth_n > 255.0) && (depth_n <= 765.0)) {
    color.g = 1.0;
  }
  if ((depth_n > 765.0) && (depth_n <= 1020.0)) {
    color.g = (1020.0 - depth_n) / 255.0;
  }
  if ((depth_n > 1020.0) && (depth_n <= 1529.0)) {
    color.g = 0.0;
  }
  if ((depth_n > 0.0) && (depth_n <= 510.0)) {
    color.b = 0.0;
  }
  if ((depth_n > 510.0) && (depth_n <= 765.0)) {
    color.b = (depth_n - 510.0) / 255.0;
  }
  if ((depth_n > 765.0) && (depth_n <= 1275.0)) {
    color.b = 1.0;
  }
  if ((depth_n > 1275.0) && (depth_n <= 1529.0)) {
    color.b = (1529.0 - depth_n) / 255.0;
  }
  float ivd = is_valid_depth();
  if (ivd == 1.0) {
    return (vec4(color.b, color.g, color.r, 1.0));
  }
  return (vec4(1.0, 1.0, 1.0, 1.0));

}
void main() {
  if (depth_mode == 1) {
    outColor = get_depth_inverse();
  } else if (depth_mode == 2) {
    outColor = get_depth_colorized();
  } else if (depth_mode == 3) {
    outColor = get_depth_linear();
  }
}