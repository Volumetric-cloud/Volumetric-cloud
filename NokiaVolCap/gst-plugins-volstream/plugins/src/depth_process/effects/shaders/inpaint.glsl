#version 330 core
in vec2 v_texcoord;
uniform sampler2D tex;
uniform float width;
uniform float height;
out vec4 outColor;

vec4 inpaintNavierStokes(vec2 texCoord, sampler2D tex, float width, float height, float dt, float viscosity, int numIterations) {
    //vec2 uv = texCoord / vec2(width, height);

  vec4 currentDepth = texture(tex, v_texcoord);
  
  if(currentDepth.g < 0.95){
    return currentDepth;
  }

    float inpaintedDepth = 0.0;

    // For certain number of iterations, we can perform Navier-Stokes inpainting
    for (int iter = 0; iter < numIterations; ++iter) {
        // Sample neighboring depth values
        vec2 texelSize = 1.0 / vec2(width, height);
        float leftDepth = texture(tex, v_texcoord - texelSize * vec2(1.0, 0.0)).g;
        float rightDepth = texture(tex, v_texcoord + texelSize * vec2(1.0, 0.0)).g;
        float topDepth = texture(tex, v_texcoord + texelSize * vec2(0.0, 1.0)).g;
        float bottomDepth = texture(tex, v_texcoord - texelSize * vec2(0.0, 1.0)).g;

        // Sample also diagonal depth values
        float topLeftDepth = texture(tex, v_texcoord + texelSize * vec2(-1.0, 1.0)).g;
        float topRightDepth = texture(tex, v_texcoord + texelSize * vec2(1.0, 1.0)).g;
        float bottomLeftDepth = texture(tex, v_texcoord + texelSize * vec2(-1.0, -1.0)).g;
        float bottomRightDepth = texture(tex, v_texcoord + texelSize * vec2(1.0, -1.0)).g;

        // Calculate Laplacian
        float laplacian = (leftDepth + rightDepth + topDepth + bottomDepth + topLeftDepth + topRightDepth + bottomLeftDepth + bottomRightDepth - 8.0 * currentDepth.g) / 8.0;

        // Update inpainted depth using Navier-Stokes formula
        inpaintedDepth = currentDepth.g + dt * (viscosity * laplacian);

        // Keep the inpainted depth in this certain range
        inpaintedDepth = clamp(inpaintedDepth, 0.0, 1.0);

        // Update current depth for next iteration
        currentDepth.g = inpaintedDepth;    
    }

    if (inpaintedDepth < 0.95) {
      outColor = vec4(inpaintedDepth, inpaintedDepth, inpaintedDepth, inpaintedDepth);
    } else {
      outColor = currentDepth;
    }
    return (outColor);
}

void main() {
    float dt = 0.9;
    float viscosity = 40.0;
    int numIterations = 100;
    outColor = inpaintNavierStokes(v_texcoord, tex, width, height, dt, viscosity, numIterations);
}

