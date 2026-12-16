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

public class InitDebugFrameTexture : MonoBehaviour
{
    GstVolStreamPipeline m_gstreamer;
    Material m_debugMat;

    // Start is called before the first frame update
    void Start()
    {
        m_gstreamer = GameObject.Find("Object").GetComponent<GstVolStreamPipeline>();
        m_debugMat = GameObject.Find("VideoFrameDebugQuad")?.GetComponent<MeshRenderer>().material;
    }

    // Update is called once per frame
    void Update()
    {
        if (m_debugMat != null)
        {
            m_debugMat.mainTexture = m_gstreamer.RenderingFrame()?.Texture;
        }        
    }
}
