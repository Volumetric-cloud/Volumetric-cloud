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

public class DebugView : MonoBehaviour
{
    private GstVolStreamPipeline m_gstreamer;
    void Start()
    {
        SetupGStreamer();
    }

    private void SetupGStreamer()
    {
        m_gstreamer = GameObject.Find("Object").GetComponent<GstVolStreamPipeline>();
    }

    // Update is called once per frame
    void Update()
    {
        var frame = m_gstreamer.RenderingFrame();
        if (frame != null)
        {
            this.GetComponent<MeshRenderer>().material.mainTexture = frame.Texture;
        }
    }
}
