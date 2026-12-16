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

public class ObjectUpdater : MonoBehaviour
{
    private VolStreamObjectRenderer m_renderer;

    private void Start()
    {
        m_renderer = GameObject.Find("Object").GetComponent<VolStreamObjectRenderer>();
    }

    private void OnPreRender()
    {
        // Ensure the rendering command buffer is up to date before rendering begins.
        m_renderer.UpdateCommandBuffer();
    }
}
