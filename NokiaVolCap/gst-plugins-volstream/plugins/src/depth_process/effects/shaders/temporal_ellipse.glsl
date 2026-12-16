#version 330 core
in vec2 v_texcoord;
uniform sampler2D tex;
uniform float min_depth;
uniform float max_depth;
uniform float min_depth_color[1];
uniform float max_depth_color[1];
uniform float fx;
uniform float fy;
uniform float cx;
uniform float cy;
uniform mat4 extrinsics;
uniform int depth_mode;
uniform float capture_width;
uniform float capture_height;
uniform vec3 ellipse_origin;
uniform float ellipse_radius;
uniform float ellipse_aspect_ration;
out vec4 outColor;
float get_depth(vec4 tex) {
  vec4 data = tex;
  vec2 compose_weight = vec2(0.996109, 0.003891);
  float a = dot(data.gr, compose_weight);
  float depth = (a * 65535.0) / 1000.0;
  return (depth);
}
float is_valid_depth(vec4 tex) {
  float tx = v_texcoord.x * capture_width;
  float ty = v_texcoord.y * capture_height;
  vec4 pos_cs = vec4(0.0, 0.0, 0.0, 1.0);
  pos_cs.z = get_depth(tex);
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
vec4 get_depth_linear(vec4 tex) {
  float depth_in = get_depth(tex);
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
      float ivd = is_valid_depth(tex);
      if (ivd == 1.0) {
        out_data = vec4(depth_out, depth_out, depth_out, 1.0);
      }
    }
  } else {
    out_data = vec4(1.0, 1.0, 1.0, 1.0);
  }
  return (out_data);
}
void main() {
  vec4 tex1 = texture(tex, vec2(v_texcoord.x, v_texcoord.y * 0.5));
  vec4 tex2 = texture(tex, vec2(v_texcoord.x, (0.5 + v_texcoord.y * 0.5)));
  vec4 d1 = get_depth_linear(tex1);
  vec4 d2 = get_depth_linear(tex2);
  if (abs(d1.r - d2.r) >= 0.00025 && abs(d1.r - d2.r) <= 0.0050) {
    if (d1.r > d2.r)
      outColor = d1 / 2 + d1 / 2;
    else
      outColor = d1 / 2 + d1 / 2;
  } else
    outColor = d2;
}