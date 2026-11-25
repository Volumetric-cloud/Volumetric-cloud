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
#include "ut_depth_process_culling.h"
#include "common.h"

#define FRAME_SIZE 600

static const guint8 in_data[FRAME_SIZE] = {
  0x56, 0x09, 0x52, 0x09, 0x4D, 0x09, 0x48, 0x09, 0x44, 0x09, 0x3F, 0x09, 0x3B, 0x09, 0x36, 0x09,
  0x32, 0x09, 0x2E, 0x09, 0x2A, 0x09, 0x25, 0x09, 0x22, 0x09, 0x1E, 0x09, 0x1A, 0x09, 0x17, 0x09,
  0x13, 0x09, 0x0F, 0x09, 0x0B, 0x09, 0x07, 0x09, 0x03, 0x09, 0xFF, 0x08, 0xFB, 0x08, 0xF8, 0x08,
  0xF4, 0x08, 0xF0, 0x08, 0xEC, 0x08, 0xE8, 0x08, 0xE4, 0x08, 0xDF, 0x08, 0xDB, 0x08, 0xD6, 0x08,
  0xD3, 0x08, 0xCF, 0x08, 0xCB, 0x08, 0xC7, 0x08, 0xC4, 0x08, 0xC0, 0x08, 0xBC, 0x08, 0xB8, 0x08};

  static const guint8 expected_out_data[FRAME_SIZE] = {
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xA6, 0xA6, 0xA5, 0xA5,
  0xA5, 0xA5, 0xA4, 0xA4, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

gboolean test_depth_process_culling()
{
  GstHarness *harness;
  GstBuffer *in_buf;
  GstMapInfo in_map;
  gboolean ret = FALSE;

  harness = gst_harness_new_parse("glupload ! depth-process effect=1 device-index=0  rendering-info-filepath=../../unit-tests/src/ut_rendering_info.json ! gldownload ");

  if(NULL != harness)
  {
    printf("    depth-process effect=1    :   ");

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
          memcpy(in_map.data, in_data, 80);

          guint8 *out_data = getOutputData(harness, in_buf, FRAME_SIZE);
          if(NULL != out_data)
          {
            // culling effect changes the input data
            if(0 == memcmp(out_data, expected_out_data, 80))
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
