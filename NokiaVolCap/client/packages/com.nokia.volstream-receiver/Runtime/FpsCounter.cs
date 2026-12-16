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
using UnityEngine.UI;

public class FpsCounter : MonoBehaviour
{
    private double m_updateTime;
    private int m_frameCount;

    // Start is called before the first frame update
    void Start()
    {
        m_updateTime = Time.realtimeSinceStartupAsDouble;
        m_frameCount = 0;
    }

    // Update is called once per frame
    void Update()
    {
        double now = Time.realtimeSinceStartupAsDouble;

        if (now - m_updateTime > 1.0)
        {
            double elapsedTime = now - m_updateTime;
            int elapsedFrames = Time.frameCount - m_frameCount;

            m_updateTime = now;
            m_frameCount = Time.frameCount;

            gameObject.GetComponent<Text>().text = 
                ((int) (elapsedFrames / elapsedTime + 0.5)).ToString();
        }
    }
}
