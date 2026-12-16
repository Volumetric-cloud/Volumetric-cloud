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

#ifndef __GST_K4A_SRC_H__
#define __GST_K4A_SRC_H__

#include <stdio.h>
#include <gst/base/gstpushsrc.h>
#include <gst/video/video.h>

#include <k4a/k4a.h>
#include <k4abt.h>

G_BEGIN_DECLS
#define GST_TYPE_K4A_SRC (gst_k4a_src_get_type())
#define GST_K4A_SRC(obj) (G_TYPE_CHECK_INSTANCE_CAST((obj), GST_TYPE_K4A_SRC, GstK4ASrc))
#define GST_K4A_SRC_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_CAST((klass), GST_TYPE_K4A_SRC, GstK4ASrcClass))
#define GST_IS_K4A_SRC(obj) (G_TYPE_CHECK_INSTANCE_TYPE((obj), GST_TYPE_K4A_SRC))
#define GST_IS_K4A_SRC_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE((klass), GST_TYPE_K4A_SRC))

typedef struct _GstK4ASrc GstK4ASrc;
typedef struct _GstK4ASrcClass GstK4ASrcClass;

typedef enum
{
  GST_K4A_SRC_FILE_TRANSFER,
  GST_K4A_SRC_NEXT_PROGRAM_CHAIN,
  GST_K4A_SRC_INVALID_DATA
} GstK4AState;

struct _GstK4ASrc
{
  GstPushSrc element;

  GstK4AState state;
  char *serial_number;
  char *intrinsic_filepath;
  gint device_index;

  gint camera_fps;
  gint color_resolution;
  gint color_format;
  gint depth_mode;
  gint mapping_mode;
  bool synchronized_images_only;
  gint wired_sync_mode;
  gint color_control_mode;
  gint exposure_time_ms;
  gint brightness;
  gint white_balance_kelvins;
  gint saturation;
  gint body_map;

  gint depth_delay_off_color_usec;
  gint subordinate_delay_off_master_usec;

  GstVideoInfo info;
  GstCaps *gst_caps;

  /* Timestamp of the first frame */
  GstClockTime k4a_timestamp_start;

  /* K4A variables */
  k4a_device_t device;
  k4a_device_configuration_t config;
  k4a_transformation_t transformation;
  k4a_calibration_t calibration;
  k4abt_tracker_configuration_t tracker_config;
  k4abt_tracker_t tracker;
};

struct _GstK4ASrcClass
{
  GstPushSrcClass parent_class;
};

GType gst_k4a_src_get_type(void);
gboolean gst_k4asrc_plugin_init(GstPlugin *plugin);

G_END_DECLS
#endif /* __GST_K4A_SRC_H__ */
