#version 330 core
in vec2 v_texcoord;
uniform sampler2D tex;
out vec4 outColor;

float get_depth(vec4 data) {
  vec2 compose_weight = vec2(0.996109, 0.003891);
  float a = dot(data.gr, compose_weight);
  float depth = (a * 65535.0) / 1000.0;
  return (depth);
}
void main() {
  vec4 tex1 = texture(tex, vec2(v_texcoord.x, v_texcoord.y * 0.5));
  vec4 tex2 = texture(tex, vec2(v_texcoord.x, (0.5 + v_texcoord.y * 0.5)));
  float d1 = get_depth(tex1);
  float d2 = get_depth(tex2);
  if (tex1.rg == 0 && tex2.rg != 0)
    outColor = tex2;
  else if (tex2.rg == 0 && tex1.rg != 0)
    outColor = tex1;
  else if ((d1 - d2) >= 0.011 && (d1 - d2) <= 0.041)
    outColor = tex1 * 0.30 + tex2 * 0.70;
  else if ((d2 - d1) >= 0.011 && (d2 - d1) <= 0.041)
    outColor = tex1 * 0.70 + tex2 * 0.30;
  else
    outColor = tex2;
}