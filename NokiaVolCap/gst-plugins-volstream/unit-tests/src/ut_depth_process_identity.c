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
#include "ut_depth_process_identity.h"
#include "common.h"

#define FRAME_SIZE 600

static const guint8 in_data[FRAME_SIZE] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
                                    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07};

gboolean test_depth_process_identity()
{
  GstHarness *harness;
  GstBuffer *in_buf;
  GstMapInfo in_map;

  gboolean ret               = FALSE;

  harness = gst_harness_new_parse("glupload ! depth-process  effect=0 ! gldownload");

  if(NULL != harness)
  {
    printf("    depth-process effect=0    :   ");

    GstCaps *caps = gst_caps_from_string("video/x-raw,format=GRAY16_LE,width=20,height=15");

    if(NULL != caps)
    {
      gst_harness_set_src_caps(harness, caps);

      in_buf = gst_buffer_new_allocate(NULL, FRAME_SIZE, NULL);

      if(NULL != in_buf)
      {
        if(TRUE == gst_buffer_map(in_buf, &in_map, GST_MAP_WRITE))
        {
          memset(in_map.data, 0, FRAME_SIZE);
          memcpy(in_map.data, in_data, FRAME_SIZE);

          guint8 *out_data = getOutputData(harness, in_buf, FRAME_SIZE);
          if(NULL != out_data)
          {
            // identity effect does not change data
            if(0 == memcmp(out_data, in_data, FRAME_SIZE))
            {
              ret = TRUE;
            }
          }
        }
      }
    }
    gst_harness_teardown(harness);
  }
  return ret;
}
