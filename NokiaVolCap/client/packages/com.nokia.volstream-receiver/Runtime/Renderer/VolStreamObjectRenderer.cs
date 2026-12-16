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
using UnityEngine;
using UnityEngine.Rendering;

public class VolStreamObjectRenderer : MonoBehaviour
{
    //public Material m_objectMaterial;
    public Material m_pointDrawMaterial; // for copying off-screen buffer to screen
    public Camera m_camera;
    [Range(0, 4)]
    public int m_maxOpaqueCameras = 4;
    [Range(0, 4)]
    public int m_maxBlendedCameras = 2;
    [Range(0.0f, 1.0f)]
    public float m_maxOpacity = 1.0f;
    
    StreamConfig m_config;
    Mesh m_screenQuad;
    Matrix4x4[] m_patchMatrices = new Matrix4x4[4];
    Matrix4x4[] m_transposedPatchMatrices = new Matrix4x4[4];
    float[] m_dispMin = new float[4];
    float[] m_dispMax = new float[4];
    Vector4[] m_projection = new Vector4[4];
    int m_numRenderCameras;
    float m_opacity = 0.0f;
    float m_baseYaw = 0;
    CommandBuffer m_commandBuffer;

    private GstVolStreamPipeline GetPipeline()
    {
        return gameObject.GetComponent<GstVolStreamPipeline>();
    }

    enum PointRenderingMode
    {
        BasedOnCameraObject,
        RenderBothEyesCopyLeftOnly,
        CopyRightOnly,
    }

    private CommandBuffer CreatePointRenderingCommandBuffer(
        int screenWidth,
        int screenHeight,
        VideoFrame renderFrame,
        Vector3 sceneOrigin,
        float sceneScale,
        float[] cameraDots,
        PointRenderingMode renderingMode = PointRenderingMode.BasedOnCameraObject)
    {
        var pointBuf = renderFrame.PointBuffer;
        Matrix4x4[] viewProjection = new Matrix4x4[2];
        CommandBuffer cmd = new() { name = "VolStreamObjectRenderer_Points" };

        if (renderingMode == PointRenderingMode.BasedOnCameraObject ||
            renderingMode == PointRenderingMode.RenderBothEyesCopyLeftOnly)
        {
            pointBuf.UpdateDisplaySize(screenWidth, screenHeight);

            if (renderingMode == PointRenderingMode.BasedOnCameraObject && !m_camera.stereoEnabled)
            {
                viewProjection[0] = m_camera.projectionMatrix * m_camera.worldToCameraMatrix;
                viewProjection[1] = viewProjection[0];
            }
            else
            {
                viewProjection[0] =
                    m_camera.GetStereoProjectionMatrix(Camera.StereoscopicEye.Left) *
                    m_camera.GetStereoViewMatrix(Camera.StereoscopicEye.Left);

                viewProjection[1] =
                    m_camera.GetStereoProjectionMatrix(Camera.StereoscopicEye.Right) *
                    m_camera.GetStereoViewMatrix(Camera.StereoscopicEye.Right);
            }

            Matrix4x4[] matrices = new Matrix4x4[2];
            matrices[0] = viewProjection[0].transpose;
            matrices[1] = viewProjection[1].transpose;
            cmd.SetComputeMatrixArrayParam(pointBuf.Shader, 
                "_ViewProjectionMatrix", matrices);
            cmd.SetComputeVectorParam(pointBuf.Shader,
                "_SceneOrigin", 
                new Vector4(sceneOrigin.x, sceneOrigin.y, sceneOrigin.z, sceneScale));

            pointBuf.Clear(cmd);

            // Render each active camera patch.
            List<int> activeCameras = AppConfig.activeCameras;
            for (int i = 0; i < activeCameras.Count; i++)
            {
                int cameraIndex = activeCameras[i];
                CameraParams cameraParams = m_config.cameraParameters[cameraIndex];
                pointBuf.UpdateVariables(cmd, ref cameraParams);
                cmd.SetComputeFloatParam(pointBuf.Shader, "_CameraDot", cameraDots[cameraIndex]);
                cmd.SetComputeIntParam(pointBuf.Shader, "_CameraIndex", cameraIndex);
                cmd.SetComputeMatrixParam(pointBuf.Shader, "_PatchMatrix",
                    m_transposedPatchMatrices[cameraIndex]);

                pointBuf.Dispatch(cmd);
            }
        }

        Material drawMat = m_pointDrawMaterial;

        // Schedule the copying to screen for later.
        drawMat.SetBuffer("_PixelBuffer", pointBuf.PixelBuffer);
        drawMat.SetVector("_PixelBufferSize", pointBuf.PixelBufferSize);

        var matProps = new MaterialPropertyBlock();
        matProps.SetFloat("_SceneOpacity", m_opacity);
        cmd.DrawMesh(m_screenQuad, Matrix4x4.identity, drawMat, 0, 0, matProps);

        return cmd;
    }

    public void UpdateCommandBuffer()
    {
        var volStream = GetPipeline();

        var camPos = m_camera.transform.position;
        var sceneScale = gameObject.transform.localScale.x;
        var sceneOrigin = gameObject.transform.localPosition;
        var camDir = (camPos - sceneOrigin).normalized;

        VideoFrame renderFrame = volStream.RenderingFrame();
        if (renderFrame == null || renderFrame.Texture == null)
        {
            Debug.Log("UpdateCommandBuffer: no render frame");
            return; // Not ready to update.
        }

        if (!volStream.CheckValidity())
        {
            Debug.Log("UpdateCommandBuffer: not valid stream frame");
            return; // We have bad data for some reason.
        }

        // Calculate new matrixes needed for rotation.
        Matrix4x4[] rotatedMatrices = new Matrix4x4[4];
        for (int i = 0; i < m_config.numCameras; ++i)
        {
            Quaternion origRotation = m_patchMatrices[i].rotation;
            Quaternion rotation = Quaternion.Euler(0, gameObject.transform.eulerAngles.y + m_baseYaw, 0);
            Vector4 origin = new Vector4(0, m_patchMatrices[i][1, 3], 0);
            Matrix4x4 translationToCenterPoint = Matrix4x4.Translate(origin);
            Matrix4x4 translationBackToOrigin = translationToCenterPoint.inverse;
            Matrix4x4 translationToOriginal = Matrix4x4.Translate(new Vector3(m_patchMatrices[i][0, 3], m_patchMatrices[i][1, 3], m_patchMatrices[i][2, 3]));
            Vector3 scale = m_patchMatrices[i].lossyScale;

            Matrix4x4 m = Matrix4x4.Rotate(origRotation);

            Matrix4x4 rotatedMatrix = Matrix4x4.TRS(new Vector4(translationToCenterPoint[0, 3], translationToCenterPoint[1, 3], translationToCenterPoint[2, 3]), rotation, scale);

            rotatedMatrices[i] = rotatedMatrix * translationToOriginal * translationBackToOrigin * m;
            m_transposedPatchMatrices[i] = rotatedMatrices[i].transpose;
        }

        var dots = new SortedList();
        float[] cameraDots = new float[4];
        int numRenderCameras = m_config.numCameras;

        // Determine which cameras are active.
        for (int i = 0; i < numRenderCameras; ++i)
        {
            var projDir = rotatedMatrices[i].MultiplyPoint(new Vector4(0, 0, 0)).normalized;
            float dot = Vector3.Dot(projDir, camDir);

            cameraDots[i] = dot;

            // Loop until dot product is unique and can be inserted to sorted array
            for (;;)
            {
                try
                {
                    dots.Add(-dot, i);
                    break;
                }
                catch (ArgumentException)
                {
                    // SortedArray requires unique values.
                    dot += 0.00001f;
                }
            }
        }
        var activeCameras = new List<int>();
        for (int i = 0; i < m_numRenderCameras && i < numRenderCameras; i++)
        {
            int cameraIndex = (int)dots.GetByIndex(i);
            activeCameras.Add(cameraIndex);
        }
        AppConfig.activeCameras = activeCameras;

        CommandBuffer cmd = CreatePointRenderingCommandBuffer(
            m_camera.pixelWidth,
            m_camera.pixelHeight,
            renderFrame,
            sceneOrigin,
            sceneScale,
            cameraDots,
            PointRenderingMode.BasedOnCameraObject);

        // Switch the command buffer we are using for rendering.
        var cameraEvent = CameraEvent.AfterForwardOpaque;
        if (m_commandBuffer != null)
        {
            m_camera.RemoveCommandBuffer(cameraEvent, m_commandBuffer);
        }            
        m_commandBuffer = cmd;
        m_camera.AddCommandBuffer(cameraEvent, cmd);
    }

    private void OnStreamConfigChanged()
    {        
        m_config = AppConfig.streamConfig;
        
        // Update material.
        AppConfig appCfg = AppConfig.CreateFromPersistentData();
        m_numRenderCameras = appCfg.numRenderCameras;
        if (m_numRenderCameras < 1)
        {
            m_numRenderCameras = 1;
        }

        m_baseYaw = appCfg.yawAngle;

        // Initialize the data arrays.
        for (int i = 0; i < m_config.numCameras; i++)
        {           
            var cp = m_config.cameraParameters[i];
            m_patchMatrices[i] = cp.patchMatrix;
            m_transposedPatchMatrices[i] = cp.patchMatrix.transpose;
            m_dispMin[i] = cp.dispMin;
            m_dispMax[i] = cp.dispMax;
            m_projection[i] = cp.projection;
            // Debug.Log("Camera " + i + "\n" + m_patchMatrices[i] + "\n" + m_projection[i]);
        }        
    }

    void Start()
    {
        m_screenQuad = new Mesh();
        Vector3[] vertices = new Vector3[4]
        {
            new(-1, -1, 0.5f),
            new( 1, -1, 0.5f),
            new(-1,  1, 0.5f),
            new( 1,  1, 0.5f),
        };
        Vector2[] uv = new Vector2[4]
        {
            new(0, 0),
            new(1, 0),
            new(0, 1),
            new(1, 1),
        };
        int[] indices = new int[6]
        {
            0, 1, 2,
            2, 1, 3
        };
        m_screenQuad.SetVertices(vertices);
        m_screenQuad.SetUVs(0, uv);
        m_screenQuad.SetIndices(indices, MeshTopology.Triangles, 0);

        m_commandBuffer = new CommandBuffer();
     
        AppConfig.streamConfigChanged += OnStreamConfigChanged;

        if (AppConfig.IsUsingLocalSource)
        {
            OnStreamConfigChanged();
        }
    }

    // Update is called once per frame
    void Update()
    {
        var   volStream  = GetPipeline();
        float fadeAmount = Time.deltaTime * 2.0f;

        // Fade the object in and out.
        if (volStream.IsReceivingFrames())
        {
            m_opacity = Math.Min(m_maxOpacity, m_opacity + fadeAmount);
        }
        else
        {
            m_opacity = Math.Max(0.0f, m_opacity - fadeAmount);
        }
    }
}
