/*
* � 2026 Nokia
*
* Licensed under the BSD 3 Clause license
* 
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

using System.Collections;
using System.Collections.Generic;
using System.IO;
using System.Text.RegularExpressions;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.UI;
using System;
using System.Threading;

public struct CameraParams
{
    public Vector4 colorRect;
    public Vector4 depthRect;
    public Vector4 clipRect;
    public Matrix4x4 patchMatrix;
    public Vector4 projection;
    public float dispMin;
    public float dispMax;
    public Vector2 validDepthRange;
}

[System.Serializable]
public struct Rects
{
    public int[] ltrb;
};

[System.Serializable]
public struct DepthRanges
{
    public float min;
    public float max;
}

[System.Serializable]
public struct Extrinsics
{
    public float[] val;
}

[System.Serializable]
public struct Intrinsics
{
    public float[] val;
}

[System.Serializable]
public struct StreamConfig
{
    public enum DepthMode { Unspecified = 0, Inverse = 1, Colorized = 2, Linear = 5 };

    public string sdp;
    public string pipeline;
    public int numCameras;
    public int orgFrameWidth;
    public int orgFrameHeight;
    public int encFrameWidth;
    public int encFrameHeight;
    public int depthMode; // 1 = inverse, 5 = linear
    public int bitdepth; // 8, 10
    public float[] validDepthRange;
    public Rects[] colorRects;
    public Rects[] depthRects;
    public Rects[] clipRects;
    public DepthRanges[] depthRanges;
    public Extrinsics[] extrinsics;
    public Intrinsics[] intrinsics;
    public float colorExposure;
    public float depthFixScale;
    public float depthFixOffset;
    public float pointScale;

    [System.NonSerialized] public List<CameraParams> cameraParameters;

    public static StreamConfig CreateFromJSON(string configJson)
    {
        var cfg = JsonUtility.FromJson<StreamConfig>(configJson);

        if (cfg.sdp != null && cfg.sdp.Length > 0)
        {
            cfg.ParseValuesFromSDP(cfg.sdp);
        }
        else
        {
            cfg.ParseValues();
        }

        // XXX: Debug
        for (int i = 0; i < cfg.numCameras; i++)
        {
            var cp = cfg.cameraParameters[i];
            Debug.Log("Camera Parameters " + i + "\n" +
                "Color rect: " + cp.colorRect + "\n" +
                "Depth rect: " + cp.depthRect + "\n" + 
                "Clip rect: " + cp.clipRect + "\n" +
                "Matrix: " + cp.patchMatrix + "\n" + 
                "Projection: " + cp.projection + "\n" +
                "Disp min/max: " + cp.dispMin + " ... " + cp.dispMax + "\n" + 
                "Valid depth range: " + cp.validDepthRange);
        }
        Debug.Log("Encoded frame size: " + cfg.encFrameWidth + " x " + cfg.encFrameHeight);
        
        return cfg;
    }

    public static StreamConfig CreateFromSDP(string sdp)
    {
        var cfg = new StreamConfig();
        cfg.ParseValuesFromSDP(sdp);
 
        // XXX: Debug
        for (int i = 0; i < cfg.cameraParameters.Count; i++)
        {
            var cp = cfg.cameraParameters[i];
            Debug.Log("Camera Parameters " + i + "\n" +
                "Color rect: " + cp.colorRect + "\n" +
                "Depth rect: " + cp.depthRect + "\n" + 
                "Clip rect: " + cp.clipRect + "\n" +
                "Matrix: " + cp.patchMatrix + "\n" + 
                "Projection: " + cp.projection + "\n" +
                "Disp min/max: " + cp.dispMin + " ... " + cp.dispMax + "\n" + 
                "Valid depth range: " + cp.validDepthRange);
        }
        Debug.Log("Encoded frame size: " + cfg.encFrameWidth + " x " + cfg.encFrameHeight);

        return cfg;
    }

    private void UpdateFromDefaults()
    {
        if (depthRanges == null)
        {
            depthRanges = new DepthRanges[numCameras];
        }

        if (colorExposure <= 0.0f)
        {
            colorExposure = 1.0f;
        }
        if (depthFixScale <= 0.0f)
        {
            depthFixScale = 1.0f;
        }
        if (pointScale <= 0.0f)
        {
            pointScale = 1.0f;
        }
        if (bitdepth == 0)
        {
            bitdepth = 8; // default assumption
        }
    }

    private void ParseValuesFromSDP(string sdp)
    {        
        var axisMatrix = new Matrix4x4(
            new Vector4(0, 0, 1, 0),
            new Vector4(-1, 0, 0, 0),
            new Vector4(0, -1, 0, 0),
            new Vector4(0, 0, 0, 1)
        );

        var patches = MivImport.ParseSDP(sdp, out Vector2 encAtlasSize, out int mivDepthMode);
        depthMode = mivDepthMode;
        encFrameWidth = (int) encAtlasSize.x;
        // NOTE: Assuming texture and depth are vertically packed in the frame.
        encFrameHeight = (int) encAtlasSize.y * 2;

        // Parse additional parameters from the SDP.
        foreach (var sourceLine in sdp.Split('\n'))
        {
            var line = sourceLine.Trim();
            if (line.StartsWith("a=volstream-pipeline:"))
            {
                pipeline = line.Substring(line.IndexOf(':') + 1);
            }
            else if (line.StartsWith("a=volstream-parameters:"))
            {
                var parms = line.Substring(line.IndexOf(':') + 1);
                foreach (var parm in parms.Split(' '))
                {
                    int eqPos = parm.IndexOf("=");
                    if (eqPos > 0)
                    {
                        var key = parm.Substring(0, eqPos);
                        int value = int.Parse(parm.Substring(eqPos + 1));
                        switch (key)
                        {
                            case "encFrameWidth":  encFrameWidth  = value; break;
                            case "encFrameHeight": encFrameHeight = value; break;
                            case "bitdepth":       bitdepth       = value; break;

                            default: break;
                        }
                    }
                }
            }
        }

        numCameras = patches.Length;
        cameraParameters = new List<CameraParams>();

        UpdateFromDefaults();

        var validRange = new Vector2(0.025f, 0.975f); // Avoid extremes to prevent noise.
        if (validDepthRange != null && validDepthRange.Length == 2)
        {
            validRange.x = validDepthRange[0];
            validRange.y = validDepthRange[1];
        }

        // NOTE: Assuming texture and depth are vertically packed in the frame.
        var videoSize = new Vector2(encFrameWidth, encFrameHeight / 2);

        for (int i = 0; i < numCameras; i++)
        {
            var patch = patches[i];

            var cameraToWorld = patch.transform;
            var colorRect = patch.TextureRect(videoSize);
            var depthRect = patch.GeometryRect(videoSize);

            Debug.Log("Camera to world:\n" + cameraToWorld);

            var cp = new CameraParams
            {
                colorRect = colorRect,
                depthRect = depthRect,
                clipRect = new Vector4(patch.clipPos.x, patch.clipPos.y, 
                                       patch.textureSize.x, patch.textureSize.y),
                patchMatrix = cameraToWorld * axisMatrix,
                dispMin = patch.disparityMax,
                dispMax = patch.disparityMin,
                projection = new Vector4(patch.perspectiveFocal.x, 
                                         patch.perspectiveFocal.y,
                                         patch.perspectiveCenter.x,
                                         patch.perspectiveCenter.y),
                validDepthRange = validRange
            };

            cameraParameters.Add(cp);
        }
    }

    private Vector2Int MatrixPos(int valueIndex)
    {
        if (valueIndex >= 0 && valueIndex < 16)
        {
            return new Vector2Int(valueIndex / 4, valueIndex % 4);
        }
        return new Vector2Int(-1, -1);
    }

    private void ParseValues()
    {
        var axisMatrix = new Matrix4x4(
            new Vector4(0, 0, 1, 0),
            new Vector4(-1, 0, 0, 0),
            new Vector4(0, -1, 0, 0),
            new Vector4(0, 0, 0, 1)
        );

        UpdateFromDefaults();

        var validRange = new Vector2(0.05f, 0.9f); // Avoid extremes to prevent noise.
        if (validDepthRange != null && validDepthRange.Length == 2)
        {
            validRange.x = validDepthRange[0];
            validRange.y = validDepthRange[1];
        }

        cameraParameters = new List<CameraParams>();

        for (int i = 0; i < numCameras; i++)
        {
            // TODO: Video frame padding?
            encFrameWidth  = Mathf.Max(encFrameWidth,  Mathf.Max(depthRects[i].ltrb[2], colorRects[i].ltrb[2]));
            encFrameHeight = Mathf.Max(encFrameHeight, Mathf.Max(depthRects[i].ltrb[3], colorRects[i].ltrb[3]));

            // Camera extrinsics.
            Vector4[] cameraToWorldCols = new Vector4[4];
            cameraToWorldCols[3].w = 1.0f;

            for (int valueIndex = 0; valueIndex < 16; valueIndex++)
            {
                Vector2Int pos = MatrixPos(valueIndex);
                cameraToWorldCols[pos.y][pos.x] = extrinsics[i].val[valueIndex];
            }
            var cameraToWorld = new Matrix4x4(
                cameraToWorldCols[0],
                cameraToWorldCols[1],
                cameraToWorldCols[2],
                cameraToWorldCols[3]
            );

            Debug.Log("Camera to world:\n" + cameraToWorld);

            // Projection parameters.
            var psFocal = new Vector2();
            var psCenter = new Vector2();

            psFocal.x = intrinsics[i].val[0];
            psFocal.y = intrinsics[i].val[1];
            psCenter.x = intrinsics[i].val[2];
            psCenter.y = intrinsics[i].val[3];

            var cp = new CameraParams
            {
                colorRect = new Vector4(
                        colorRects[i].ltrb[0], colorRects[i].ltrb[1],
                        colorRects[i].ltrb[2], colorRects[i].ltrb[3]),
                depthRect = new Vector4(
                        depthRects[i].ltrb[0], depthRects[i].ltrb[1],
                        depthRects[i].ltrb[2], depthRects[i].ltrb[3]),
                patchMatrix = cameraToWorld * axisMatrix,
                dispMin = 1.0f / depthRanges[i].max,
                dispMax = 1.0f / depthRanges[i].min,
                projection = new Vector4(psFocal.x, psFocal.y, psCenter.x, psCenter.y),
                validDepthRange = validRange
            };

            if (clipRects != null)
            {
                cp.clipRect = new Vector4(
                    clipRects[i].ltrb[0],
                    clipRects[i].ltrb[1],
                    (clipRects[i].ltrb[2] - clipRects[i].ltrb[0] + 1),
                    (clipRects[i].ltrb[3] - clipRects[i].ltrb[1] + 1));
            }
            else
            {
                cp.clipRect = new Vector4(0, 0, orgFrameWidth, orgFrameHeight);
            }

            cameraParameters.Add(cp);
        }
    }
}

[System.Serializable]
public struct AppConfig
{
    public delegate void OnConfigUriChanged();
    public delegate void OnStreamConfigChanged();
    public delegate void OnStopStream();
    public delegate void OnConfigSaved();

    [System.NonSerialized] public static int VERSION = 2;

    [System.NonSerialized] public static StreamConfig streamConfig;
    [System.NonSerialized] public static List<int> activeCameras;
    [System.NonSerialized] public static bool blendingEnabled;
    [System.NonSerialized] public static float pointRenderZBlend;
    [System.NonSerialized] public static string localSourceFile;
    [System.NonSerialized] public static float toolbarDelay;
    [System.NonSerialized] public static bool orbitCameraMode;

    [System.NonSerialized] static public OnConfigUriChanged configUriChanged;
    [System.NonSerialized] static public OnStreamConfigChanged streamConfigChanged;
    [System.NonSerialized] static public OnStopStream StopStream;
    [System.NonSerialized] static public OnConfigSaved onConfigSaved;

    [System.NonSerialized] private static string m_memoryCachedConfigJson = null;

    // Persistent data:
    public int version;
    public string streamConfigPath;
    public List<string> configHistory;
    public int numRenderCameras;
    public bool blendingEnabledByDefault;
    public float yawAngle;
    public float zBlendThreshold;
    public bool orbitCamera;

    public static bool IsUsingLocalSource { get { return localSourceFile != null && localSourceFile.Length > 0; } }
    public static string filepath = "";

    private static string FilePath()
    {
        if (filepath == null || filepath == "")
        {
            filepath = Application.persistentDataPath + "/AppConfig.json";
        }        
        return filepath;
    }

    private static AppConfig CreateDefaultConfig()
    {
        return new AppConfig
        {
            version = VERSION,
            streamConfigPath = "",
            configHistory = new List<string>(),
            numRenderCameras = 3,
            blendingEnabledByDefault = true,
            yawAngle = 0,
            zBlendThreshold = 0.33f,
        };
    }

    public static AppConfig CreateFromPersistentData()
    {
        try
        {
            string json = m_memoryCachedConfigJson
                ?? File.ReadAllText(FilePath());

            if (string.IsNullOrWhiteSpace(json))
            {
                Debug.LogWarning("AppConfig is empty. Using defaults.");
                m_memoryCachedConfigJson = null;
                return CreateDefaultConfig();
            }

            AppConfig cfg = JsonUtility.FromJson<AppConfig>(json);

            if (cfg.configHistory == null)
            {
                cfg.configHistory = new List<string>();
            }

            if (cfg.streamConfigPath == null)
            {
                cfg.streamConfigPath = "";
            }

            if (cfg.zBlendThreshold <= 0)
            {
                cfg.zBlendThreshold = 0.33f;
            }

            if (cfg.version < VERSION)
            {
                cfg.version = VERSION;
                cfg.numRenderCameras = 4;
                cfg.blendingEnabledByDefault = true;
            }

            return cfg;
        }
        catch (FileNotFoundException)
        {
            return CreateDefaultConfig();
        }
        catch (DirectoryNotFoundException)
        {
            return CreateDefaultConfig();
        }
        catch (ArgumentException ex)
        {
            Debug.LogWarning("Invalid AppConfig: " + ex.Message);
            m_memoryCachedConfigJson = null;
            return CreateDefaultConfig();
        }
    }

    public void SaveToPersistentData()
    {
        m_memoryCachedConfigJson = JsonUtility.ToJson(this);

        using (var writer = new StreamWriter(FilePath()))
        {
            writer.Write(m_memoryCachedConfigJson);
        }

        if (onConfigSaved != null)
        {
            onConfigSaved.Invoke();
        }       
    }

    public void AddUriToHistory(string uri)
    {
        if (configHistory.Contains(uri))
        {
            configHistory.Remove(uri);
        }

        configHistory.Insert(0, uri);

        if (configHistory.Count > 10)
        {
            configHistory.RemoveRange(10, configHistory.Count - 10);
        }
    }
}
