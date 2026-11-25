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
#include "common.h"
#include "ut_depth_process_identity.h"
#include "ut_depth_process_culling.h"
#include "ut_depth_process_erosion.h"
#include "ut_depth_process_dilation_max.h"
#include "ut_depth_process_dilation_min.h"
#include "ut_depth_process_dilation_median.h"
#include "ut_depth_process_temporal.h"
#include "ut_depth_process_hole_filling.h"
#include "ut_depth_process_deflate.h"


int main(int argc, gchar **argv)
{
  gst_init(&argc, &argv);

  printf("|---------------------------------------------| \n");
  printf("|             Unit Tests Results              |\n");
  printf("|---------------------------------------------| \n");

  verify(&test_depth_process_identity);
  verify(&test_depth_process_culling);
  verify(&test_depth_process_erosion);
  verify(&test_depth_process_dilation_max);
  verify(&test_depth_process_dilation_min);
  verify(&test_depth_process_dilation_median);
  verify(&test_depth_process_temporal);
  verify(&test_depth_process_hole_filling);
  verify(&test_depth_process_deflate);


  printf("|---------------------------------------------| \n");
  return 0;
}
