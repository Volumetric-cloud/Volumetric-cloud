/*
* � 2026 Nokia
*
* Licensed under the BSD 3 Clause Clear License
* 
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

using System;
using System.Collections;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using UnityEngine;

public class MivImport
{
    [StructLayout(LayoutKind.Sequential)]
    private struct MivPatchData
    {
        public int gx, gy, gw, gh;
        public int tx, ty, tw, th;
        public int cx, cy;
        public float dr0, dr1;
        public int ppw, pph;
        public float pfx, pfy;
        public float pcx, pcy;
        public float m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11, m12, m13, m14, m15;
    };

    [StructLayout(LayoutKind.Sequential)]
    private struct MivAtlasData
    {
        public int width;
        public int height;
        public int depthMode;
    };

    private static MivAtlasData m_atlasData;

    private static Vector2 VideoScaling(Vector2 videoSize)
    {
        return videoSize / new Vector2(m_atlasData.width, m_atlasData.height);
    }

    public struct PatchData
    {
        public Vector2 geometryPos, geometrySize;
        public Vector2 texturePos, textureSize;
        public Vector2 clipPos;
        public Vector2 projPlaneSize;
        public float disparityMin, disparityMax;
        public Vector2 perspectiveFocal, perspectiveCenter;
        public Matrix4x4 transform;

        public Vector4 GeometryRect(Vector2 videoSize)
        {
            var rect = new Vector4(
                geometryPos.x,
                geometryPos.y,
                geometryPos.x + geometrySize.x,
                geometryPos.y + geometrySize.y);

            Vector2 scale = VideoScaling(videoSize);
            rect.Scale(new Vector4(scale.x, scale.y, scale.x, scale.y));

            return rect;
        }

        public Vector4 TextureRect(Vector2 videoSize)
        {
            var rect = new Vector4(
                texturePos.x,
                texturePos.y,
                texturePos.x + textureSize.x,
                texturePos.y + textureSize.y);

            Vector2 scale = VideoScaling(videoSize);
            rect.Scale(new Vector4(scale.x, scale.y, scale.x, scale.y));

            return rect;
        }

        public Vector4 ClipRect()
        {
            return new Vector4(clipPos.x, clipPos.y, textureSize.x, textureSize.y);
        }
    };

    [DllImport("miv-import", CallingConvention=CallingConvention.Cdecl)]
    static extern int MivImportBitstream(
        [MarshalAs(UnmanagedType.LPArray, SizeParamIndex = 1)] byte[] bitstream,
        int bitstreamSize,
        ref MivAtlasData atlasData,
        [MarshalAs(UnmanagedType.LPArray, SizeParamIndex = 3)] MivPatchData[] patches,
        int maxNumPatches
    );

    [DllImport("miv-import", CallingConvention=CallingConvention.Cdecl)]
    static extern int MivImportSDPAttributeStringWithBase64EncodedData(
        [MarshalAs(UnmanagedType.LPUTF8Str)] string sdpAttributeString,
        int sdpAddtributeStringSize,
        ref MivAtlasData atlasData,
        [MarshalAs(UnmanagedType.LPArray, SizeParamIndex = 3)]MivPatchData[] patches,
        int maxNumPatches
    );

    private static PatchData[] ConvertToPatchData(MivPatchData[] patches, int count)
    {
        PatchData[] data = new PatchData[count];
        for (int i = 0; i < count; i++)
        {
            var p = patches[i];

            data[i] = new PatchData
            {
                geometryPos = new Vector2(p.gx, p.gy),
                geometrySize = new Vector2(p.gw, p.gh),
                texturePos = new Vector2(p.tx, p.ty),
                textureSize = new Vector2(p.tw, p.th),
                clipPos = new Vector2(p.cx, p.cy),
                projPlaneSize = new Vector2(p.ppw, p.pph),
                disparityMin = p.dr0,
                disparityMax = p.dr1,
                perspectiveFocal = new Vector2(p.pfx, p.pfy),
                perspectiveCenter = new Vector2(p.pcx, p.pcy),
                transform = new Matrix4x4(
                    new Vector4(p.m0, p.m1, p.m2, p.m3),
                    new Vector4(p.m4, p.m5, p.m6, p.m7),
                    new Vector4(p.m8, p.m9, p.m10, p.m11),
                    new Vector4(p.m12, p.m13, p.m14, p.m15)
                )
            };
        }
        return data;
    }

    public static PatchData[] ParseBitstream(byte[] bitstream)
    {
        MivPatchData[] patches = new MivPatchData[4]; // FIXME: Make this dynamic

        int count = MivImportBitstream(bitstream, bitstream.Length, ref m_atlasData,
                                       patches, patches.Length);

        Debug.Assert(count == patches.Length);
        Debug.Log(String.Format("[Bitstream] Atlas size: {0}x{1}", m_atlasData.width, m_atlasData.height));

        return ConvertToPatchData(patches, count);
    }

    public static PatchData[] ParseSDP(string sdp, out Vector2 encAtlasSize, out int depthMode)
    {
        // TODO: Parse encVideoSize from SDP attributes, in case of downscaled encoded video size.

        MivPatchData[] patches = new MivPatchData[4]; // FIXME: Make this dynamic
        foreach (string sdpLine in sdp.Split("\n"))
        {
            string line = sdpLine.Trim();
            Debug.Log("[SDP] " + line);
            int count = MivImportSDPAttributeStringWithBase64EncodedData(
                line,
                System.Text.Encoding.UTF8.GetByteCount(line) + 1,
                ref m_atlasData,
                patches,
                patches.Length
            );
            if (count > 0)
            {
                encAtlasSize = new Vector2(m_atlasData.width, m_atlasData.height);
                depthMode = m_atlasData.depthMode;

                Debug.Assert(count <= patches.Length);
                Debug.Log(String.Format("[SDP] Atlas size: {0}x{1}, depth mode: {2}",
                    m_atlasData.width, m_atlasData.height, m_atlasData.depthMode));

                return ConvertToPatchData(patches, count);
            }
        }
        encAtlasSize = new Vector2(0, 0);
        depthMode = 0;
        return new PatchData[0];
    }
}
