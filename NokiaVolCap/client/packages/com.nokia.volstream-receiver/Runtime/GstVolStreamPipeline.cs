/*
*  GStreamer - Unity3D bridge (GUB).
*  Copyright (C) 2016  Fundacio i2CAT, Internet i Innovacio digital a Catalunya
*  Copyright (C) 2026  Nokia
*
*  This program is free software: you can redistribute it and/or modify
*  it under the terms of the GNU Lesser General Public License as published by
*  the Free Software Foundation, either version 3 of the License, or
*  (at your option) any later version.
*
*  This program is distributed in the hope that it will be useful,
*  but WITHOUT ANY WARRANTY; without even the implied warranty of
*  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
*  GNU Lesser General Public License for more details.
*
*  You should have received a copy of the GNU Lesser General Public License
*  along with this program.  If not, see <http://www.gnu.org/licenses/>.
*
*  Authors:  Xavi Artigas <xavi.artigas@i2cat.net>
*/

using AOT;
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using UnityEngine;
using UnityEngine.Rendering;

public class GstVolStreamPipeline : MonoBehaviour
{
    public static double STALL_THRESHOLD_SECONDS = 1.0;

    public delegate void OnFrameReceived();
    [System.NonSerialized] public OnFrameReceived frameReceived;

#if !EXPERIMENTAL
    [HideInInspector]
#endif
    [Tooltip("The output will be written to a texture called '_AlphaTex' instead of the main texture " +
        "(Requires the ExternalAlpha shader)")]
    public bool m_IsAlpha = false;
    [Tooltip("Flip texture horizontally")]
    public bool m_FlipX = false;
    [Tooltip("Flip texture vertically")]
    public bool m_FlipY = false;
    [Tooltip("Play media from the beginning when it reaches the end")]
    public bool m_Loop = false;
    [Tooltip("Zero-based index of the video stream to use (-1 disables video)")]
    public int m_VideoIndex = 0;
    [Tooltip("Zero-based index of the audio stream to use (-1 disables audio)")]
    public int m_AudioIndex = 0;

    [Tooltip("Optional material whose texture will be replaced. If None, the first material in the Renderer of this GameObject will be used.")]
    public Material m_TargetMaterial;

    [Tooltip("From 0 (mute) to 1 (max volume)")]
    [Range(0,1)]
    public double m_AudioVolume = 1.0F;

    [Tooltip("When using Adaptive Streaming (DASH or HLS) this allows setting a limit on the bitrate from 0 (minimum quality) to 1 (maximum quality)")]
    [Range(0, 1)]
    public float m_AdaptiveBitrateLimit = 1.0F;

    [Tooltip("Leave always ON, unless you plan to activate it manually")]
    public bool m_InitializeOnStart = true;
    private bool m_HasBeenInitialized = false;

    public GstUnityBridgeEventParams m_Events = new GstUnityBridgeEventParams();
    public GstUnityBridgeCroppingParams m_VideoCropping = new GstUnityBridgeCroppingParams();
    public GstUnityBridgeSynchronizationParams m_NetworkSynchronization = new GstUnityBridgeSynchronizationParams();
    public GstUnityBridgeDebugParams m_DebugOutput = new GstUnityBridgeDebugParams();

    private GstUnityBridgePipeline m_Pipeline = null;
    
    private int m_Width = 1280;
    private int m_Height = 1440;
    private int m_BitDepth = 0;
    private bool m_LocalSource = false;
    private EventProcessor m_EventProcessor = null;
    private GCHandle m_instanceHandle;
    private bool m_FirstFrame = true;
    private double m_LastPosition = 0.0;
    public bool IsPaused = false;

    private int m_videoFrameIndex = 0;
    public int VideoFrameIndex { get { return m_videoFrameIndex; } }

    public ComputeShader m_PointRenderShader;
    private List<VideoFrame> m_frames;
    private int m_visibleFrame;
    private double m_lastFrameRealTime;
    private double m_startRealTime;

    private enum CheckStatus { Unknown, Valid, Invalid };

    private CheckStatus m_checkStatus = CheckStatus.Unknown;

    [MonoPInvokeCallback(typeof(System.IntPtr))]
    private static void OnFinish(IntPtr p)
    {
        GstVolStreamPipeline self = ((GCHandle)p).Target as GstVolStreamPipeline;

        self.m_EventProcessor.QueueEvent(() =>
        {
            if (self != null)
            {
                if (self.m_Events.m_OnFinish != null)
                {
                    self.m_Events.m_OnFinish.Invoke();
                }
                if (AppConfig.IsUsingLocalSource)
                {
                    self.ForceReinit();
                }
            }
        });
    }

    private bool m_pendingRestartOnError = false;

    private delegate void OnErrorDelegate(IntPtr p, string message);

    public void RestartSoon()
    {
        if (!m_pendingRestartOnError)
        {
            Debug.LogWarning("GUB restart scheduled!");

            m_pendingRestartOnError = true;
            Invoke(nameof(ForceReinit), 0.5f);
        }
    }

    [MonoPInvokeCallback(typeof(OnErrorDelegate))]
    private static void OnError(IntPtr p, string message)
    {
        GstVolStreamPipeline self = ((GCHandle)p).Target as GstVolStreamPipeline;

        self.m_EventProcessor.QueueEvent(() =>
        {
            Debug.LogWarning("GUB OnError: " + message);

            self.RestartSoon();

            /*
            if (self != null)
            {
                if (self.m_Events.m_OnError != null)
                {
                    self.m_EventProcessor.QueueEvent(() =>
                    {
                        self.m_Events.m_OnError.Invoke(message);
                    });
                }
            }*/
        });
    }

    private static void OnQos(IntPtr p,
        long current_jitter, ulong current_running_time, ulong current_stream_time, ulong current_timestamp,
        double proportion, ulong processed, ulong dropped)
    {
        GstVolStreamPipeline self = ((GCHandle)p).Target as GstVolStreamPipeline;

        if (self != null)
        {
            if (self.m_Events.m_OnQOS != null)
            {
                self.m_EventProcessor.QueueEvent(() =>
                {
                    QosData data = new QosData()
                    {
                        current_jitter = current_jitter,
                        current_running_time = current_running_time,
                        current_stream_time = current_stream_time,
                        current_timestamp = current_timestamp,
                        proportion = proportion,
                        processed = processed,
                        dropped = dropped
                    };
                    self.m_Events.m_OnQOS.Invoke(data);
                });
            }
        }
    }

    public void Initialize()
    {
        m_pendingRestartOnError = false;

        if (!m_HasBeenInitialized)
        {
            m_HasBeenInitialized = true;

            m_EventProcessor = GetComponent<EventProcessor>();
            if (m_EventProcessor == null)
            {
                m_EventProcessor = gameObject.AddComponent<EventProcessor>();
            }

            m_instanceHandle = GCHandle.Alloc(this);

            // OnFinish, OnError, OnQos

            m_Pipeline = new GstUnityBridgePipeline(name + GetInstanceID(), OnFinish, OnError, null, (IntPtr)m_instanceHandle);
        }

        Resize(m_Width, m_Height);
    }

    public bool IsRenderingFrameReady
    {
        get { return m_frames != null && RenderingFrame().Texture != null; }
    }

    private void AdvanceFrame()
    {
        m_visibleFrame = (m_visibleFrame + 1) % m_frames.Count;
    }

    public VideoFrame RenderingFrame()
    {
        if (m_frames != null)
        {
            return m_frames[m_visibleFrame];
        }
        return null;
    }

    public VideoFrame UpcomingFrame()
    {
        return m_frames[(m_visibleFrame + 1) % m_frames.Count];
    }    

    private void AllocFrames()
    {
        Debug.Assert(m_PointRenderShader != null);

        Debug.Log("Allocating video frames");

        ComputeShader shader = m_PointRenderShader;

        m_frames = new List<VideoFrame>
        {
            new VideoFrame(shader),
            new VideoFrame(shader)
        };

        m_visibleFrame = 0;

        foreach (var frame in m_frames)
        {
            frame.AllocOrReleaseBuffers();
        }
    }

    private void DestroyFrames()
    {
        if (m_frames != null)
        {
            foreach (var frame in m_frames)
            {
                frame.Destroy();
            }
            m_frames.Clear();
            m_frames = null;
        }
    }

    void Start()
    {        
        AllocFrames();

        AppConfig.streamConfigChanged += OnConfigChanged;

        if (AppConfig.IsUsingLocalSource)
        {
            OnConfigChanged();
        }
        else if (m_InitializeOnStart && !m_HasBeenInitialized)
        {
            InitializeSetupPlay();
        }
    }

    public void ForceReinit()
    {
        if (m_HasBeenInitialized)
        {
            Close();
        }
        InitializeSetupPlay();
    }

    private void OnConfigChanged()
    {
        AppConfig cfg = AppConfig.CreateFromPersistentData();

        if (m_HasBeenInitialized && 
            (AppConfig.streamConfig.encFrameWidth != m_Width ||
             AppConfig.streamConfig.encFrameHeight != m_Height ||
             AppConfig.streamConfig.bitdepth != m_BitDepth ||
             AppConfig.IsUsingLocalSource != m_LocalSource ||
             m_LocalSource))
        {
            Debug.Log("Video codec, frame size, bitdepth, or RTP ports have changed. Recreating the GStreamer pipeline.");
            Stop();
            Close();

            if (AppConfig.streamConfig.encFrameWidth != m_Width ||
                AppConfig.streamConfig.encFrameHeight != m_Height ||
                AppConfig.streamConfig.bitdepth != m_BitDepth)
            {
                // Textures must be recreated.
                DestroyFrames();
                AllocFrames();
            }
        }

        m_Width = AppConfig.streamConfig.encFrameWidth;
        m_Height = AppConfig.streamConfig.encFrameHeight;
        m_BitDepth = AppConfig.streamConfig.bitdepth;
        m_LocalSource = AppConfig.IsUsingLocalSource;

        Debug.Log(String.Format("GStreamer configuration: {0}x{1} bitdepth:{2}", m_Width, m_Height, m_BitDepth));

        InitializeSetupPlay();

        foreach (var frame in m_frames)
        {
            frame.AllocOrReleaseBuffers();
        }
    }
    
    public string PipelineCommand
    { 
        get 
        {
            AppConfig cfg = AppConfig.CreateFromPersistentData();

            if (AppConfig.IsUsingLocalSource)
            {
                return string.Format(
                    "filesrc location=\"{0}\" ! queue ! decodebin3 ! videoconvert ! glupload ! glcolorconvert ! video/x-raw(memory:GLMemory),format=ARGB64,width={1},height={2},texture-target=2D ! fakesink sync=true qos=1 async=false name=sink",
                    AppConfig.localSourceFile, m_Width, m_Height);
            }

            // fallback pipeline for testing
            return string.Format("videotestsrc ! videoconvert ! glupload ! glcolorconvert ! " +
                    "video/x-raw(memory:GLMemory),format=ARGB64,width={0},height={1},texture-target=2D ! " +
                    "fakesink sync=false qos=1 async=false name=sink", m_Width, m_Height);
        }
    }

    public void InitializeSetupPlay()
    {
        Initialize();
        Setup(PipelineCommand, m_VideoIndex, m_AudioIndex);
        Play();
    }
	
	public bool HasBeenInitialized()
    {
        return m_HasBeenInitialized;
    }

    public void Resize(int _Width, int _Height)
    {
        m_Width = _Width;
        m_Height = _Height;

        TextureFormat texFmt = (m_BitDepth == 8 ? TextureFormat.RGB24 
                                                : TextureFormat.RGBA64);

        foreach (var frame in m_frames)
        {
            frame.DestroyBuffers();

            if (frame.Texture == null)
            {
                frame.SetTexture(new Texture2D(m_Width, m_Height, texFmt, false));
            }
            else
            {
#if UNITY_2021_3_OR_NEWER
                frame.Texture.Reinitialize(m_Width, m_Height, texFmt, false);
#else
                frame.Texture.Resize(m_Width, m_Height, texFmt, false);
#endif
                frame.Texture.Apply(false, false);

                frame.SetTexture(frame.Texture); // reallocate
            }

            frame.Texture.filterMode = FilterMode.Bilinear;
        }
    }

    public void Setup(string _pipeline_cmd, int _VideoIndex, int _AudioIndex)
    {
        m_VideoIndex = _VideoIndex;
        m_AudioIndex = _AudioIndex;
        if (m_Pipeline.IsLoaded || m_Pipeline.IsPlaying)
        { 
            m_Pipeline.Close();
        }

        Debug.Log("GUB Setup: " + _pipeline_cmd);
        
        m_Pipeline.SetupDecoding(
            _pipeline_cmd, 
            m_VideoIndex,
            m_AudioIndex,
            m_NetworkSynchronization.m_Enabled ? m_NetworkSynchronization.m_MasterClockAddress : null,
            m_NetworkSynchronization.m_MasterClockPort,
            m_NetworkSynchronization.m_BaseTime,
            m_VideoCropping.m_Left,
            m_VideoCropping.m_Top,
            m_VideoCropping.m_Right,
            m_VideoCropping.m_Bottom,
            m_NetworkSynchronization.m_isDvbWC);
    }

    private void DestroyPipeline()
    {
        if (m_Pipeline != null)
        {
            m_Pipeline.Destroy();
            m_Pipeline = null;
        }
        if (m_instanceHandle.IsAllocated)
        {
            m_instanceHandle.Free();
        }
        m_HasBeenInitialized = false;
        Debug.Log("[GUB] Destroy");
    }

    public void Destroy()
    {
        DestroyPipeline();
        DestroyFrames();
    }

    public void Play()
    {
        if (m_Pipeline != null)
        {
            m_Pipeline.SetVolume(m_AudioVolume);
            m_Pipeline.Play();
            m_FirstFrame = true;
            m_startRealTime = Time.timeAsDouble;
        }
        IsPaused = false;
        
        m_checkStatus = CheckStatus.Unknown;
    }

    public void Pause()
    {
        IsPaused = true;
    }

    public void Resume()
    {
        IsPaused = false;
    }

    public void Stop()
    {
        if(m_Pipeline != null)
        {
            m_Pipeline.Stop();
        }
    }

    public void Close()
    {
        if (m_Pipeline != null)
        {
            m_Pipeline.Close();
        }
    }

    void OnDestroy()
    {
        Destroy();
    }

    void OnApplicationQuit()
    {
        Destroy();
    }

    public double Duration
    {
        get { return m_Pipeline != null ? m_Pipeline.Duration : 0F; }
    }

    public double Position
    {
        get { return m_Pipeline != null ? m_Pipeline.Position : 0F; }
        set { if (m_Pipeline != null) m_Pipeline.Position = value; }
    }

    public ulong Basetime
    {
        get { return m_Pipeline != null ? m_NetworkSynchronization.m_BaseTime : 0; }
        set { if (m_Pipeline != null) m_Pipeline.Basetime = m_NetworkSynchronization.m_BaseTime = value; }
    }

    public bool IsPlaying
    {
        get { return m_Pipeline != null ? m_Pipeline.IsPlaying : false; }
    }

    public void SetVolume(double volume)
    {
        if (m_Pipeline != null)
        {
            m_Pipeline.SetVolume(volume);
        }
        m_AudioVolume = volume;
    }

    public void SetAdaptiveBitrateLimit(float bitrate_limit)
    {
        if (m_Pipeline != null)
        {
            m_Pipeline.SetAdaptiveBitrateLimit(bitrate_limit);
        }
        m_AdaptiveBitrateLimit = bitrate_limit;
    }

    void Update()
    {
        if (m_Pipeline == null)
            return;

        Vector2 sz = Vector2.zero;

        if (m_Pipeline.GrabFrame(ref sz))
        {
            if (m_FirstFrame)
            {
                if (m_AdaptiveBitrateLimit != 1.0F)
                {
                    SetAdaptiveBitrateLimit(m_AdaptiveBitrateLimit);
                }

                if (m_Events.m_OnStart != null)
                {
                    m_Events.m_OnStart.Invoke();
                }

                //Redo: Resize the texture to fit the frame size. Do this only the first time because it's time consuming.
                Resize((int)sz.x, (int)sz.y);

                Debug.Log("First frame! Actual video resolution is " + sz.x + "x" + sz.y);

                m_FirstFrame = false;
            }

            if (m_Pipeline.Position != m_LastPosition)
            {
                VideoFrame frame;

                if (!IsPaused)
                {
                    AdvanceFrame();
                    frame = RenderingFrame();
                    m_LastPosition = m_Pipeline.Position;
                    m_videoFrameIndex++;
                    if (frame != null)
                    {
                        m_Pipeline.BlitTexture(frame.Texture.GetNativeTexturePtr(),
                                               frame.Texture.width,
                                               frame.Texture.height);
                    }
                }
                else
                {
                    frame = RenderingFrame();
                }

                m_lastFrameRealTime = Time.timeAsDouble;

                if (!IsPaused)
                {
                    frameReceived?.Invoke();
                }
            }
        }
    }

    public bool IsReceivingFrames()
    {
        return !m_FirstFrame && Time.timeAsDouble - m_lastFrameRealTime < STALL_THRESHOLD_SECONDS;
    }

    public bool CheckValidity()
    {
        if (AppConfig.IsUsingLocalSource && !IsReceivingFrames() && Time.timeAsDouble - m_startRealTime > 1.5)
        {
            if (!m_pendingRestartOnError)
            {
                Debug.LogWarning("Restarting because nothing is being received");
            }
            RestartSoon();
            return false;
        }
        if (m_pendingRestartOnError || m_FirstFrame)
        {
            return false;
        }

        if (m_checkStatus == CheckStatus.Invalid)
        {
            return false;
        }

        var frame = RenderingFrame();
        if (frame == null)
        {
            return false;
        }

        if (frame.PointBuffer != null)
        {
            int numRenderedPoints = frame.PointBuffer.GetPointCount();

            //Debug.Log(String.Format("Frame {0}: number of points: {1}", m_videoFrameIndex, frame.PointBuffer.GetPointCount()));

            if (numRenderedPoints > 400000) // XXX: actually depends on number of enabled cameras
            {
                // Bad data detected, restart the pipeline.
                m_checkStatus = CheckStatus.Invalid;
                Invoke(nameof(ForceReinit), 0.001f);
                return false;
            }
            else if (numRenderedPoints > 0)
            {
                m_checkStatus = CheckStatus.Valid;
                return true;
            }
        }

        // Don't know yet, keep trying to render as usual.
        return true;
    }
}