/*
* � 2026 Nokia
*
* Licensed under the BSD 3 Clause Clear License
* 
* SPDX-License-Identifier: BSD-3-Clause-Clear
*/

using System.Collections;
using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.UI;

public class CameraBehavior : MonoBehaviour
{
    private FreeCamera m_freeCamera;
    private GameObject m_object;
    public bool m_flyAround;
    private Vector3 m_lastMouse = new(0, 0, 0);
    private float m_viewPitch = 0, m_viewYaw = 0;
    private Vector2 m_viewAngle = new(0, 0);
    private float m_orbitYOffset = 0;
    private float m_orbitRadius = 2.5f;

    // Start is called before the first frame update
    void Start()
    {
        m_object = GameObject.Find("Object");
        m_freeCamera = gameObject.GetComponent<FreeCamera>();

        RenderSettingsCanvas.flyAroundToggled += FlyAroundToggled;
    }

    Vector3 OrbitCenter()
    {
        return m_object.transform.position + new Vector3(0, m_orbitYOffset, 0);
    }

    void UpdateOrbitTransform()
    {
        float radius = m_orbitRadius;

        float y = radius * Mathf.Sin(m_viewPitch);
        radius *= Mathf.Cos(m_viewPitch);

        gameObject.transform.position = OrbitCenter() +
            new Vector3(Mathf.Cos(m_viewYaw) * radius, y, Mathf.Sin(m_viewYaw) * radius);

        gameObject.transform.LookAt(OrbitCenter());
    }

    // Update is called once per frame
    void Update()
    {
        if (AppConfig.orbitCameraMode && Input.GetMouseButtonDown(0)) // LMB
        {
            m_lastMouse = Input.mousePosition;
            m_viewAngle = new(m_viewYaw, m_viewPitch);
        }

        float radius = 2.5f;

        if (AppConfig.orbitCameraMode)
        {
            if (Input.GetMouseButtonDown(1)) // RMB
            {
                m_lastMouse = Input.mousePosition;
            }
            if (Input.GetMouseButton(1)) // RMB
            {
                // Move up and down.
                m_orbitYOffset -= (Input.mousePosition.y - m_lastMouse.y) * 0.0025f;
                m_orbitRadius += (Input.mousePosition.x - m_lastMouse.x) * 0.0025f;
                m_lastMouse = Input.mousePosition;

                m_orbitRadius = Mathf.Clamp(m_orbitRadius, 1.75f, 3.25f);
                
                UpdateOrbitTransform();
            }
        }
        else
        {
            m_freeCamera.enabled = Input.GetMouseButton(1);
        }

        bool isUIVisible = GameObject.Find("RenderUI") || GameObject.Find("ConfigUI");

        if ((!AppConfig.orbitCameraMode && (m_flyAround || Input.GetMouseButton(2))) || // MMB
            (AppConfig.orbitCameraMode && !isUIVisible && Input.GetMouseButton(0))) // LMB
        {
            float yaw = Time.time * 0.5f;
            float y = gameObject.transform.position.y;

            if (AppConfig.orbitCameraMode)
            {                
                Vector3 delta = Input.mousePosition - m_lastMouse;

                m_viewYaw = m_viewAngle.x + delta.x * 0.0025f;
                m_viewPitch = Mathf.Clamp(m_viewAngle.y + delta.y * 0.0025f, 
                    -Mathf.PI * 0.3f, Mathf.PI * 0.3f);

                UpdateOrbitTransform();
            }
            else
            {
                gameObject.transform.position =
                    new Vector3(Mathf.Cos(yaw) * radius, y, Mathf.Sin(yaw) * radius);

                gameObject.transform.LookAt(new Vector3(0, y - 0.5f, 0));
            }
        }
    }

    public void FlyAroundToggled(bool flyAround)
    {
        m_flyAround = flyAround;
    }
}
