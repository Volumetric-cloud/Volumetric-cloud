/*
* � 2026 Nokia
*
* Licensed under the BSD 3 Clause Clear License
* 
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

using System;
using System.Collections.Generic;
using System.Text.RegularExpressions;
using System.Threading;
using UnityEngine;
using UnityEngine.SceneManagement;
using UnityEngine.UI;

public class SettingsCanvas : MonoBehaviour
{
    public delegate void OnDoneButtonPressed();
    [System.NonSerialized] public OnDoneButtonPressed doneButtonPressed;
    private GameObject m_object;
    public GameObject m_configUI;
    private TMPro.TMP_InputField m_urlInputField;
    private Button m_pauseButton;
    [SerializeField] private GameObject m_debugViewPrefab;
    public bool m_keepCanvasVisibleOnDone = false;

    private bool m_wasModified;

    TMPro.TMP_InputField GetInputField(string name)
    {
        return GameObject.Find(name).GetComponent<TMPro.TMP_InputField>();
    }

    GameObject FindObject(string name)
    {
        return GameObject.Find(name);
    }

    private GameObject GetDoneButton()
    {
        return GameObject.Find("SettingsDoneButton");
    }

    private void SetDoneButtonLabel(string label)
    {
        GetDoneButton().GetComponentInChildren<TMPro.TMP_Text>().text = label;
    }
    
    void Start()
    {
        AppConfig cfg = AppConfig.CreateFromPersistentData();

        m_wasModified = false;

        m_object = FindObject("Object");
        m_urlInputField = GetInputField("UrlInput");
        m_urlInputField.keyboardType = TouchScreenKeyboardType.URL;
        m_urlInputField.onEndEdit.AddListener(OnInputFieldEdited);

        GameObject.Find("UrlDropdown")
            .GetComponent<TMPro.TMP_Dropdown>().onValueChanged.AddListener(OnUrlDropdownValueChanged);
        
        GetDoneButton().GetComponent<Button>().onClick.AddListener(OnDoneClicked);

        m_pauseButton = GameObject.Find("PauseButton").GetComponent<Button>();

        m_pauseButton.onClick.AddListener(OnPauseClicked);
        UpdatePauseButton();

        if (m_configUI != null)
        {
            // On desktop, the panel is created at launch and is not destroyed.
            m_configUI.SetActive(false);
        }
        else
        {
            // On mobile, the panel is created when needed.
            Activate();
        }
    }

    private void OnInputFieldEdited(string value)
    {
        m_wasModified = true;
        SetDoneButtonLabel("Reload");
    }

    private void OnUrlDropdownValueChanged(int value)
    {
        m_wasModified = true;
        SetDoneButtonLabel("Reload");

        m_urlInputField.text = GameObject.Find("UrlDropdown")
            .GetComponent<TMPro.TMP_Dropdown>().options[value].text;
    }
   
    private void UpdatePauseButton()
    {
        var buttonText = m_pauseButton.GetComponentInChildren<TMPro.TMP_Text>();
        if (buttonText)
        {
            var pipe = GameObject.Find("Object").GetComponent<GstVolStreamPipeline>();
            if (pipe.IsPaused)
            {
                buttonText.text = "Unfreeze";
            }
            else
            {
                buttonText.text = "Freeze Frame";
            }
        }
    }

    public void TogglePause()
    {
        OnPauseClicked();
    }

    private void OnPauseClicked()
    {
        var pipe = GameObject.Find("Object").GetComponent<GstVolStreamPipeline>();
        if (pipe.IsPaused)
        {
            pipe.Resume();
        }
        else
        {
            pipe.Pause();
        }
        UpdatePauseButton();
    }

    public void Activate()
    {
        if (m_configUI)
        {
            m_configUI.SetActive(true);
        }

        AppConfig cfg = AppConfig.CreateFromPersistentData();
        m_urlInputField.text = cfg.streamConfigPath;
        PopulateConfigUriDropdown(GameObject.Find("UrlDropdown").GetComponent<TMPro.TMP_Dropdown>());

        SetDoneButtonLabel("OK");
        m_wasModified = false;
    }

    static public void PopulateConfigUriDropdown(TMPro.TMP_Dropdown urlDropdown)
    {
        var cfg = AppConfig.CreateFromPersistentData();
        var urlList = urlDropdown.options;
        var listed = new List<string>();

        urlDropdown.ClearOptions();
        int currentOption = -1;
        foreach (var localFile in StreamControl.ListLocalVideoFileNames())
        {
            string uri = localFile;
            if (!listed.Contains(uri))
            {
                listed.Add(uri);
                urlList.Add(new TMPro.TMP_Dropdown.OptionData(uri));
                if (cfg.streamConfigPath == uri)
                {
                    currentOption = urlList.Count - 1;
                }
            }
        }
        foreach (var uri in cfg.configHistory)
        {
            if (!listed.Contains(uri))
            {
                listed.Add(uri);
                urlList.Add(new TMPro.TMP_Dropdown.OptionData(uri));
                if (cfg.streamConfigPath == uri)
                {
                    currentOption = urlList.Count - 1;
                }
            }
        }
        urlDropdown.value = currentOption;
    }

    public void OnDoneClicked()
    {
        AppConfig cfg = AppConfig.CreateFromPersistentData();
        var urlFieldText = m_urlInputField.text.Replace(" ", ""); // remove spurious spaces

        if (m_wasModified || cfg.streamConfigPath != urlFieldText)
        {
            cfg.streamConfigPath = urlFieldText;            
            cfg.AddUriToHistory(cfg.streamConfigPath);
            cfg.SaveToPersistentData();
            m_wasModified = false;

            Debug.Log("OnDoneClicked: streamConfigPath = " + cfg.streamConfigPath);

            AppConfig.configUriChanged.Invoke();
        }

        if (doneButtonPressed != null)
        {
            doneButtonPressed.Invoke();
        }

        if (!m_keepCanvasVisibleOnDone)
        {
            if (m_configUI == null)
            {
                Destroy(this.gameObject);
            }
            else
            {
                m_configUI.SetActive(false);
            }
        }
    }
}
