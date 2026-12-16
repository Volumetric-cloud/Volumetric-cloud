  #version 330 core
  in vec2 v_texcoord;
  uniform sampler2D tex;
  uniform float width, height;
  uniform int total_pixel_count;
  uniform int threshold_pixel_count;
  out vec4 outColor;

  void main () {
    int valid_pixel_count = 0;
    float w1 = 1.0 / width;
    float h1 = 1.0 / height;
    float w2 = 2.0 / width;
    float h2 = 2.0 / height;
    vec2 texturecoord[25];
    vec4 output = vec4(1.0);
    texturecoord[0] = v_texcoord.xy;                      /*  0  0 */
    texturecoord[1] = texturecoord[0] + vec2(w1,   0.0);  /*  1  0 */
    texturecoord[2] = texturecoord[1] - vec2(0.0,  h1);   /*  1 -1 */
    texturecoord[3] = texturecoord[2] - vec2(w1,   0.0);  /*  0 -1 */
    texturecoord[4] = texturecoord[3] - vec2(w1,   0.0);  /* -1 -1 */
    texturecoord[5] = texturecoord[4] + vec2(0.0,  h1);   /* -1  0 */
    texturecoord[6] = texturecoord[5] + vec2(0.0,  h1);   /* -1  1 */
    texturecoord[7] = texturecoord[6] + vec2(w1,   0.0);  /*  0  1 */
    texturecoord[8] = texturecoord[7] + vec2(w1,   0.0);  /*  1  1 */
    texturecoord[9] = texturecoord[0] + vec2(w2,   0.0);  /*  2  0 */
    texturecoord[10] = texturecoord[1] - vec2(0.0, h2);   /*  2 -1 */
    texturecoord[11] = texturecoord[2] - vec2(0.0, h2);   /*  2 -2 */
    texturecoord[12] = texturecoord[3] - vec2(w2,  0.0);  /*  1 -2 */
    texturecoord[13] = texturecoord[4] - vec2(w2,  0.0);  /*  0 -2 */
    texturecoord[14] = texturecoord[5] - vec2(w2,  0.0);  /* -1 -2 */
    texturecoord[15] = texturecoord[6] - vec2(w2,  0.0);  /* -2 -2 */
    texturecoord[16] = texturecoord[7] + vec2(0.0, h2);   /* -2 -1 */
    texturecoord[17] = texturecoord[0] + vec2(0.0, h2);   /* -2  0 */
    texturecoord[18] = texturecoord[1] + vec2(0.0, h2);   /* -2  1 */
    texturecoord[19] = texturecoord[2] + vec2(0.0, h2);   /* -2  2 */
    texturecoord[20] = texturecoord[3] + vec2(w2,  0.0);  /* -1  2 */
    texturecoord[21] = texturecoord[4] + vec2(w2,  0.0);  /*  0  2 */
    texturecoord[22] = texturecoord[5] + vec2(w2,  0.0);  /*  1  2 */
    texturecoord[23] = texturecoord[6] + vec2(w2,  0.0);  /*  2  2 */
    texturecoord[24] = texturecoord[7] - vec2(0.0, h2);   /*  2  1 */
    int i;
    vec4 sample = texture2D (tex, texturecoord[0]);
    if (sample.g > 0.95) {       // if it is an empty pixel
      for (i = 1; i < total_pixel_count; i++) {
        vec4 neighbor = texture2D (tex, texturecoord[i]);
        if (neighbor.g < 0.95) { // and it's neighbor is a valid pixel
           if (output.g == 1.0) {
              output = neighbor; // store nearest neighbor's value
             }
           valid_pixel_count++; // keep the number of valid pixel counter running for later use
        }
      }
      if (valid_pixel_count >= threshold_pixel_count) { // if there are enough valid pixels around the empty pixel then only fill it
        outColor = output;
      }
      else {
        outColor = sample;
      }
    }
    else {
      outColor = sample;
    }
  }