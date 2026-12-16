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
#include "ut_depth_process_temporal.h"
#include "common.h"

#define FRAME_SIZE 600

// First texture
static const guint8 in_data1[FRAME_SIZE] = {
  0x00, 0x00, 0x7F, 0x0B, 0x64, 0x0B, 0x69, 0x0B, 0x6E, 0x0B, 0x83, 0x0B, 0x84, 0x0B, 0x74, 0x0B, 0x86, 0x0B, 0x87, 0x0B};

// Second texture
static const guint8 in_data2[FRAME_SIZE] = {
  0x7D, 0x0B, 0x00, 0x00, 0x80, 0x0B, 0x81, 0x0B, 0x82, 0x0B, 0x79, 0x0B, 0x80, 0x0B, 0x85, 0x0B, 0x78, 0x0B, 0x75, 0x0B};

static const guint8 expected_out_data[FRAME_SIZE] = {
  0x7D, 0x0B, 0x7F, 0x0B, 0x6C, 0x0B, 0x70, 0x0B, 0x74, 0x0B, 0x79, 0x0B, 0x80, 0x0B, 0x79, 0x0B, 0x7C, 0x0B, 0x7A, 0x0B};

gboolean test_depth_process_temporal()
{
  GstHarness *harness;
  GstBuffer *in_buf;
  GstMapInfo in_map;
  gboolean ret = FALSE;

  harness = gst_harness_new_parse("glupload ! depth-process effect=6 ! video/x-raw(memory:GLMemory), width=20, height=15, format=GRAY16_LE ! gldownload");

  if(NULL != harness)
  {
    printf("    depth-process effect=6    :   ");

    GstCaps *caps = gst_caps_from_string("video/x-raw,format=GRAY16_LE,width=20,height=30");

    if(NULL != caps)
    {
      gst_harness_set_src_caps(harness, caps);

      in_buf = gst_buffer_new_allocate(NULL, 2 * FRAME_SIZE, NULL); // 2 textures are combined

      if(NULL != in_buf)
      {
        if(TRUE == gst_buffer_map(in_buf, &in_map, GST_MAP_WRITE))
        {
          memset(in_map.data, 0,  2 * FRAME_SIZE);

          memcpy(in_map.data, in_data1, FRAME_SIZE);
          memcpy(in_map.data + FRAME_SIZE, in_data2, FRAME_SIZE);

          guint8 *out_data = getOutputData(harness, in_buf, 2 * FRAME_SIZE);

          if(NULL != out_data)
          {
            // temporal effect changes the input data
            if(0 == memcmp(out_data, expected_out_data, 20))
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
