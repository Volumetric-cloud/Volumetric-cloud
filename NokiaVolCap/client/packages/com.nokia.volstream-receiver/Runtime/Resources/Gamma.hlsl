/*
* � 2026 Nokia
*
* Licensed under the BSD 3 Clause Clear License
* 
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

float GammaCorrectedToLinear(float v)
{
    // inverse of function above
    if (v < 0.018 * 4.5)
    {
        return v / 4.5;
    }
    return pow((v + 0.099) / 1.099, 1.0 / 0.45);
}

float3 GammaCorrectedToLinear(float3 v)
{
    return float3(
        GammaCorrectedToLinear(v.x),
        GammaCorrectedToLinear(v.y),
        GammaCorrectedToLinear(v.z)
    );
}

float4 GammaCorrectedToLinear(float4 v)
{
    return float4(
        GammaCorrectedToLinear(v.x),
        GammaCorrectedToLinear(v.y),
        GammaCorrectedToLinear(v.z), 
        v.w
    );
}
