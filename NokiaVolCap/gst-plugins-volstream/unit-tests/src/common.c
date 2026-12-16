/*
 * © 2024-2026 Nokia
 * Licensed under the BSD 3 Clause Clear License
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 * Copyright (c) 2024-2026 Nokia
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted (subject to the limitations in the disclaimer
 * below) provided that the following conditions are met:
 *
 * * Redistributions of source code must retain the above copyright notice, this
 * list of conditions and the following disclaimer.
 * * Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 * * Neither the name of Nokia nor the names of its contributors may be used to
 * endorse or promote products derived from this software without specific prior
 * written permission.
 *
 * NO EXPRESS OR IMPLIED LICENSES TO ANY PARTY'S PATENT RIGHTS ARE GRANTED BY
 * THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
 * CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT
 * NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
 * ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#include <gst/gst.h>
#include <gst/check/gstharness.h>
#include <stdio.h>

void verify(gboolean (*func)())
{
  gboolean ret = func();
  if(TRUE == ret)
  {
    printf("SUCCESS\n");
  }
  else
  {
    printf("FAILURE\n");
  }
}

guint8 *getOutputData(GstHarness *h, GstBuffer *in_buf, guint frame_size)
{
  GstBuffer *out_buf;
  GstMapInfo out_map;
  guint8 *data = NULL;

  GstFlowReturn status = gst_harness_push(h, in_buf);

  if(GST_FLOW_OK == status)
  {
    // send End-Of-Stream event
    if(TRUE == gst_harness_push_event(h, gst_event_new_eos()))
    {
      // check if there is any buffer in the queue
      if(gst_harness_buffers_in_queue(h) > 0)
      {
        // pull the buffer from the element/bin
        out_buf = gst_harness_pull(h);
        if(NULL != out_buf)
        {
          if(TRUE == gst_buffer_map(out_buf, &out_map, GST_MAP_READ))
          {
            data = (guint8 *)malloc(sizeof(guint8) * frame_size);
            if(NULL != data)
            {
              memcpy(data, out_map.data, frame_size);
            }
            gst_buffer_unmap(out_buf, &out_map);
          }

          gst_buffer_unref(out_buf);
        }
      }
    }
  }
  return data;
}

guint8 *getOutputDataAfter2Buffers(GstHarness *h, GstBuffer *in_buf1, GstBuffer *in_buf2, guint frame_size)
{
  GstBuffer *out_buf;
  GstMapInfo out_map;
  guint8 *data = NULL;

  // pushing first buffer
  GstFlowReturn status = gst_harness_push(h, in_buf1);

  if(GST_FLOW_OK == status)
  {
    // pushing second buffer
    GstFlowReturn status = gst_harness_push(h, in_buf2);

    if(GST_FLOW_OK == status)
    {
      // send End-Of-Stream event
      if(TRUE == gst_harness_push_event(h, gst_event_new_eos()))
      {
        // check if there is any buffer in the queue
        if(gst_harness_buffers_in_queue(h) > 0)
        {
          // pull the buffer from the element/bin
          out_buf = gst_harness_pull(h);
          if(NULL != out_buf)
          {
            if(TRUE == gst_buffer_map(out_buf, &out_map, GST_MAP_READ))
            {
              // output data is going to be double in size
              data = (guint8 *)malloc(sizeof(guint8) * frame_size * 2);
              if(NULL != data)
              {
                memcpy(data, out_map.data, frame_size * 2);
              }
              gst_buffer_unmap(out_buf, &out_map);
            }

            gst_buffer_unref(out_buf);
          }
        }
      }
    }
  }
  return data;
}
