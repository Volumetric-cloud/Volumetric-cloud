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

public class MouseWheelFOV : MonoBehaviour
{
    public float m_wheelScale = 2;

    // Update is called once per frame
    void Update()
    {
        Camera camera = gameObject.GetComponent<Camera>();

        camera.fieldOfView += Input.mouseScrollDelta.y * m_wheelScale;
    }
}
