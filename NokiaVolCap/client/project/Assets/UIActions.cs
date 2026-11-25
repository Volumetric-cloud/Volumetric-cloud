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
using System.Text.RegularExpressions;
using UnityEngine;
using UnityEngine.UI;

public class UIActions : MonoBehaviour
{
    public GameObject m_streamSettings;
    public GameObject m_rendererSettings;
    private GameObject m_streamInfoLabel;

    Button GetOpenConfigButton()
    {
        return GameObject.Find("OpenConfigButton").GetComponent<Button>();
    }

    Button GetOpenRenderSettingsButton()
    {
        return GameObject.Find("OpenRenderConfigButton").GetComponent<Button>();
    }

    // Start is called before the first frame update
    void Start()
    {
        m_streamInfoLabel = GameObject.Find("ConfigInfoLabel");

        var cfg = AppConfig.CreateFromPersistentData();

        GetOpenConfigButton().onClick.AddListener(OnOpenConfigPressed);
        GetOpenRenderSettingsButton().onClick.AddListener(OnOpenRenderConfigPressed);

        UpdateStreamInfoLabel();
        AppConfig.streamConfigChanged += UpdateStreamInfoLabel;

        m_rendererSettings.SetActive(false);
    }

    void OnOpenConfigPressed()
    {
        var settingsCanvas = m_streamSettings.GetComponent<SettingsCanvas>();

        if (m_streamSettings.activeSelf)
        {
            settingsCanvas.OnDoneClicked();
        }
        else
        {
            settingsCanvas.Activate();
        }

        GameObject.Find("RenderUI")?.SetActive(false);
    }

    void OnOpenRenderConfigPressed()
    {
        var renderUI = GameObject.Find("RenderUI");
        if (!renderUI)
        {
            renderUI = m_rendererSettings;
        }

        if (renderUI && renderUI.activeSelf)
        {
            renderUI.SetActive(false);
        }
        else if (renderUI)
        {
            renderUI.GetComponent<RenderSettingsCanvas>().Activate();
        }

        var configUI = GameObject.Find("ConfigUI");
        if (configUI != null)
        {
            configUI.GetComponent<SettingsCanvas>().OnDoneClicked();
        }
        else if (m_streamSettings && m_streamSettings.activeSelf)
        {
            m_streamSettings.GetComponent<SettingsCanvas>().OnDoneClicked();
        }
    }

    private void UpdateStreamInfoLabel()
    {
        if (m_streamInfoLabel != null)
        {
            StreamConfig cfg = AppConfig.streamConfig;
            String texFmt = "";
            if (cfg.pipeline != null)
            {
                Regex r = new Regex(@",format=([^,]+),", RegexOptions.None);
                Match m = r.Match(cfg.pipeline);
                if (m.Success)
                {
                    texFmt = " | Texture: " + m.Groups[1].Value;
                }
            }
            String msg = String.Format("Depth: {0}-bit {1}",
                cfg.bitdepth,
                cfg.depthMode == (int)StreamConfig.DepthMode.Linear ? "Linear"
                : cfg.depthMode == (int)StreamConfig.DepthMode.Inverse ? "Inverse"
                : "Unknown") + texFmt;
            m_streamInfoLabel.GetComponent<Text>().text = msg;
        }
    }

    public void Update()
    {
        if (Input.GetKeyDown(KeyCode.R))
        {
            AppConfig.configUriChanged.Invoke();
        }

        if (Input.GetKeyDown(KeyCode.F))
        {
            m_streamSettings.GetComponent<SettingsCanvas>().TogglePause();
        }

        if (Input.GetKeyDown(KeyCode.Alpha1) ||
            Input.GetKeyDown(KeyCode.Alpha2) ||
            Input.GetKeyDown(KeyCode.Alpha3) ||
            Input.GetKeyDown(KeyCode.Alpha4))
        {
            AppConfig cfg = AppConfig.CreateFromPersistentData();
            cfg.numRenderCameras = 
                Input.GetKeyDown(KeyCode.Alpha1) ? 1 :
                Input.GetKeyDown(KeyCode.Alpha2) ? 2 :
                Input.GetKeyDown(KeyCode.Alpha3) ? 3 : 4;
            cfg.SaveToPersistentData();
            AppConfig.streamConfigChanged.Invoke();
        }

        if (Input.GetKeyDown(KeyCode.F11))
        {
            Screen.fullScreen = !Screen.fullScreen;
        }
    }
}
