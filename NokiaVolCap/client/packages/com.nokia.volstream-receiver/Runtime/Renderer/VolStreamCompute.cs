/*
* � 2026 Nokia
*
* Licensed under the BSD 3 Clause Clear License
* 
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

using UnityEngine;
using UnityEngine.Rendering;
using System.Collections.Generic;
using System;

public class VolStreamComputeShader
{
    public int VideoFrameIndex;

    protected readonly ComputeShader m_shader;
    protected readonly int m_kernel;
    protected int m_width;
    protected int m_height;
    protected int m_patchWidth;
    protected int m_patchHeight;
    protected int m_dispatchX;
    protected int m_dispatchY;

    public VolStreamComputeShader(ComputeShader shader, string kernelName)
    {
        m_shader = ComputeShader.Instantiate(shader);
        m_kernel = m_shader.FindKernel(kernelName);
        m_width = 0;
        m_height = 0;
        m_patchWidth = 0;
        m_patchHeight = 0;
        m_dispatchX = 0;
        m_dispatchY = 0;

        VideoFrameIndex = -1;
    }

    public ComputeShader Shader { get { return m_shader; } }

    public void SetTexture(Texture2D texture)
    {
        m_shader.SetTexture(m_kernel, "_FrameTexture", texture);

        m_width = texture.width;
        m_height = texture.height;
    }

    virtual public void UpdateVariables(CommandBuffer cmd, ref CameraParams camParams)
    {
        m_patchWidth = (int)(camParams.colorRect.z - camParams.colorRect.x + 0.5f);
        m_patchHeight = (int)(camParams.colorRect.w - camParams.colorRect.y + 0.5f);

        // Common variables.
        cmd.SetComputeMatrixParam(m_shader, "_PatchMatrix", camParams.patchMatrix.transpose);
        cmd.SetComputeVectorParam(m_shader, "_PatchRect", camParams.depthRect);
        cmd.SetComputeVectorParam(m_shader, "_ClipRect", camParams.clipRect);
        cmd.SetComputeVectorParam(m_shader, "_ColorRect", camParams.colorRect);
        cmd.SetComputeVectorParam(m_shader, "_Projection", camParams.projection);
        cmd.SetComputeFloatParam(m_shader, "_DispMin", camParams.dispMin);
        cmd.SetComputeFloatParam(m_shader, "_DispMax", camParams.dispMax);

        // VolStream.hlsl
        cmd.SetComputeVectorParam(m_shader, "_ValidDepthRange", camParams.validDepthRange);
        cmd.SetComputeIntParam(m_shader, "_BitDepth", AppConfig.streamConfig.bitdepth);
        cmd.SetComputeIntParam(m_shader, "_EnableLinearDepth",
            AppConfig.streamConfig.depthMode == (int)StreamConfig.DepthMode.Linear ? 1 : 0);
    }

    virtual public void Dispatch(CommandBuffer cmd)
    {
        const int WG_SIZE_X = 8;
        const int WG_SIZE_Y = 8;
        const int WG_SIZE_Z = 1;

        cmd.DispatchCompute(
            m_shader,
            m_kernel,
            m_dispatchX / WG_SIZE_X,
            m_dispatchY / WG_SIZE_Y,
            WG_SIZE_Z
        );
    }
}

public class PointRenderBuffer : VolStreamComputeShader, IDisposable
{
    private ComputeBuffer m_pixelBuffer;
    private ComputeBuffer m_pointCountBuffer;
    private Vector2 m_pixelBufferSize;
    private int m_clearKernel;
    private int m_pixelDepthBytes;

    static public bool AlwaysEnableStereo = false;

    public PointRenderBuffer(ComputeShader pointShader, int pixelDepthBytes)
        : base(pointShader, "PointRender")
    {
        m_clearKernel = m_shader.FindKernel("PointClear");

        m_pointCountBuffer = new ComputeBuffer(1, 4, ComputeBufferType.Counter);
        m_pixelDepthBytes = pixelDepthBytes;
        
        UpdateDisplaySize(1024, 1024);
    }

    public void Dispose()
    {
        m_pixelBuffer?.Dispose();
        m_pixelBuffer = null;
        m_pointCountBuffer?.Dispose();
        m_pointCountBuffer = null;
    }

    static bool IsStereoEnabled()
    {
        if (AlwaysEnableStereo) return true;
        if (Camera.main) return Camera.main.stereoEnabled;
        return false;
    }

    public void UpdateDisplaySize(int width, int height)
    {
        if (m_pixelBuffer == null ||
            m_pixelBufferSize.x != width ||
            m_pixelBufferSize.y != height)
        {
            m_pixelBuffer?.Dispose();
            m_pixelBuffer = null;

            Debug.Log("Buffer display size resizing to " + width + " x " + height);

            m_pixelBufferSize = new Vector2(width, height);

            bool isStereo = IsStereoEnabled();

            // Note: Stereo multiview mode, side by side.
            m_pixelBuffer = new ComputeBuffer((isStereo ? 2 : 1) * width * height, m_pixelDepthBytes);

            Debug.Log(string.Format("Pixel buffer size: {0} MB",
                m_pixelBufferSize.x * m_pixelBufferSize.y * m_pixelBuffer.stride / 1024.0f / 1024.0f));

            m_shader.SetBuffer(m_kernel, "_PixelBuffer", m_pixelBuffer);
            m_shader.SetBuffer(m_clearKernel, "_PixelBuffer", m_pixelBuffer);
            m_shader.SetVector("_PixelBufferSize", m_pixelBufferSize);
            m_shader.SetInt("_EnableMultiview", isStereo ? 1 : 0);
            m_shader.SetFloat("_BlendThreshold", 0.2f);
            m_shader.SetBuffer(m_kernel, "_CountBuffer", m_pointCountBuffer);
        }
    }

    public ComputeBuffer PixelBuffer { get { return m_pixelBuffer; } }
    public Vector2 PixelBufferSize { get { return m_pixelBufferSize; } }

    public void Clear(CommandBuffer cmd)
    {
        int w = (IsStereoEnabled() ? 2 : 1) * (int)m_pixelBufferSize.x;
        int h = (int)m_pixelBufferSize.y;
        cmd.DispatchCompute(m_shader, m_clearKernel, (w + 7) / 8, (h + 7) / 8, 1);

        m_pointCountBuffer.SetCounterValue(0);
    }

    override public void UpdateVariables(CommandBuffer cmd, ref CameraParams camParams)
    {
        base.UpdateVariables(cmd, ref camParams);

        m_shader.SetFloat("_BlendThreshold", 
            AppConfig.blendingEnabled 
                ? (float) Math.Pow(AppConfig.pointRenderZBlend, 4.0f) 
                : 0.0f);

        m_dispatchX = m_patchWidth;
        m_dispatchY = m_patchHeight;
    }

    public int GetPointCount()
    {
        int[] counts = new int[1];

        var readBuf = new ComputeBuffer(1, 4, ComputeBufferType.Raw);
        ComputeBuffer.CopyCount(m_pointCountBuffer, readBuf, 0);
        readBuf.GetData(counts);
        readBuf.Dispose();

        return counts[0];
    }
}

public class VideoFrame
{
    public Texture2D Texture;
    public PointRenderBuffer PointBuffer;

    readonly private ComputeShader m_shader;
    private int m_pixelDepthBytes;

    public VideoFrame(ComputeShader shader)
    {
        m_shader = shader;
        m_pixelDepthBytes = 4;
        PointBuffer = new PointRenderBuffer(shader, m_pixelDepthBytes);
    }

    public VolStreamComputeShader Buffer(int index)
    {
        Debug.Assert(index == 0);
        return PointBuffer;
    }

    public int BufferCount
    {
        get
        {
            return 1;
        }
    }

    public void Destroy()
    {
        Texture = null;
        DestroyBuffers();
    }

    public void DestroyBuffers()
    {
        PointBuffer?.Dispose();
        PointBuffer = null;
    }

    public Vector2 VideoSize
    {
        get { return new Vector2(Texture.width, Texture.height); }
    }

    public void UpdateTextureSize()
    {
        for (int i = 0; i < BufferCount; i++)
        {
            Buffer(i).SetTexture(Texture);
        }
    }

    public void AllocOrReleaseBuffers()
    {
        DestroyBuffers();

        Debug.Log("Reallocating the point buffer");
        PointBuffer = new PointRenderBuffer(m_shader, m_pixelDepthBytes);
    }

    public void SetTexture(Texture2D texture)
    {
        Texture = texture;

        AllocOrReleaseBuffers();
        UpdateTextureSize();
    }
}
