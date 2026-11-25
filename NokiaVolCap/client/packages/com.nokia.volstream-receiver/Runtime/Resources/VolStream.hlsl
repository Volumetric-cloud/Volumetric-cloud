/*
* © 2026 Nokia
*
* Licensed under the BSD 3 Clause Clear License
* 
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

// Global configuration (must be set):
float2  _ValidDepthRange;   // min, max
int     _BitDepth;
int     _EnableLinearDepth;

// Common definitions for VolStream
#include "Gamma.hlsl"

uint PackTexCoord(uint2 coord)
{ 
    return coord.x | (coord.y << 16); // | flags;
}

uint PackUnitVector(float3 unit)
{
    unit = unit * 0.5 + float3(0.5, 0.5, 0.5); // normalize to 0...1
    unit = unit * 1023.0 + float3(0.5, 0.5, 0.5); // quantize to 10 bits
    return uint(unit.x) | (uint(unit.y) << 10) | (uint(unit.z) << 20);
}

float3 UnpackUnitVector(uint packed)
{
    return float3( packed        & 0x3ff, 
                  (packed >> 10) & 0x3ff, 
                  (packed >> 20) & 0x3ff) * (2.0 / 1023.0) - float3(1.0, 1.0, 1.0);
}

float4 ReadColor(Texture2D tex, uint2 coord)
{
    if (_BitDepth == 8)
    {
        return tex[coord];
    }
    else
    {
        // GStreamer-side texture format is ARGB64.
        return tex[coord].yzwx;
    }
}

float4 ReadColorUV(Texture2D tex, SamplerState sam, float2 uv)
{
    if (_BitDepth == 8)
    {
        return tex.Sample(sam, uv);
    }
    else
    {
        // GStreamer-side texture format is ARGB64.
        return tex.Sample(sam, uv).yzwx;
    }
}

float VS_ReadGeometry(Texture2D tex, uint2 coord)
{
    if (_BitDepth == 8)
    {
        return tex[coord].y;
    }
    else
    {
        // GStreamer-side texture format is ARGB64.
        return tex[coord].z;
    }
}

float3 VS_UnprojectPoint(float2 normPatchPos, float depth,
                         float4 clipRect, float4 projection)
{
    float2 orgPos   = normPatchPos * clipRect.zw + clipRect.xy;
    float2 psFocal  = projection.xy;
    float2 psCenter = projection.zw;
    return float3(
        depth,
        -depth / psFocal.x * (orgPos.x + 0.5 - psCenter.x),
        -depth / psFocal.y * (orgPos.y + 0.5 - psCenter.y)
    );
}

float VS_DisparityToDepth(float normDisp, float dispMin, float dispMax)
{
    if (_EnableLinearDepth)
    {
        const float depthMin = 1.0f / dispMax;
        const float depthMax = 1.0f / dispMin;
        return lerp(depthMin, depthMax, normDisp);
    }
    else
    {
        return max(0.0, 1.0 / max(1.0e-3, lerp(dispMin, dispMax, normDisp)));
    }
}

float2 VS_TexelSize(float4 patchRect)
{
    return float2(1, 1) / float2(patchRect.z - patchRect.x, patchRect.w - patchRect.y);
}

uint IsValid(float y)
{
    return uint(step(_ValidDepthRange.x, y)) & uint(step(y, _ValidDepthRange.y));
}

uint PackColorDepth32(float3 rgb, float normDepth)
{
    uint qDepth = 2047.0f * clamp(normDepth, 0, 1) + 0.5f;
    uint3 qRGB = float3(127, 255, 63) * 
                 clamp(rgb, float3(0, 0, 0), float3(1, 1, 1)) + 
                 float3(0.5f, 0.5f, 0.5f);
    return (qDepth << 21) | (qRGB.b << 15) | (qRGB.g << 7) | qRGB.r;
}

void UnpackColorDepth32(uint packed, out float3 rgb, out float normDepth)
{
    uint qDepth = packed >> 21;
    normDepth = float(qDepth) / 2047.0f;

    uint3 qRGB = uint3(packed & 0x7f, (packed >> 7) & 0xff, (packed >> 15) & 0x3f);
    rgb = float3(qRGB) / float3(127, 255, 63);
}

#define COLOR_DIV4  float4(63, 63, 31, 255)
#define COLOR_MAX   uint4(0x7ff, 0x7ff, 0x3ff, 0xffff)

uint2 PackColorDepth64(float4 rgba, float normDepth)
{
    // 16-bit depth; 12 bits per each channel in RGBA
    // 12-bit depth; 13 bits per each channel in RGBA

    uint qDepth = 4095.0f * clamp(normDepth, 0, 1) + 0.5f;
    uint4 qRGBA = COLOR_DIV4 * 
                 max(rgba, float4(0, 0, 0, 0)) + 
                 float4(0.5f, 0.5f, 0.5f, 0.5f);
    
    qRGBA = min(qRGBA, COLOR_MAX);

    return uint2((qDepth << 20) | qRGBA.a, 
                 (qRGBA.b << 22) | (qRGBA.g << 11) | qRGBA.r);
}

void UnpackColorDepth64(uint2 packed, out float4 rgba, out float normDepth)
{
    uint qDepth = packed.x >> 20;
    normDepth = float(qDepth) / 4095.0f;

    uint4 qRGBA = uint4(
         (packed.y      ) & COLOR_MAX.r,
         (packed.y >> 11) & COLOR_MAX.g,
         (packed.y >> 22) & COLOR_MAX.b, 
         (packed.x      ) & COLOR_MAX.a
    );
    rgba = float4(qRGBA) / COLOR_DIV4;
}
