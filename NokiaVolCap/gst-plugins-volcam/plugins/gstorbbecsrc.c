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

/**
 * SECTION:element-obsrc
 * @title: obsrc
 *
 * ORBBEC camera source element based on ORBBEC SDK version 2
 *
 * ## Example launch lines
 * |[
 * gst-launch-1.0 obsrc ! obdemux name=d d.src_depth ! queue ! videoconvert ! autovideosink d.src_color ! queue ! videoconvert ! autovideosink
 * ]| This pipeline shows the videos (color and depth in separate windows) captured from ORBBEC cameras.
 *
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "gstorbbecsrc.h"

GST_DEBUG_CATEGORY_STATIC(ob_src_debug);
#define GST_CAT_DEFAULT ob_src_debug
static GstStaticPadTemplate srctemplate = GST_STATIC_PAD_TEMPLATE(
  "src", GST_PAD_SRC, GST_PAD_ALWAYS, GST_STATIC_CAPS(GST_VIDEO_CAPS_MAKE("{Y444_16LE}")));

enum
{
  PROP_0,
  PROP_DEVICE_INDEX,
  PROP_SYNC_MODE,
  PROP_COLOR_RESOLUTION,
  PROP_COLOR_FORMAT,
  PROP_DEPTH_MODE,
  PROP_CAMERA_FPS,
  PROP_DEPTH_DELAY_OFF_COLOR_USEC,
  PROP_SUBORDINATE_DELAY_OFF_MASTER_USEC,
  PROP_TIMESTAMP_OFFSET,
  PROP_INDICATOR_LIGHT,
  PROP_HEARTBEAT,
  PROP_SWITCH_IR_MODE,
  PROP_TIMER_RESET_SIGNAL,
  PROP_USB_POWER_STATE,
  PROP_DC_POWER_STATE,
  PROP_BOOT_INTO_RECOVERY_MODE,
  PROP_TIMER_RESET_ENABLE,
  PROP_COLOR_AUTO_EXPOSURE,
  PROP_COLOR_EXPOSURE,
  PROP_COLOR_GAIN,
  PROP_COLOR_AUTO_WHITE_BALANCE,
  PROP_COLOR_WHITE_BALANCE,
  PROP_COLOR_BRIGHTNESS,
  PROP_COLOR_SHARPNESS,
  PROP_COLOR_SATURATION,
  PROP_COLOR_CONTRAST,
  PROP_COLOR_POWER_LINE_FREQUENCY,
  PROP_DEPTH_EXPOSURE,
  PROP_IR_EXPOSURE,
  PROP_COLOR_HDR,
  PROP_SDK_ACCEL_FRAME_TRANSFORMED,
  PROP_SDK_GYRO_FRAME_TRANSFORMED
};

static uint32_t FPS[] =          {5, 15, 30};
static uint32_t COLOR_WIDTH[] =  {0, 1280, 1920, 2560, 3840};
static uint32_t COLOR_HEIGHT[] = {0, 720, 1080, 1440, 2160};
static uint32_t DEPTH_WIDTH[] =  {0, 320, 640, 512, 1024};
static uint32_t DEPTH_HEIGHT[] = {0, 288, 576, 512, 1024};
static uint32_t COLOR_FORMAT[] = {OB_FORMAT_MJPG, OB_FORMAT_NV12, OB_FORMAT_YUY2, OB_FORMAT_BGRA};

#define FRAMESET_TIMEOUT_IN_MS 1000
#define CLOCK_SYNC_INTERVAL 60000

#define DEFAULT_WIRED_SYNC_MODE OB_MULTI_DEVICE_SYNC_MODE_STANDALONE
#define GST_TYPE_OB_SRC_WIRED_SYNC_MODE (gst_ob_src_wired_sync_mode_get_type())
static GType gst_ob_src_wired_sync_mode_get_type(void)
{
  static GType etype = 0;
  if (etype == 0) {
    static const GEnumValue values[] = {
      {OB_MULTI_DEVICE_SYNC_MODE_STANDALONE, "Single device, neither process input trigger signal nor output trigger signal.", "standalone"},
      {OB_MULTI_DEVICE_SYNC_MODE_PRIMARY, "Primary device. Ignore process input trigger signal, only output trigger signal to secondary devices.", "master"},
      {OB_MULTI_DEVICE_SYNC_MODE_SECONDARY, "Secondary device. Both process input trigger signal and output trigger signal to other devices.", "slave"},
      {OB_MULTI_DEVICE_SYNC_MODE_SECONDARY_SYNCED, "Secondary device. Both process input trigger signal and output trigger signal to other devices.", "slave_synced"},
      {0, NULL, NULL},
    };
    etype = g_enum_register_static("ob_sync_mode_t", values);
  }
  return etype;
}

#define DEFAULT_COLOR_RESOLUTION OB_COLOR_RESOLUTION_720P
#define GST_TYPE_OB_SRC_COLOR_RESOLUTION (gst_ob_src_color_resolution_get_type())
static GType gst_ob_src_color_resolution_get_type(void)
{
  static GType etype = 0;
  if (etype == 0) {
    static const GEnumValue values[] = {
      {OB_COLOR_RESOLUTION_OFF,   "Color camera will be turned off with this setting.", "off"},
      {OB_COLOR_RESOLUTION_720P,  "1280 * 720 16:9", "720p"},
      {OB_COLOR_RESOLUTION_1080P, "1920 * 1080 16:9", "1080p"},
      {OB_COLOR_RESOLUTION_1440P, "2560 * 1440 16:9", "1440p"},
      {OB_COLOR_RESOLUTION_2160P, "3840 * 2160 16:9", "2160p"},
      {0, NULL, NULL},
    };
    etype = g_enum_register_static("color_resolution_t", values);
  }
  return etype;
}

#define DEFAULT_COLOR_FORMAT OB_COLOR_FORMAT_BGRA
#define GST_TYPE_OB_SRC_COLOR_FORMAT (gst_ob_src_color_format_get_type())
static GType gst_ob_src_color_format_get_type(void)
{
  static GType etype = 0;
  if (etype == 0) {
    static const GEnumValue values[] = {
      {OB_COLOR_FORMAT_MJPG, "", "MJPEG"},
      {OB_COLOR_FORMAT_NV12, "", "NV12"},
      {OB_COLOR_FORMAT_YUY2, "", "YUY2"},
      {OB_COLOR_FORMAT_BGRA, "", "BGRA32"},
      {0, NULL, NULL},
    };
    etype = g_enum_register_static("image_format_t", values);
  }
  return etype;
}

#define DEFAULT_CAMERA_FPS OB_FRAMES_PER_SECOND_30
#define GST_TYPE_OB_SRC_CAMERA_FPS (gst_ob_src_camera_fps_get_type())
static GType gst_ob_src_camera_fps_get_type(void)
{
  static GType etype = 0;
  if (etype == 0) {
    static const GEnumValue values[] = {
      {OB_FRAMES_PER_SECOND_5, "camera captures at 5 frames per second", "5 fps"},
      {OB_FRAMES_PER_SECOND_15, "camera captures at 15 frames per second", "15 fps"},
      {OB_FRAMES_PER_SECOND_30, "camera captures at 30 frames per second", "30 fps"},
      {0, NULL, NULL},
    };
    etype = g_enum_register_static("fps_t", values);
  }
  return etype;
}

#define DEFAULT_DEPTH_MODE OB_DEPTH_MODE_NFOV_UNBINNED
#define GST_TYPE_OB_SRC_DEPTH_MODE (gst_ob_src_depth_mode_get_type())
static GType gst_ob_src_depth_mode_get_type(void)
{
  static GType etype = 0;
  if (etype == 0) {
    static const GEnumValue values[] = {
      {OB_DEPTH_MODE_OFF, "Depth sensor will be turned off with this setting.", "OFF"},
      {OB_DEPTH_MODE_NFOV_2X2BINNED,
       "Depth captured at 320x288.Passive IR is also captured at 320x288.", "NFOV_2X2BINNED"},
      {OB_DEPTH_MODE_NFOV_UNBINNED,
       "Depth captured at 640x576. Passive IR is also captured at 640x576.", "NFOV_UNBINNED"},
      {OB_DEPTH_MODE_WFOV_2X2BINNED,
       "Depth captured at 512x512. Passive IR is also captured at 512x512.", "WFOV_2X2BINNED"},
      {OB_DEPTH_MODE_WFOV_UNBINNED,
       "Depth captured at 1024x1024. Passive IR is also captured at 1024x1024.", "WFOV_UNBINNED"},
      {0, NULL, NULL},
    };
    etype = g_enum_register_static("depth_mode_t", values);
  }
  return etype;
}

/* GObject methods */
static void gst_ob_src_dispose(GObject *object);
static void gst_ob_src_finalize(GObject *gobject);
static void gst_ob_src_set_property(GObject *object, guint prop_id, const GValue *value,
                                     GParamSpec *pspec);
static void gst_ob_src_get_property(GObject *object, guint prop_id, GValue *value,
                                     GParamSpec *pspec);

/* basesrc methods */
static gboolean gst_ob_src_start(GstBaseSrc *bsrc);
static gboolean gst_ob_src_stop(GstBaseSrc *bsrc);
static gboolean gst_ob_src_set_caps(GstBaseSrc *src, GstCaps *caps);
static GstCaps *gst_ob_src_get_caps(GstBaseSrc *src, GstCaps *filter);
static gboolean gst_ob_src_decide_allocation(GstBaseSrc *bsrc, GstQuery *query);

/* element methods */
static GstStateChangeReturn gst_ob_src_change_state(GstElement *element,
                                                     GstStateChange transition);

/* pushsrc method */
static GstFlowReturn gst_ob_src_fill(GstPushSrc *src, GstBuffer *buf);

/* interaction methods */
static gboolean ob_initialize_devices(GstObSrc *src);
static GstFlowReturn ob_read_gstbuffer(GstObSrc *src, GstBuffer *buf);

#define parent_class gst_ob_src_parent_class
G_DEFINE_TYPE(GstObSrc, gst_ob_src, GST_TYPE_PUSH_SRC);

static void gst_ob_src_class_init(GstObSrcClass *klass)
{
  GObjectClass *gobject_class;
  GstPushSrcClass *pushsrc_class;
  GstBaseSrcClass *basesrc_class;
  GstElementClass *element_class = GST_ELEMENT_CLASS(klass);

  gobject_class = (GObjectClass *)klass;
  basesrc_class = (GstBaseSrcClass *)klass;
  pushsrc_class = (GstPushSrcClass *)klass;

  gobject_class->dispose      = gst_ob_src_dispose;
  gobject_class->finalize     = gst_ob_src_finalize;
  gobject_class->set_property = gst_ob_src_set_property;
  gobject_class->get_property = gst_ob_src_get_property;


  g_object_class_install_property(
    gobject_class, PROP_DEVICE_INDEX,
    g_param_spec_int(
      "device-index", "Device Index", "Index of a device.", 0, 8, 0,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_SYNC_MODE,
    g_param_spec_enum(
      "sync-mode", "Synchronization mode.",
      "Synchronization mode when connecting two or more devices together.",
      GST_TYPE_OB_SRC_WIRED_SYNC_MODE, DEFAULT_WIRED_SYNC_MODE,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_COLOR_RESOLUTION,
    g_param_spec_enum(
      "color-resolution", "Color sensor resolution",
      "Color sensor resolution coresonding to ob_color_resolution_t enum value",
      GST_TYPE_OB_SRC_COLOR_RESOLUTION, DEFAULT_COLOR_RESOLUTION,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_COLOR_FORMAT,
    g_param_spec_enum(
      "color-format", "Color format.",
      "The image format indicates how the ob_image_t buffer data is interpreted.",
      GST_TYPE_OB_SRC_COLOR_FORMAT, DEFAULT_COLOR_FORMAT,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_CAMERA_FPS,
    g_param_spec_enum(
      "camera-fps", "Camera frame rate", "Color and depth sensor frame rate.",
      GST_TYPE_OB_SRC_CAMERA_FPS, DEFAULT_CAMERA_FPS,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_DEPTH_MODE,
    g_param_spec_enum(
      "depth-mode", "Depth sensor cature mode",
      "Depth sensor cature mode coresonding to ob_depth_mode_t enum value",
      GST_TYPE_OB_SRC_DEPTH_MODE, DEFAULT_DEPTH_MODE,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_DEPTH_DELAY_OFF_COLOR_USEC,
    g_param_spec_int(
      "depth-delay",
      "Desired delay between the capture of the color image and the capture of the depth image.",
      "A negative value indicates that the depth image should be captured before the color image.",
      INT_MIN, INT_MAX, 0,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_SUBORDINATE_DELAY_OFF_MASTER_USEC,
    g_param_spec_int(
      "subordinate-delay", "The external synchronization timing.",
      "If this camera is a subordinate, this sets the capture delay between the color camera "
      "capture and the external input pulse. A setting of zero indicates that the master and "
      "subordinate color images should be aligned.",
      INT_MIN, INT_MAX, 0,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_TIMESTAMP_OFFSET,
    g_param_spec_int(
      "timestamp-offset", "Timestamp Offset", "Timestamp adjustment.", 0, 0, 0,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_INDICATOR_LIGHT,
    g_param_spec_boolean(
      "indicator-light", "Indicator Light", "Indicator switch, 0: Disable, 1: Enable",
      TRUE, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_HEARTBEAT,
    g_param_spec_boolean(
      "heartbeat", "Heartbeat", " Heartbeat monitoring function switch, 0: Disable, 1: Enable",
      FALSE, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_SWITCH_IR_MODE,
    g_param_spec_int(
      "ir-mode", "IR Mode", "Switch infrared imaging mode, 0: active IR mode, 1: passive IR mode.", 0, 1, 0,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_TIMER_RESET_SIGNAL,
    g_param_spec_boolean(
      "timer-reset-signal", "Timer Reset Signal", "Reset device time to zero",
      FALSE, (GParamFlags)(G_PARAM_WRITABLE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_USB_POWER_STATE,
    g_param_spec_int(
      "usb-power", "USB Power State", "USB's power state, enum type: OBUSBPowerState", OB_USB_POWER_NO_PLUGIN, OB_USB_POWER_5V_0A9, OB_USB_POWER_5V_0A9,
      (GParamFlags)(G_PARAM_READABLE | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_DC_POWER_STATE,
    g_param_spec_int(
      "dc-power", "DC Power State", "DC Power State, enum type: OBDCPowerState", OB_DC_POWER_NO_PLUGIN, OB_DC_POWER_PLUGIN, OB_DC_POWER_PLUGIN,
      (GParamFlags)(G_PARAM_READABLE | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_BOOT_INTO_RECOVERY_MODE,
    g_param_spec_boolean(
      "recovery-mode", "Boot into recovery mode",
      "Enter recovery mode (flashing mode) when boot the device. \
      The device will take effect after rebooting with the enable option. \
      After entering recovery mode, you can upgrade the device system. Upgrading the system may cause system damage, please use it with caution.",
      FALSE, (GParamFlags)(G_PARAM_WRITABLE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_TIMER_RESET_ENABLE,
    g_param_spec_boolean(
      "timer-reset-enable", "Timer Reset Enable", "Timer reset function enable",
      FALSE, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_COLOR_AUTO_EXPOSURE,
    g_param_spec_boolean(
      "color-auto-exposure", "Color Auto Exposure", "Color camera auto exposure",
      TRUE, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_COLOR_EXPOSURE,
    g_param_spec_int(
      "color-exposure", "Color Exposure Value", "Color camera exposure adjustment", 1, 300, 150,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_COLOR_GAIN,
    g_param_spec_int(
      "color-gain", "Color Gain Value", "Color camera gain adjustment", 0, 80, 40,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_COLOR_AUTO_WHITE_BALANCE,
    g_param_spec_boolean(
      "color-auto-white-balance", "Color Auto White Balance", "Color camera automatic white balance",
      TRUE, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_COLOR_WHITE_BALANCE,
    g_param_spec_int(
      "color-white-balance", "Color White Balance Value", "Color camera white balance adjustment", 2000, 11000, 6500,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_COLOR_BRIGHTNESS,
    g_param_spec_int(
      "color-brightness", "Color Brightness Value", "Color camera brightness adjustment", 1, 20, 10,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_COLOR_SHARPNESS,
    g_param_spec_int(
      "color-sharpness", "Color Sharpness Value", "Color camera sharpness adjustment", 1, 40, 20,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_COLOR_SATURATION,
    g_param_spec_int(
      "color-saturation", "Color Saturation Value", "Color camera saturation adjustment", 1, 255, 127,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_COLOR_CONTRAST,
    g_param_spec_int(
      "color-contrast", "Color Contrast Value", "Color camera contrast adjustment", 1, 99, 50,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_COLOR_POWER_LINE_FREQUENCY,
    g_param_spec_int(
      "color-power", "Color Power Line Frequence", "Color Camera Power Line Frequency", 0, 2, 1,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_DEPTH_EXPOSURE,
    g_param_spec_int(
      "depth-exposure", "Depth Exposure", "Depth camera exposure adjustment (infrared cameras will be set synchronously under some models of devices)", 20, 125, 20,
      (GParamFlags)(G_PARAM_READABLE | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_IR_EXPOSURE,
    g_param_spec_int(
      "ir-exposure", "IR Exposure", "Infrared camera exposure adjustment (some models of devices will set the depth camera synchronously)", 20, 125, 20,
      (GParamFlags)(G_PARAM_READABLE | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_COLOR_HDR,
    g_param_spec_boolean(
      "color-hdr", "Color HDR", "Color camera HDR",
      FALSE, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_SDK_ACCEL_FRAME_TRANSFORMED,
    g_param_spec_boolean(
      "accl-transform", "SDK Accelerometer Frame Transformed", "Accel data conversion function switch (on by default)",
      TRUE, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_SDK_GYRO_FRAME_TRANSFORMED,
    g_param_spec_boolean(
      "gyro-transform", "SDK Gyro Frame Transformed", "Gyro data conversion function switch (on by default)",
      TRUE, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  basesrc_class->start             = GST_DEBUG_FUNCPTR(gst_ob_src_start);
  basesrc_class->stop              = GST_DEBUG_FUNCPTR(gst_ob_src_stop);
  basesrc_class->get_caps          = GST_DEBUG_FUNCPTR(gst_ob_src_get_caps);
  basesrc_class->set_caps          = GST_DEBUG_FUNCPTR(gst_ob_src_set_caps);
  basesrc_class->decide_allocation = GST_DEBUG_FUNCPTR(gst_ob_src_decide_allocation);

  gst_element_class_add_static_pad_template(element_class, &srctemplate);

  gst_element_class_set_static_metadata(element_class, "ORBBEC camera source element based on ORBBEC SDK V2", "Source/Video",
                                        "ORBBEC camera source element",
                                        "Sudarshan Bisht <sudarshan.bisht@nokia.com>");

  element_class->change_state = gst_ob_src_change_state;

  pushsrc_class->fill = GST_DEBUG_FUNCPTR(gst_ob_src_fill);

  GST_DEBUG_CATEGORY_INIT(ob_src_debug, "obsrc", 0, "camera source element based on ORBBEC SDK");
}

static void gst_ob_src_init(GstObSrc *src)
{
  gst_base_src_set_live(GST_BASE_SRC(src), TRUE);
  gst_base_src_set_format(GST_BASE_SRC(src), GST_FORMAT_TIME);

  src->ob_error                           = NULL;
  src->ob_device                          = NULL;
  src->ob_pipeline                        = NULL;
  src->ob_config                          = NULL;
  src->ob_config                          = NULL;
  src->ob_color_profile                   = NULL;
  src->ob_depth_profile                   = NULL;
  src->ob_color_profiles                  = NULL;
  src->ob_depth_profiles                  = NULL;
  src->align_filter                       = NULL;
  src->ob_frameset                        = NULL;
  src->new_frame_set                      = NULL;
  src->depth_frame                        = NULL;
  src->color_frame                        = NULL;
  src->new_depth_frame                    = NULL;
  src->new_color_frame                    = NULL;
  src->start_ts                           = GST_CLOCK_TIME_NONE;
  src->device_index                       = 0;
  src->sync_mode                          = 0;
  src->color_resolution                   = 0;
  src->color_format                       = 0;
  src->depth_mode                         = 0;
  src->camera_fps                         = 0;
  src->depth_delay_off_color_usec         = 0;
  src->subordinate_delay_off_master_usec  = 0;
  src->timestamp_offset                   = 0;
  src->indicator_light                    = 0;
  src->heartbeat                          = 0;
  src->ir_mode                            = 0;
  src->timer_reset_signal                 = 1;
  src->usb_power                          = 0;
  src->dc_power                           = 0;
  src->recovery_mode                      = 0;
  src->timer_reset_enable                 = 0;
  src->color_auto_exposure                = 0;
  src->color_exposure                     = 0;
  src->color_gain                         = 0;
  src->color_auto_white_balance           = 0;
  src->color_white_balance                = 0;
  src->color_brightness                   = 0;
  src->color_sharpness                    = 0;
  src->color_saturation                   = 0;
  src->color_contrast                     = 0;
  src->color_power                        = 0;
  src->depth_exposure                     = 0;
  src->ir_exposure                        = 0;
  src->color_hdr                          = 0;
  src->accl_transform                     = 0;
  src->gyro_transform                     = 0;
  memset(src->serial_number, 0, 32);
}

static void gst_ob_src_dispose(GObject *object)
{
  GstObSrc *src = GST_OB_SRC(object);

  if (src->gst_caps)
    gst_caps_unref(src->gst_caps);

  G_OBJECT_CLASS(parent_class)->dispose(object);
}

void check_error(GstObSrc *src)
{
    if (src->ob_error) {
        GST_ERROR_OBJECT(src, "ob_error was raised: \tcall: %s(%s)", ob_error_function(src->ob_error), ob_error_args(src->ob_error));
        GST_ERROR_OBJECT(src, "\tmessage: %s", ob_error_message(src->ob_error));
        GST_ERROR_OBJECT(src, "\terror type: %d", ob_error_exception_type(src->ob_error));
        ob_delete_error(src->ob_error);
        exit(1);
    }
}

static void gst_ob_src_finalize(GObject *gobject)
{
  GstObSrc *src = GST_OB_SRC(gobject);

  // delete aign filter
  if (src->align_filter != NULL) {
    ob_delete_filter(src->align_filter, &src->ob_error);
    check_error(src);
    src->align_filter = NULL;
  }

  // stop the pipeline
  if (src->ob_pipeline != NULL) {
    ob_pipeline_stop(src->ob_pipeline, &src->ob_error);
    check_error(src);
    src->ob_pipeline = NULL;
  }

  // destroy profile
  if (src->ob_depth_profile != NULL) {
    ob_delete_stream_profile(src->ob_depth_profile, &src->ob_error);
    check_error(src);
    src->ob_depth_profile = NULL;
  }

  // destroy profile list
  if (src->ob_depth_profiles != NULL) {
    ob_delete_stream_profile_list(src->ob_depth_profiles, &src->ob_error);
    check_error(src);
    src->ob_depth_profiles = NULL;
  }

  // destroy profile
  if (src->ob_color_profile != NULL) {
    ob_delete_stream_profile(src->ob_color_profile, &src->ob_error);
    check_error(src);
    src->ob_color_profile = NULL;
  }

  // destroy profile list
  if (src->ob_color_profiles != NULL) {
    ob_delete_stream_profile_list(src->ob_color_profiles, &src->ob_error);
    check_error(src);
    src->ob_color_profiles = NULL;
  }

  // destroy the device
  if (src->ob_device != NULL) {
    ob_delete_device(src->ob_device, &src->ob_error);
    check_error(src);
    src->ob_device = NULL;
  }

  // destroy the pipeline
  if (src->ob_pipeline != NULL) {
    ob_delete_pipeline(src->ob_pipeline, &src->ob_error);
    check_error(src);
    src->ob_pipeline= NULL;
  }

  if (src->gst_caps) {
    gst_caps_unref(src->gst_caps);
    src->gst_caps = NULL;
  }
}

static void gst_ob_src_set_property(GObject *object, guint prop_id, const GValue *value,
                                     GParamSpec *pspec)
{
  GstObSrc *src = GST_OB_SRC(object);

  GST_OBJECT_LOCK(src);

  switch(prop_id) {
  case PROP_DEVICE_INDEX:
    src->device_index = g_value_get_int(value);
    break;
  case PROP_SYNC_MODE:
    src->sync_mode = g_value_get_enum(value);
    break;
  case PROP_COLOR_RESOLUTION:
    src->color_resolution = g_value_get_enum(value);
    break;
  case PROP_COLOR_FORMAT:
    src->color_format = g_value_get_enum(value);
    break;
  case PROP_CAMERA_FPS:
    src->camera_fps = g_value_get_enum(value);
    break;
  case PROP_DEPTH_MODE:
    src->depth_mode = g_value_get_enum(value);
    break;
  case PROP_DEPTH_DELAY_OFF_COLOR_USEC:
    src->depth_delay_off_color_usec = g_value_get_int(value);
    break;
  case PROP_SUBORDINATE_DELAY_OFF_MASTER_USEC:
    src->subordinate_delay_off_master_usec = g_value_get_int(value);
    break;
  case PROP_TIMESTAMP_OFFSET:
    src->timestamp_offset = g_value_get_int(value);
    break;
  case PROP_INDICATOR_LIGHT:
    src->indicator_light = g_value_get_boolean(value);
    break;
  case PROP_HEARTBEAT:
    src->heartbeat = g_value_get_boolean(value);
    break;
  case PROP_SWITCH_IR_MODE:
    src->ir_mode = g_value_get_int(value);
    break;
  case PROP_TIMER_RESET_SIGNAL:
    src->timer_reset_signal = g_value_get_boolean(value);
    break;
  case PROP_BOOT_INTO_RECOVERY_MODE:
    src->recovery_mode = g_value_get_boolean(value);
    break;
  case PROP_TIMER_RESET_ENABLE:
    src->timer_reset_enable = g_value_get_boolean(value);
    break;
  case PROP_COLOR_AUTO_EXPOSURE:
    src->color_auto_exposure = g_value_get_boolean(value);
    break;
  case PROP_COLOR_EXPOSURE:
    src->color_exposure = g_value_get_int(value);
    break;
  case PROP_COLOR_GAIN:
    src->color_gain = g_value_get_int(value);
    break;
  case PROP_COLOR_AUTO_WHITE_BALANCE:
    src->color_auto_white_balance = g_value_get_boolean(value);
    break;
  case PROP_COLOR_WHITE_BALANCE:
    src->color_white_balance = g_value_get_int(value);
    break;
  case PROP_COLOR_BRIGHTNESS:
    src->color_brightness = g_value_get_int(value);
    break;
  case PROP_COLOR_SHARPNESS:
    src->color_sharpness = g_value_get_int(value);
    break;
  case PROP_COLOR_SATURATION:
    src->color_saturation = g_value_get_int(value);
    break;
  case PROP_COLOR_CONTRAST:
    src->color_contrast = g_value_get_int(value);
    break;
  case PROP_COLOR_POWER_LINE_FREQUENCY:
    src->color_power = g_value_get_int(value);
    break;
  case PROP_COLOR_HDR:
    src->color_hdr = g_value_get_boolean(value);
    break;
  case PROP_SDK_ACCEL_FRAME_TRANSFORMED:
    src->accl_transform = g_value_get_boolean(value);
    break;
  case PROP_SDK_GYRO_FRAME_TRANSFORMED:
    src->gyro_transform = g_value_get_boolean(value);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
    break;
  }

  GST_OBJECT_UNLOCK(src);
}

static void gst_ob_src_get_property(GObject *object, guint prop_id, GValue *value,
                                     GParamSpec *pspec)
{
  GstObSrc *src = GST_OB_SRC(object);

  GST_OBJECT_LOCK(src);

  switch(prop_id) {

  case PROP_DEVICE_INDEX:
    g_value_set_int(value, src->device_index);
    break;
  case PROP_SYNC_MODE:
    g_value_set_enum(value, src->sync_mode);
    break;
  case PROP_COLOR_RESOLUTION:
    g_value_set_enum(value, src->color_resolution);
    break;
  case PROP_COLOR_FORMAT:
    g_value_set_enum(value, src->color_format);
    break;
  case PROP_CAMERA_FPS:
    g_value_set_enum(value, src->camera_fps);
    break;
  case PROP_DEPTH_MODE:
    g_value_set_enum(value, src->depth_mode);
    break;
  case PROP_DEPTH_DELAY_OFF_COLOR_USEC:
    g_value_set_int(value, src->depth_delay_off_color_usec);
    break;
  case PROP_SUBORDINATE_DELAY_OFF_MASTER_USEC:
    g_value_set_int(value, src->subordinate_delay_off_master_usec);
    break;
  case PROP_TIMESTAMP_OFFSET:
    g_value_set_int(value, src->timestamp_offset);
    break;
  case PROP_INDICATOR_LIGHT:
    g_value_set_boolean(value, src->indicator_light);
    break;
  case PROP_HEARTBEAT:
    g_value_set_boolean(value, src->heartbeat);
    break;
  case PROP_SWITCH_IR_MODE:
    g_value_set_int(value, src->ir_mode);
    break;
  case PROP_USB_POWER_STATE:
      g_value_set_int(value, src->usb_power);
    break;
  case PROP_DC_POWER_STATE:
      g_value_set_int(value, src->dc_power);
    break;
  case PROP_TIMER_RESET_ENABLE:
    g_value_set_boolean(value, src->timer_reset_enable);
    break;
  case PROP_COLOR_AUTO_EXPOSURE:
    g_value_set_boolean(value, src->color_auto_exposure);
    break;
  case PROP_COLOR_EXPOSURE:
    g_value_set_int(value, src->color_exposure);
    break;
  case PROP_COLOR_GAIN:
    g_value_set_int(value, src->color_gain);
    break;
  case PROP_COLOR_AUTO_WHITE_BALANCE:
    g_value_set_boolean(value, src->color_auto_white_balance);
    break;
  case PROP_COLOR_WHITE_BALANCE:
    g_value_set_int(value, src->color_white_balance);
    break;
  case PROP_COLOR_BRIGHTNESS:
    g_value_set_int(value, src->color_brightness);
    break;
  case PROP_COLOR_SHARPNESS:
    g_value_set_int(value, src->color_sharpness);
    break;
  case PROP_COLOR_SATURATION:
    g_value_set_int(value, src->color_saturation);
    break;
  case PROP_COLOR_CONTRAST:
    g_value_set_int(value, src->color_contrast);
    break;
  case PROP_COLOR_POWER_LINE_FREQUENCY:
    g_value_set_int(value, src->color_power);
    break;
  case PROP_DEPTH_EXPOSURE:
    g_value_set_int(value, src->depth_exposure);
    break;
  case PROP_IR_EXPOSURE:
    g_value_set_int(value, src->ir_exposure);
    break;
  case PROP_COLOR_HDR:
    g_value_set_boolean(value, src->color_hdr);
    break;
  case PROP_SDK_ACCEL_FRAME_TRANSFORMED:
    g_value_set_boolean(value, src->accl_transform);
    break;
  case PROP_SDK_GYRO_FRAME_TRANSFORMED:
    g_value_set_boolean(value, src->gyro_transform);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
    break;
  }

  GST_OBJECT_UNLOCK(src);
}

/* Interesting info from gstv4l2src.c:
 * "start and stop are not symmetric -- start will open the device, but not
 * start capture. it's setcaps that will start capture, which is called via
 * basesrc's negotiate method. stop will both stop capture and close t device."
 */
static gboolean gst_ob_src_start(GstBaseSrc *bsrc)
{
  // TODO should I copy here the opening device?
  GstObSrc *src = GST_OB_SRC (bsrc);

  // This plugin needs to inform about it's own "device-index" property to downstream plugin (patch-gen)
  GstStructure *s = gst_structure_new("obsrc", "device-index", G_TYPE_INT, src->device_index, NULL);
  GstEvent *e     = gst_event_new_custom(GST_EVENT_CUSTOM_DOWNSTREAM, s);
  GST_INFO_OBJECT(src, "camera index : %d", src->device_index);

  return gst_pad_push_event(bsrc->srcpad, e);
}

static gboolean gst_ob_src_stop(GstBaseSrc *bsrc)
{
  // TODO I am closing in finalize or should I here ?
  // GstObSrc *src = GST_OB_SRC (bsrc);
  return TRUE;
}

static GstCaps *gst_ob_src_get_caps(GstBaseSrc *bsrc, GstCaps *filter)
{
  GstObSrc *src;
  GstCaps *caps;
  GstVideoInfo info;
  GstVideoFormat format;

  src = GST_OB_SRC(bsrc);

  GST_OBJECT_LOCK(src);
  if (src->gst_caps)
    goto out;

  // The format does not matter as long we have enough space to put
  // color and depth. The obdemux plugin will take the data and split
  // to appropriate formats
  // This needs only 6 bytes per pixel whereas GST_VIDEO_FORMAT_ARGB64 8 bytes

  format = GST_VIDEO_FORMAT_Y444_16LE;

  gint width  = 1920;
  gint height = 1080;

  switch(src->color_resolution) {
    case 1:
      width  = 1280;
      height = 720;
      break;
    case 2:
      width  = 1920;
      height = 1080;
      break;
    case 3:
      width  = 2560;
      height = 1440;
      break;
    case 4:
      width  = 3840;
      height = 2160;
      break;
    default:
      width  = 3840;
      height = 2160;
      break;
  }

  gst_video_info_init(&info);

  gst_video_info_set_format(&info, format, width, height);
  info.fps_n = FPS[src->camera_fps] > 0 ? FPS[src->camera_fps] : FPS[DEFAULT_CAMERA_FPS];
  info.fps_d = 1;
  caps       = gst_video_info_to_caps(&info);

  GST_INFO_OBJECT(src, "probed caps: %" GST_PTR_FORMAT, caps);
  src->gst_caps = caps;

out:
  GST_OBJECT_UNLOCK(src);

  if (!src->gst_caps)
    return gst_pad_get_pad_template_caps(GST_BASE_SRC_PAD(src));

  return (filter) ? gst_caps_intersect_full(filter, src->gst_caps, GST_CAPS_INTERSECT_FIRST)
                  : gst_caps_ref(src->gst_caps);
}

static gboolean gst_ob_src_set_caps(GstBaseSrc *bsrc, GstCaps *caps)
{
  GstObSrc *src;

  src = GST_OB_SRC(bsrc);

  return gst_video_info_from_caps(&src->info, caps);
}

static GstStateChangeReturn gst_ob_src_change_state(GstElement *element, GstStateChange transition)
{
  GstStateChangeReturn ret = GST_STATE_CHANGE_FAILURE;
  GstObSrc *src           = GST_OB_SRC(element);

  switch(transition) {
  case GST_STATE_CHANGE_NULL_TO_READY:
    if (!ob_initialize_devices(src))
      return GST_STATE_CHANGE_FAILURE;
    break;
  case GST_STATE_CHANGE_READY_TO_PAUSED:
    break;
  case GST_STATE_CHANGE_PAUSED_TO_PLAYING:
    break;
  default:
    break;
  }

  ret = GST_ELEMENT_CLASS(parent_class)->change_state(element, transition);
  if (ret == GST_STATE_CHANGE_FAILURE)
    return ret;

  switch(transition) {
  case GST_STATE_CHANGE_READY_TO_NULL:
    gst_ob_src_stop(GST_BASE_SRC(src));
    if (src->gst_caps) {
      gst_caps_unref(src->gst_caps);
      src->gst_caps = NULL;
    }
    break;
  case GST_STATE_CHANGE_PLAYING_TO_PAUSED:
    break;
  case GST_STATE_CHANGE_PAUSED_TO_READY:
    //gst_ob_src_finalize(src);
    break;
  default:
    break;
  }

  return ret;
}

static GstFlowReturn gst_ob_src_fill(GstPushSrc *bsrc, GstBuffer *buf)
{
  GstObSrc *src = GST_OB_SRC(bsrc);
  return ob_read_gstbuffer(src, buf);
}

static gboolean gst_ob_src_decide_allocation(GstBaseSrc *bsrc, GstQuery *query)
{
  GstBufferPool *pool;
  guint size, min, max;
  gboolean update;
  GstStructure *config;
  GstCaps *caps;
  GstVideoInfo info;

  gst_query_parse_allocation(query, &caps, NULL);
  gst_video_info_from_caps(&info, caps);

  if (gst_query_get_n_allocation_pools(query) > 0) {
    gst_query_parse_nth_allocation_pool(query, 0, &pool, &size, &min, &max);
    update = TRUE;
  }
  else {
    pool = NULL;
    min = max = 0;
    size      = info.size;
    update    = FALSE;
  }

  GST_DEBUG_OBJECT( bsrc, "allocation: size:%u min:%u max:%u pool:%" GST_PTR_FORMAT " caps:%" GST_PTR_FORMAT,
    size, min, max, pool, caps);

  if (!pool)
    pool = gst_video_buffer_pool_new();

  config = gst_buffer_pool_get_config(pool);
  gst_buffer_pool_config_set_params(config, caps, size, min, max);

  if (gst_query_find_allocation_meta(query, GST_VIDEO_META_API_TYPE, NULL)) {
    GST_DEBUG_OBJECT(pool, "activate Video Meta");
    gst_buffer_pool_config_add_option(config, GST_BUFFER_POOL_OPTION_VIDEO_META);
  }

  gst_buffer_pool_set_config(pool, config);

  if (update)
    gst_query_set_nth_allocation_pool(query, 0, pool, size, min, max);
  else
    gst_query_add_allocation_pool(query, pool, size, min, max);

  gst_object_unref(pool);

  return GST_BASE_SRC_CLASS(parent_class)->decide_allocation(bsrc, query);
}

static void set_device_sync_config(GstObSrc *src)
{
  // check if the device supports multi device sync config feature
  bool is_supported = ob_device_is_property_supported(src->ob_device, OB_STRUCT_MULTI_DEVICE_SYNC_CONFIG, OB_PERMISSION_READ_WRITE, &src->ob_error);
  check_error(src);
  if (!is_supported) {
    GST_WARNING_OBJECT(src, "The device does not support multi device sync feature");
    return;
  }

  GST_INFO_OBJECT(src, "The device supports multi device sync feature");

  ob_multi_device_sync_config ob_sync_config =  ob_device_get_multi_device_sync_config(src->ob_device, &src->ob_error);
  check_error(src);

  // Set new sync mode and other configuration only when sync mode has changed
  if (src->sync_mode != ob_sync_config.syncMode) {
    ob_sync_config.syncMode = (ob_multi_device_sync_mode)src->sync_mode;
    ob_sync_config.depthDelayUs = src->depth_delay_off_color_usec;
    ob_sync_config.colorDelayUs = src->subordinate_delay_off_master_usec;
    ob_sync_config.trigger2ImageDelayUs = 0;
    ob_sync_config.triggerOutEnable = true;
    ob_sync_config.triggerOutDelayUs = 0;
    ob_sync_config.framesPerTrigger = 1;

    ob_device_set_multi_device_sync_config(src->ob_device, &ob_sync_config, &src->ob_error);
    check_error(src);

    ob_sync_config =  ob_device_get_multi_device_sync_config(src->ob_device, &src->ob_error);
    check_error(src);

    GST_INFO_OBJECT(src, "new device configuration settings:");
    GST_INFO_OBJECT(src, "sync Mode   : %d", ob_sync_config.syncMode);
    GST_INFO_OBJECT(src, "depth Delay : %d", ob_sync_config.depthDelayUs);
    GST_INFO_OBJECT(src, "color Delay : %d", ob_sync_config.colorDelayUs);
  }
}

static void set_device_properties(GstObSrc *src)
{
  ob_device_set_int_property(src->ob_device, OB_PROP_COLOR_AUTO_EXPOSURE_BOOL, src->color_auto_exposure, &src->ob_error);
  check_error(src);

  ob_device_set_int_property(src->ob_device, OB_PROP_COLOR_AUTO_WHITE_BALANCE_BOOL, src->color_auto_white_balance, &src->ob_error);
  check_error(src);

  ob_device_set_int_property(src->ob_device, OB_PROP_COLOR_BRIGHTNESS_INT, src->color_brightness, &src->ob_error);
  check_error(src);

  ob_device_set_int_property(src->ob_device, OB_PROP_COLOR_SATURATION_INT, src->color_saturation, &src->ob_error);
  check_error(src);

  ob_device_set_int_property(src->ob_device, OB_PROP_COLOR_SHARPNESS_INT, src->color_sharpness, &src->ob_error);
  check_error(src);

  ob_device_set_int_property(src->ob_device, OB_PROP_COLOR_GAIN_INT, src->color_gain, &src->ob_error);
  check_error(src);

  //ob_device_set_int_property(src->ob_device, OB_PROP_COLOR_HDR_BOOL, src->color_hdr, &src->ob_error);
  //check_error(src);

  ob_device_set_int_property(src->ob_device, OB_PROP_COLOR_POWER_LINE_FREQUENCY_INT, src->color_power, &src->ob_error);
  check_error(src);

  ob_device_set_int_property(src->ob_device, OB_PROP_COLOR_CONTRAST_INT, src->color_contrast, &src->ob_error);
  check_error(src);

  ob_device_set_int_property(src->ob_device, OB_PROP_SDK_ACCEL_FRAME_TRANSFORMED_BOOL, src->accl_transform, &src->ob_error);
  check_error(src);

  ob_device_set_int_property(src->ob_device, OB_PROP_SDK_GYRO_FRAME_TRANSFORMED_BOOL, src->gyro_transform, &src->ob_error);
  check_error(src);

  ob_device_set_int_property(src->ob_device, OB_PROP_HEARTBEAT_BOOL, src->heartbeat, &src->ob_error);
  check_error(src);

  ob_device_set_int_property(src->ob_device, OB_PROP_INDICATOR_LIGHT_BOOL, src->indicator_light, &src->ob_error);
  check_error(src);

  //ob_device_set_int_property(src->ob_device, OB_PROP_SWITCH_IR_MODE_INT, src->ir_mode, &src->ob_error);
  //check_error(src);

  //ob_device_set_int_property(src->ob_device, OB_PROP_BOOT_INTO_RECOVERY_MODE_BOOL, src->recovery_mode, &src->ob_error);
  //check_error(src);

  ob_device_set_int_property(src->ob_device, OB_PROP_TIMER_RESET_SIGNAL_BOOL, src->timer_reset_signal, &src->ob_error);
  check_error(src);

  ob_device_set_int_property(src->ob_device, OB_PROP_TIMER_RESET_ENABLE_BOOL, src->timer_reset_enable, &src->ob_error);
  check_error(src);

  //ob_device_set_int_property(src->ob_device, OB_PROP_USB_POWER_STATE_INT, src->usb_power, &src->ob_error);
  //check_error(src);
}

void debug_device_info(GstObSrc *src)
{
    // Get device information
  ob_device_info *dev_info = ob_device_get_device_info(src->ob_device, &src->ob_error);
  check_error(src);

  // Get the name of the device
  const char *name = ob_device_info_name(dev_info, &src->ob_error);
  check_error(src);
  GST_INFO_OBJECT(src, "device name : %s", name);

  // Get the pid, vid, uid of the device
  int pid = ob_device_info_pid(dev_info, &src->ob_error);
  check_error(src);
  int vid = ob_device_info_vid(dev_info, &src->ob_error);
  check_error(src);
  const char *uid = ob_device_info_uid(dev_info, &src->ob_error);
  check_error(src);
  GST_INFO_OBJECT(src, "device pid : %d vid : %d uid : %s", pid, vid, uid);

  // Get the firmware version number of the device by
  const char *fw_ver = ob_device_info_firmware_version(dev_info, &src->ob_error);
  check_error(src);
  GST_INFO_OBJECT(src, "firmware version : %s", fw_ver);

  // Get the serial number of the device
  const char *sn = ob_device_info_serial_number(dev_info, &src->ob_error);
  check_error(src);
  GST_INFO_OBJECT(src, "serial number : %s", sn);

  // Get the connection type of the device
  const char *connectType = ob_device_info_connection_type(dev_info, &src->ob_error);
  check_error(src);
  GST_INFO_OBJECT(src, "connection Type : %s", connectType);

  GST_INFO_OBJECT(src, "sensor Types : ");
  // Get a list of supported sensors
  ob_sensor_list *sensor_list = ob_device_get_sensor_list(src->ob_device, &src->ob_error);
  check_error(src);

  // Get the number of sensors
  int sensor_count = ob_sensor_list_get_sensor_count(sensor_list, &src->ob_error);
  check_error(src);
  for (int i = 0; i < sensor_count; i++)
  {
    // Get sensor type
    ob_sensor_type sensor_type = ob_sensor_list_get_sensor_type(sensor_list, i, &src->ob_error);
    check_error(src);
    switch(sensor_type) {
      case OB_SENSOR_COLOR:
        GST_INFO_OBJECT(src, "\tColor sensor");
        break;
      case OB_SENSOR_DEPTH:
        GST_INFO_OBJECT(src, "\tDepth sensor");
        break;
      case OB_SENSOR_IR:
        GST_INFO_OBJECT(src, "\tIR sensor");
        break;
      case OB_SENSOR_IR_LEFT:
        GST_INFO_OBJECT(src, "\tIR Left sensor");
        break;
      case OB_SENSOR_IR_RIGHT:
        GST_INFO_OBJECT(src, "\tIR Right sensor");
        break;
      case OB_SENSOR_ACCEL:
        GST_INFO_OBJECT(src, "\tAccel sensor");
        break;
      case OB_SENSOR_GYRO:
        GST_INFO_OBJECT(src, "\tGyro sensor");
        break;
      default:
        break;
      }
  }
}

static gboolean ob_initialize_devices(GstObSrc *src)
{
  GST_DEBUG_OBJECT(src, "Initializing device");
  // extensions directory contains additional dynamic libraries
#ifdef _WIN32
  ob_set_extensions_directory("C:\\OrbbecSDK\\bin\\extensions", &src->ob_error);
#elif __linux__
  ob_set_extensions_directory("/opt/OrbbecSDK/lib/extensions", &src->ob_error);
#else
  GST_ERROR_OBJECT(src, "OS not supported!");
#endif

  check_error(src);

  ob_context *context = ob_create_context(&src->ob_error);
  check_error(src);

  ob_set_uvc_backend_type(context, OB_UVC_BACKEND_TYPE_AUTO, &src->ob_error);
  check_error(src);

  ob_enable_device_clock_sync(context, CLOCK_SYNC_INTERVAL, &src->ob_error);
  check_error(src);

  ob_free_idle_memory(context,  &src->ob_error);
  check_error(src);

  ob_device_list *dev_list = ob_query_device_list(context, &src->ob_error);
  check_error(src);

  uint32_t device_count = ob_device_list_device_count(dev_list, &src->ob_error);
  check_error(src);

  GST_INFO_OBJECT(src, "toal devices : %d", device_count);

  if (device_count == 0) {
    GST_ERROR_OBJECT(src, "No ORBBEC device is detected!");
    return FALSE;
  }

  const char *sn = ob_device_list_get_device_serial_number(dev_list, src->device_index, &src->ob_error);
  check_error(src);

  memcpy(src->serial_number, sn, strlen(sn));

  GST_INFO_OBJECT(src, "device serial number : %s", src->serial_number);

  src->ob_device = ob_device_list_get_device_by_serial_number(dev_list, sn, &src->ob_error);
  check_error(src);

  // Print device information
  debug_device_info(src);

  src->ob_pipeline  = ob_create_pipeline_with_device((ob_device *)src->ob_device, &src->ob_error);
  check_error(src);

  // Create config to configure the resolution, frame rate, and format of the color stream
  src->ob_config = ob_create_config(&src->ob_error);
  check_error(src);

  // Configure the depth stream
  src->ob_depth_profile = NULL;
  src->ob_depth_profiles = ob_pipeline_get_stream_profile_list(src->ob_pipeline, OB_SENSOR_DEPTH, &src->ob_error);
  check_error(src);

  // Find the corresponding profile according to the specified format, first look for the y16 format
  src->ob_depth_profile = ob_stream_profile_list_get_video_stream_profile(src->ob_depth_profiles,
    DEPTH_WIDTH[src->depth_mode], DEPTH_HEIGHT[src->depth_mode], OB_FORMAT_Y16, FPS[src->camera_fps], &src->ob_error);
  check_error(src);
  // If the specified format is not found, search for the default profile to open the stream
  if (src->ob_error) {
    src->ob_depth_profile = ob_stream_profile_list_get_profile(src->ob_depth_profiles, OB_PROFILE_DEFAULT, &src->ob_error);
    ob_delete_error(src->ob_error);
    src->ob_error = NULL;
  }

  // Enable stream
  ob_config_enable_video_stream(src->ob_config, OB_STREAM_DEPTH, DEPTH_WIDTH[src->depth_mode], DEPTH_HEIGHT[src->depth_mode],
    FPS[src->camera_fps], OB_FORMAT_Y16, &src->ob_error);
  check_error(src);

  // Configure the color stream
  src->ob_color_profile = NULL;
  src->ob_color_profiles = ob_pipeline_get_stream_profile_list(src->ob_pipeline, OB_SENSOR_COLOR, &src->ob_error);
  check_error(src);


  // Find the corresponding Profile according to the specified format
  src->ob_color_profile = ob_stream_profile_list_get_video_stream_profile(src->ob_color_profiles, COLOR_WIDTH[src->color_resolution],
    COLOR_HEIGHT[src->color_resolution], COLOR_FORMAT[src->color_format], FPS[src->camera_fps], &src->ob_error);
  check_error(src);
  // If the specified format is not found, search for the default Profile to open the stream
  if (src->ob_error) {
    src->ob_color_profile = ob_stream_profile_list_get_profile(src->ob_color_profiles, OB_PROFILE_DEFAULT, &src->ob_error);
    ob_delete_error(src->ob_error);
    src->ob_error = NULL;
  }

  // Enable stream
  ob_config_enable_video_stream(src->ob_config, OB_STREAM_COLOR, COLOR_WIDTH[src->color_resolution],
    COLOR_HEIGHT[src->color_resolution], FPS[src->camera_fps], COLOR_FORMAT[src->color_format], &src->ob_error);
  check_error(src);

  // Config depth align to color or color align to depth.
  src->align_filter = ob_create_filter("Align", &src->ob_error);
  check_error(src);

  // Get Device through Pipeline
  src->ob_device = ob_pipeline_get_device(src->ob_pipeline, &src->ob_error);
  check_error(src);

  // Set sync mode, depth delay and subordinate delay
  set_device_sync_config(src);

  // Start the pipeline with config
  ob_pipeline_start_with_config(src->ob_pipeline, src->ob_config, &src->ob_error);
  check_error(src);

  uint32_t width = ob_video_stream_profile_width(src->ob_color_profile, &src->ob_error);
  check_error(src);
  uint32_t height = ob_video_stream_profile_height(src->ob_color_profile, &src->ob_error);
  check_error(src);

  GST_INFO_OBJECT(src, "color frame width  : %d", width);
  GST_INFO_OBJECT(src, "color frame height : %d", height);

  width = ob_video_stream_profile_width(src->ob_depth_profile, &src->ob_error);
  check_error(src);
  height = ob_video_stream_profile_height(src->ob_depth_profile, &src->ob_error);
  check_error(src);

  GST_INFO_OBJECT(src, "depth frame width  : %d", width);
  GST_INFO_OBJECT(src, "depth frame height : %d", height);

  set_device_properties(src);

  return TRUE;
}

char* frame_type_to_string(const OBFrameType frameType)
{
    if (frameType == OB_FRAME_COLOR)
      return "OB_FRAME_COLOR";
    else if (frameType == OB_FRAME_IR)
      return "OB_FRAME_IR";
    else if (frameType == OB_FRAME_IR_LEFT)
      return "OB_FRAME_IR_LEFT";
    else if (frameType == OB_FRAME_IR_RIGHT)
      return "OB_FRAME_IR_RIGHT";
    else if (frameType == OB_FRAME_DEPTH)
      return "OB_FRAME_DEPTH";
    else if (frameType == OB_FRAME_ACCEL)
      return "OB_FRAME_ACCEL";
    else if (frameType == OB_FRAME_GYRO)
      return "OB_FRAME_GYRO";
    else
      return "";
}

void debug_depth_frame_info(GstObSrc *src, ob_frame *frame)
{
    ob_frame_type type  = ob_frame_get_type(frame, &src->ob_error);
    check_error(src);
    uint32_t index = ob_frame_index(frame, &src->ob_error);
    check_error(src);
    uint32_t width = ob_video_frame_width(frame, &src->ob_error);
    check_error(src);
    uint32_t height = ob_video_frame_height(frame, &src->ob_error);
    check_error(src);
    ob_format format = ob_frame_format(frame, &src->ob_error);
    check_error(src);
    uint64_t timestampUs = ob_frame_time_stamp_us(frame, &src->ob_error);
    check_error(src);
    float scale = ob_depth_frame_get_value_scale(frame, &src->ob_error);
    check_error(src);
    uint16_t *data = (uint16_t *)ob_frame_data(frame, &src->ob_error);
    check_error(src);
    uint16_t pixelValue = *(data + width * height / 2 + width / 2);

    GST_INFO_OBJECT(src, "Frame type: %s, Index: %d, Width: %d, Height: %d, Format: %d, Timestamp: %lu, centerDepth:%02fmm",
            frame_type_to_string(type), index, width, height, format, timestampUs, (float)pixelValue * scale);
}

void debug_color_frame_info(GstObSrc *src, ob_frame *frame)
{
    ob_frame_type type  = ob_frame_get_type(frame, &src->ob_error);
    check_error(src);
    uint32_t index = ob_frame_index(frame, &src->ob_error);
    check_error(src);
    uint32_t width = ob_video_frame_width(frame, &src->ob_error);
    check_error(src);
    uint32_t height = ob_video_frame_height(frame, &src->ob_error);
    check_error(src);
    ob_format format = ob_frame_format(frame, &src->ob_error);
    check_error(src);
    uint64_t timestampUs = ob_frame_time_stamp_us(frame, &src->ob_error);
    check_error(src);

    GST_INFO_OBJECT(src, "Frame type: %s, Index: %d, Width: %d, Height: %d, Format: %d, Timestamp: %lu",
            frame_type_to_string(type), index, width, height, format, timestampUs);
}

static GstFlowReturn ob_read_gstbuffer(GstObSrc *src, GstBuffer *buf)
{
  GST_DEBUG_OBJECT(src, "read buffer");

  src->ob_frameset = NULL;
  src->depth_frame  = NULL;
  src->color_frame = NULL;
  src->new_frame_set = NULL;
  src->new_depth_frame = NULL;
  src->new_color_frame = NULL;

  // Wait for up to FRAMESET_TIMEOUT_IN_MS for a frameset in blocking mode.
  src->ob_frameset = ob_pipeline_wait_for_frameset(src->ob_pipeline, FRAMESET_TIMEOUT_IN_MS, &src->ob_error);
  check_error(src);

  if (src->ob_frameset == NULL) {
    GST_ERROR_OBJECT(src, "invalid framset!");
    return GST_FLOW_ERROR;
  }

  src->depth_frame = ob_frameset_depth_frame(src->ob_frameset, &src->ob_error);
  check_error(src);

  src->color_frame = ob_frameset_color_frame(src->ob_frameset, &src->ob_error);
  check_error(src);

  if (src->depth_frame != NULL && src->color_frame != NULL) {
    debug_depth_frame_info(src, src->depth_frame);
    debug_color_frame_info(src, src->color_frame);

    src->new_frame_set = ob_filter_process(src->align_filter, src->ob_frameset, &src->ob_error);
    check_error(src);

    src->new_depth_frame = ob_frameset_depth_frame(src->new_frame_set, &src->ob_error);
    check_error(src);

    src->new_color_frame = ob_frameset_color_frame(src->new_frame_set, &src->ob_error);
    check_error(src);

    ob_delete_frame(src->depth_frame, &src->ob_error);
    check_error(src);

    ob_delete_frame(src->color_frame, &src->ob_error);
    check_error(src);

    src->depth_frame = src->new_depth_frame;
    src->color_frame = src->new_color_frame;

    uint8_t *color_data = (uint8_t *)ob_frame_data(src->color_frame, &src->ob_error);
    check_error(src);

    uint32_t color_data_size = ob_frame_data_size(src->color_frame, &src->ob_error);
    check_error(src);

    GST_INFO_OBJECT(src, "color data size per frame %d", color_data_size);

    uint8_t *depth_data = (uint8_t *)ob_frame_data(src->depth_frame, &src->ob_error);
    check_error(src);

    uint32_t depth_data_size = ob_frame_data_size(src->depth_frame, &src->ob_error);
    check_error(src);

    GST_INFO_OBJECT(src, "depth data size per frame %d", depth_data_size);

    GstVideoFrame vframe;
    gst_video_frame_map(&vframe, &src->info, buf, GST_MAP_WRITE);

    guint8 *pData = (guint8 *)GST_VIDEO_FRAME_PLANE_DATA(&vframe, 0);

    memcpy(pData, color_data, color_data_size);
    memcpy(pData + color_data_size, depth_data, depth_data_size);

    gst_video_frame_unmap(&vframe);

    ob_delete_frame(src->depth_frame, &src->ob_error);
    check_error(src);

    ob_delete_frame(src->color_frame, &src->ob_error);
    check_error(src);

    ob_delete_frame(src->new_frame_set, &src->ob_error);
    check_error(src);
  }
  else {
    if (src->depth_frame) {
      ob_delete_frame(src->depth_frame, &src->ob_error);
      check_error(src);
      GST_WARNING_OBJECT(src, "depth frame dropped from %s device", src->serial_number);
    }

    if(src->color_frame) {
      ob_delete_frame(src->color_frame, &src->ob_error);
      check_error(src);
      GST_WARNING_OBJECT(src, "color frame dropped from %s device", src->serial_number);
     }

    GST_BUFFER_PTS(buf) = 0;
  }

  ob_delete_frame(src->ob_frameset, &src->ob_error);
  check_error(src);

  return GST_FLOW_OK;
}