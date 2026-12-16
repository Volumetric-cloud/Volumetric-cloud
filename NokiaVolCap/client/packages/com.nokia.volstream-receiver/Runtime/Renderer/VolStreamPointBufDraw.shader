// � 2026 Nokia
// Licensed under the BSD 3 Clause Clear License 
// SPDX-License-Identifier: BSD-3-Clause-Clear

Shader "Unlit/VolStreamPointBufDraw"
{
    Properties
    {
        _SceneOpacity ("Scene Opacity", Float) = 1.0
    }

    SubShader
    {
        Tags { "RenderType"="Transparent" }
        LOD 100

        Pass
        {
            Cull   Off
            Blend  SrcAlpha OneMinusSrcAlpha
            ZWrite Off
            ZTest  Always

            CGPROGRAM
            #pragma vertex   vertMain
            #pragma fragment fragMain
            #pragma target   4.5
            
            #include "UnityCG.cginc"
            #include "../Resources/VolStream.hlsl"

            StructuredBuffer<uint> _PixelBuffer;
            float2 _PixelBufferSize;
            float _SceneOpacity;
            int _EnableMultiview;
            int _ManualEyeIndex;

            struct VertexData
            {
                float4 pos      : POSITION;
                float2 uv       : TEXCOORD0;

                UNITY_VERTEX_INPUT_INSTANCE_ID
            };

            struct FragData
            {
                float4  vertex  : SV_POSITION;
                float2  uv      : TEXCOORD0;

                UNITY_VERTEX_OUTPUT_STEREO
            };

            FragData vertMain(VertexData v)
            {
                UNITY_SETUP_INSTANCE_ID(v);

                FragData o;               
                UNITY_INITIALIZE_VERTEX_OUTPUT_STEREO(o);
                o.vertex = v.pos;
                o.uv = v.uv;
#ifndef SHADER_API_MOBILE
                o.uv.y = 1.0f - o.uv.y; // D3D screen buffer is flipped vs. OpenGL ES
#endif
                return o;
            }

            fixed4 fragMain(FragData i) : SV_Target
            {
                UNITY_SETUP_STEREO_EYE_INDEX_POST_VERTEX(i);

                uint2 coord = i.vertex.xy;
                uint packedColorDepth = _PixelBuffer[                    
                    coord.x + 
                    coord.y * (_EnableMultiview + 1) * uint(_PixelBufferSize.x) +
                    (_ManualEyeIndex + unity_StereoEyeIndex) * uint(_PixelBufferSize.x)
                ];
                
                float3 rgb;
                float depth;

                UnpackColorDepth32(packedColorDepth, rgb, depth);

                if (depth == 1.0f)
                {
                    discard;
                }

                float4 rgba = float4(rgb.r, rgb.g, rgb.b, _SceneOpacity);

                return GammaCorrectedToLinear(rgba);
            }
            ENDCG
        }
    }
}
