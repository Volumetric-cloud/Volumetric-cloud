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

#ifndef __GST_OB_SRC_H__
#define __GST_OB_SRC_H__

#include <gst/base/gstpushsrc.h>
#include <gst/video/video.h>
#include <libobsensor/ObSensor.h>

G_BEGIN_DECLS
#define GST_TYPE_OB_SRC (gst_ob_src_get_type())
#define GST_OB_SRC(obj) (G_TYPE_CHECK_INSTANCE_CAST((obj), GST_TYPE_OB_SRC, GstObSrc))
#define GST_OB_SRC_CLASS(klass) (G_TYPE_CHECK_CLASS_CAST((klass), GST_TYPE_OB_SRC, GstObSrcClass))
#define GST_IS_OB_SRC(obj) (G_TYPE_CHECK_INSTANCE_TYPE((obj), GST_TYPE_OB_SRC))
#define GST_IS_OB_SRC_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE((klass), GST_TYPE_OB_SRC))

typedef struct _GstObSrc GstObSrc;
typedef struct _GstObSrcClass GstObSrcClass;


typedef enum
{
    OB_FRAMES_PER_SECOND_5 = 0, /**< 5 FPS */
    OB_FRAMES_PER_SECOND_15,    /**< 15 FPS */
    OB_FRAMES_PER_SECOND_30    /**< 30 FPS */
}  fps_t;

typedef enum
{
    OB_DEPTH_MODE_OFF = 0,         /**< Depth sensor will be turned off with this setting. */
    OB_DEPTH_MODE_NFOV_2X2BINNED,  /**< Depth captured at 320x288. Passive IR is also captured at 320x288. */
    OB_DEPTH_MODE_NFOV_UNBINNED,   /**< Depth captured at 640x576. Passive IR is also captured at 640x576. */
    OB_DEPTH_MODE_WFOV_2X2BINNED,  /**< Depth captured at 512x512. Passive IR is also captured at 512x512. */
    OB_DEPTH_MODE_WFOV_UNBINNED    /**< Depth captured at 1024x1024. Passive IR is also captured at 1024x1024. */
} depth_mode_t;

typedef enum
{
    OB_COLOR_RESOLUTION_OFF = 0,   /**< Color camera will be turned off with this setting */
    OB_COLOR_RESOLUTION_720P,      /**< 1280 * 720  16:9 */
    OB_COLOR_RESOLUTION_1080P,     /**< 1920 * 1080 16:9 */
    OB_COLOR_RESOLUTION_1440P,     /**< 2560 * 1440 16:9 */
    OB_COLOR_RESOLUTION_2160P      /**< 3840 * 2160 16:9 */
} color_resolution_t;

 typedef enum
 {
    OB_COLOR_FORMAT_MJPG,
    OB_COLOR_FORMAT_NV12,
    OB_COLOR_FORMAT_YUY2,
    OB_COLOR_FORMAT_BGRA
 } color_format_t;

struct _GstObSrc
{
  GstPushSrc              element;
  GstVideoInfo            info;
  GstCaps                 *gst_caps;
  ob_error                *ob_error;
  ob_pipeline             *ob_pipeline;
  ob_device               *ob_device;
  ob_config               *ob_config;
  ob_stream_profile       *ob_color_profile, *ob_depth_profile;
  ob_stream_profile_list  *ob_color_profiles, *ob_depth_profiles;
  ob_filter               *align_filter;
  ob_frame                *ob_frameset, *new_frame_set;
  ob_frame                *depth_frame, *color_frame;
  ob_frame                *new_depth_frame;
  ob_frame                *new_color_frame;
  gchar                   serial_number[32];
  GstClockTime            start_ts;
  gint                    device_index;
  gint                    sync_mode;
  gint                    color_resolution;
  gint                    color_format;
  gint                    depth_mode;
  gint                    camera_fps;
  gint                    depth_delay_off_color_usec;
  gint                    subordinate_delay_off_master_usec;
  gint                    timestamp_offset;
  gint                    indicator_light;
  gint                    heartbeat;
  gint                    ir_mode;
  gint                    timer_reset_signal;
  gint                    usb_power;
  gint                    dc_power;
  gint                    recovery_mode;
  gint                    timer_reset_enable;
  gint                    color_auto_exposure;
  gint                    color_exposure;
  gint                    color_gain;
  gint                    color_auto_white_balance;
  gint                    color_white_balance;
  gint                    color_brightness;
  gint                    color_sharpness;
  gint                    color_saturation;
  gint                    color_contrast;
  gint                    color_power;
  gint                    depth_exposure;
  gint                    ir_exposure;
  gint                    color_hdr;
  gint                    accl_transform;
  gint                    gyro_transform;
};

struct _GstObSrcClass
{
  GstPushSrcClass parent_class;
};

GType gst_ob_src_get_type(void);
gboolean gst_ob_src_plugin_init(GstPlugin *plugin);

G_END_DECLS
#endif /* __GST_OB_SRC_H__ */
