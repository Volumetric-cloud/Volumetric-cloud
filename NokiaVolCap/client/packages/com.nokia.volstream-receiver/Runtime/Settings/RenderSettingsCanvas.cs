/*
* � 2026 Nokia
*
* Licensed under the BSD 3 Clause Clear License
* 
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

using System.Collections;
using System.Collections.Generic;
using TMPro;
using UnityEngine;
using UnityEngine.UI;

public class RenderSettingsCanvas : MonoBehaviour
{
    public bool m_alwaysShowDebugViewToggle = false;

    public delegate void OnFlyAroundToggled(bool value);
    public delegate void OnRenderSettingsClosed();

    [System.NonSerialized] static public OnFlyAroundToggled flyAroundToggled;
    [System.NonSerialized] static public OnRenderSettingsClosed renderSettingsClosed;

    private GameObject m_object;
    private TMPro.TMP_Dropdown m_numCameras;
    private Toggle m_blend;
    private Slider m_opacity;
    private Slider m_zBlend;
    private TMPro.TMP_Text m_zBlendLabel;
    private Toggle m_orbitCamera;

    static bool IsDesktop()
    {
#if UNITY_ANDROID
        return false;
#else
        return true;
#endif
    }

    Toggle GetDebugToggle()
    {
        return GameObject.Find("DebugToggle").GetComponent<Toggle>();
    }

    MeshRenderer GetDebugQuad()
    {
        var debugQuad = GameObject.Find("VideoFrameDebugQuad");
        Debug.Assert(debugQuad != null);
        return debugQuad.GetComponent<MeshRenderer>();
    }

    void Start()
    {
        m_object = GameObject.Find("Object");
        m_numCameras = GameObject.Find("NumCamerasDropdown").GetComponent<TMPro.TMP_Dropdown>();
        m_blend = GameObject.Find("BlendingToggle").GetComponent<Toggle>();
        m_opacity = GameObject.Find("OpacitySlider").GetComponent<Slider>();
        m_zBlend = GameObject.Find("ZBlendSlider").GetComponent<Slider>();
        m_zBlendLabel = GameObject.Find("ZBlendLabel").GetComponent<TMPro.TMP_Text>();
        m_orbitCamera = GameObject.Find("OrbitToggle").GetComponent<Toggle>();

        UpdateWidgetsFromConfig();
        AppConfig.streamConfigChanged += UpdateWidgetsFromConfig;

        m_numCameras.onValueChanged.AddListener(OnNumCamerasValueChanged);
        m_blend.onValueChanged.AddListener(OnBlendToggled);
        m_opacity.onValueChanged.AddListener(OnOpacityChanged);
        m_zBlend.onValueChanged.AddListener(OnZBlendChanged);
        m_orbitCamera.onValueChanged.AddListener((bool value) => {
            AppConfig cfg = AppConfig.CreateFromPersistentData();
            cfg.orbitCamera = value; // will be saved persistently
            AppConfig.orbitCameraMode = value;
            cfg.SaveToPersistentData();
        });

        if (IsDesktop())
        {
            GetDebugToggle().isOn = false;
            GetDebugToggle().onValueChanged.AddListener(OnDebugToggleValueChanged);

            GameObject.Find("FlyAroundToggle").GetComponent<Toggle>()
                .onValueChanged.AddListener(
                    (bool value) => { flyAroundToggled?.Invoke(value); });
        }
        else
        {
            // Debug view is toggled (by default) in the toolbar, not here.
            GetDebugToggle().gameObject.SetActive(m_alwaysShowDebugViewToggle);
            if (m_alwaysShowDebugViewToggle)
            {
                GetDebugToggle().onValueChanged.AddListener(OnDebugToggleValueChanged);
            }

            GameObject.Find("FlyAroundToggle").SetActive(false); // Not in VR.
        }

        GameObject.Find("RenderSettingsDoneButton")?.GetComponent<Button>()
            .onClick.AddListener(OnDoneClicked);

        if (IsDesktop())
        {
            GetDebugQuad().enabled = false;
            gameObject.SetActive(false);
        }
    }

    void UpdateWidgetsFromConfig()
    {
        AppConfig cfg = AppConfig.CreateFromPersistentData();
                   
        m_zBlend.gameObject.SetActive(true);
        m_zBlendLabel.gameObject.SetActive(true);

        m_orbitCamera.gameObject.SetActive(IsDesktop());

        m_numCameras.GetComponent<TMPro.TMP_Dropdown>()
            .value = cfg.numRenderCameras - 1;

        m_blend.GetComponent<Toggle>()
            .isOn = cfg.blendingEnabledByDefault;

        m_zBlend.GetComponent<Slider>().value = cfg.zBlendThreshold;
        m_zBlendLabel.text = string.Format("Z-Blend ({0:F2}):", cfg.zBlendThreshold);

        m_orbitCamera.isOn = AppConfig.orbitCameraMode;
    }

    public void Activate()
    {
        gameObject.SetActive(true);
    }

    void OnDoneClicked()
    {
        renderSettingsClosed?.Invoke();

        if (IsDesktop())
        {
            gameObject.SetActive(false);
        }
        else
        {
            GameObject.Destroy(GameObject.Find("RenderUI"));
        }
    }

    private void OnNumCamerasValueChanged(int value)
    {
        AppConfig cfg = AppConfig.CreateFromPersistentData();
        cfg.numRenderCameras = value + 1;
        cfg.SaveToPersistentData();

        AppConfig.streamConfigChanged?.Invoke();
    }

    private void OnZBlendChanged(float value)
    {
        AppConfig cfg = AppConfig.CreateFromPersistentData();
        cfg.zBlendThreshold = value;
        AppConfig.pointRenderZBlend = value;
        cfg.SaveToPersistentData();

        m_zBlendLabel.text = string.Format("Z-Blend ({0:F2}):", value);
    }
    
    private void OnBlendToggled(bool value)
    {
        AppConfig cfg = AppConfig.CreateFromPersistentData();
        cfg.blendingEnabledByDefault = value; // will be saved persistently
        AppConfig.blendingEnabled = value;
        cfg.SaveToPersistentData();
    }

    private void OnOpacityChanged(float value)
    {
        m_object.GetComponent<VolStreamObjectRenderer>().m_maxOpacity = value;
    }

    private void OnDebugToggleValueChanged(bool value)
    {
        GetDebugQuad().enabled = value;
    }
}
