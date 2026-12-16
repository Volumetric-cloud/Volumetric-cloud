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
using System.IO;
using System.Linq;
using UnityEditor.Experimental;
using UnityEngine;
using UnityEngine.Networking;
using static RenderSettingsCanvas;

public class StreamControl : MonoBehaviour
{
    private string m_LocalPlaybackFile = "";

    public bool IsUsingFileSource { get { return m_LocalPlaybackFile.Length > 0; } }

    public delegate void OnStreamChanged();
    [System.NonSerialized] static public OnStreamChanged streamChanged;

    private enum StreamState { Stopped, Started, Paused };
    private StreamState m_streamState = StreamState.Stopped;

    public bool IsStreaming()
    {
        return m_streamState != StreamState.Stopped;
    }

    public static string LocalStoragePath
    {
        get
        {
#if UNITY_EDITOR
            return Application.streamingAssetsPath + "/";
#elif UNITY_ANDROID
            return Application.persistentDataPath + "/";
#else
            return Application.streamingAssetsPath + "/";
#endif
        }
    }

    public static List<string> ListLocalVideoFileNames()
    {
        var names = new List<string>();
        foreach (string file in Directory.GetFiles(LocalStoragePath, "*.h265", SearchOption.TopDirectoryOnly))
        {
            var info = new FileInfo(file);
            var name = info.Name[..^info.Extension.Length];
            if (!names.Contains(name))
            {
                names.Add(name);
            }
        }
        foreach (string file in Directory.GetFiles(LocalStoragePath, "*.mp4", SearchOption.TopDirectoryOnly))
        {
            var info = new FileInfo(file);
            var name = info.Name[..^info.Extension.Length];
            if (!names.Contains(name))
            {
                names.Add(name);
            }
        }
        names.Sort();
        return names;
    }

    public string sdpObject;

    private void LoadConfig()
    {
        AppConfig cfg = AppConfig.CreateFromPersistentData();

        m_LocalPlaybackFile = cfg.streamConfigPath;

        if (m_LocalPlaybackFile == null)
        {
            m_LocalPlaybackFile = "";
        }

        Debug.Log(
            "Application streaming assets: " + Application.streamingAssetsPath +
            "\nAppConfig path: " + cfg.streamConfigPath +
            "\nLocalPlaybackFile: " + m_LocalPlaybackFile);

        if (IsUsingFileSource)
        {
            String infoPath = LocalStoragePath + m_LocalPlaybackFile + "_info.json";

            // Prefer the MP4 files, falling back to H.265.
            AppConfig.localSourceFile = LocalStoragePath + m_LocalPlaybackFile + ".mp4";
            if (!File.Exists(AppConfig.localSourceFile))
            {
                AppConfig.localSourceFile = LocalStoragePath + m_LocalPlaybackFile + ".h265";
            }

            Debug.Log("Local stream file: " + AppConfig.localSourceFile);
            Debug.Log("Local rendering info: " + infoPath);

            using (StreamReader reader = File.OpenText(infoPath))
            {
                AppConfig.streamConfig = StreamConfig.CreateFromJSON(reader.ReadToEnd());
            }

            // This will trigger GstVolStreamPipeline to start reading the stream.
            AppConfig.streamConfigChanged?.Invoke();
        }
        else
        {
            AppConfig.localSourceFile = "";
        }
    }

    public void StopStream()
    {
        print("Stopping Stream...");
        if (m_streamState == StreamState.Started)
        {
            m_streamState = StreamState.Stopped;
        }
    }

    public void OnConfigUriChanged()
    {
        Debug.Log("User changed stream configuration");
        StopStream();
        LoadConfig();
    }

    public void StartStream()
    {
        /*
        AppConfig cfg = AppConfig.CreateFromPersistentData();
        if(cfg.useHTTP)
        {
            try
            {
                if (m_streamState != StreamState.Stopped)
                {
                    return;
                }
                Debug.Log("StartStream: " + m_dataUrl);

                m_streamControlUrl = m_dataUrl;

                if (m_streamControlUrl != "")
                {
                    // Send a "start" command to the sender.
                    Uri uri = new Uri(m_dataUrl);

                    m_startPayload = String.Format(
                        "{{ \"port_video\": {0}, \"port_audio\": {1}, \"site\": \"{2}\" }}",
                        cfg.videoPort,
                        cfg.audioPort,
                        uri.AbsolutePath.Substring(1, uri.AbsolutePath.LastIndexOf("/") - 1));

                    SendStreamCommand("start", m_startPayload);
                    m_streamState = StreamState.Started;
                }
            }
            catch (UriFormatException)
            {
                Debug.Log("Couldn't send POST request: " + m_streamControlUrl);
                m_streamState = StreamState.Stopped;
            }
        }
        else
        {
            try
            {
                Debug.Assert(m_streamState == StreamState.Stopped);
                Debug.Log("StartStream: " + m_dataUrl);

                m_streamControlUrl = m_dataUrl;

                Debug.Log(m_streamControlUrl);
                if (m_dataSite != "")
                {
                    // Send a "start" command to the sender.
                    m_dataSite = cfg.streamConfigSite;
                    StreamObject streamObject = new StreamObject
                    {
                        type = "start-stream",

                        payload = new StreamPayload
                        {
                            type = "start-stream",
                            site = string.IsNullOrEmpty(m_dataSite) ? "espoo_mixed" : m_dataSite,
                            client_ip = websocket.client_ip,
                            room_uuid = websocket.room_uuid,
                            port_video = cfg.videoPort.ToString(),
                            port_audio = cfg.audioPort.ToString(),
                        }
                    };

                    websocket.SendMessage(streamObject);
                    m_streamState = StreamState.Started;
                }
            }
            catch (UriFormatException)
            {
                Debug.Log("Couldn't send POST request: " + m_streamControlUrl);
                m_streamState = StreamState.Stopped;
            }
        }       
        */
    }

    public void Start()
    {
        // Initialize application config.
        AppConfig cfg = AppConfig.CreateFromPersistentData();
        
        AppConfig.blendingEnabled = cfg.blendingEnabledByDefault;
        AppConfig.pointRenderZBlend = cfg.zBlendThreshold;
        AppConfig.orbitCameraMode = cfg.orbitCamera;

        AppConfig.StopStream += StopStream;
        AppConfig.configUriChanged += OnConfigUriChanged;

        LoadConfig();
    }

    // Start is called before the first frame update
    public void OnApplicationQuit()
    {
        AppConfig.CreateFromPersistentData().SaveToPersistentData();
        StopStream();
    }

    public void OnApplicationPause(bool pause)
    {
        Debug.Log("OnApplicationPause: " + pause);
        if (pause && m_streamState == StreamState.Started)
        { 
            m_streamState = StreamState.Paused;
            StopStream();
        }
        else if (!pause && m_streamState == StreamState.Paused)
        {
            m_streamState = StreamState.Started;
            StartStream();
        }
    }    
}
