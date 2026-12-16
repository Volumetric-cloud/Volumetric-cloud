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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "gstk4asrc.h"

#define SAMPLE_READ_WAIT_TIMEOUT 2000 /* 2000ms */

GST_DEBUG_CATEGORY_STATIC(k4asrc_debug);
#define GST_CAT_DEFAULT k4asrc_debug
static GstStaticPadTemplate srctemplate = GST_STATIC_PAD_TEMPLATE(
  "src", GST_PAD_SRC, GST_PAD_ALWAYS, GST_STATIC_CAPS(GST_VIDEO_CAPS_MAKE("{ARGB64, Y444_16LE}")));

enum
{
  PROP_0,
  PROP_DEVICE_INDEX,
  PROP_SERIAL_NUMBER,
  PROP_SYNCHRONIZED_IMAGES_ONLY,
  PROP_WIRED_SYNC_MODE,
  PROP_COLOR_RESOLUTION,
  PROP_COLOR_FORMAT,
  PROP_DEPTH_MODE,
  PROP_MAPPING_MODE,
  PROP_INTRINSIC_FILEPATH,
  PROP_CAMERA_FPS,
  PROP_DEPTH_DELAY_OFF_COLOR_USEC,
  PROP_SUBORDINATE_DELAY_OFF_MASTER_USEC,
  PROP_COLOR_CONTROL_MODE,
  PROP_EXPOSURE_TIME,
  PROP_BRIGHTNESS,
  PROP_WHITE_BALANCE,
  PROP_SATURATION,
  PROP_BODY_MAP
};

/* K4A Wired Sync Mode */
#define DEFAULT_WIRED_SYNC_MODE K4A_WIRED_SYNC_MODE_STANDALONE
#define GST_TYPE_K4A_SRC_WIRED_SYNC_MODE (gst_k4a_src_wired_sync_mode_get_type())
static GType gst_k4a_src_wired_sync_mode_get_type(void)
{
  static GType etype = 0;
  if(etype == 0)
  {
    static const GEnumValue values[] = {
      {K4A_WIRED_SYNC_MODE_STANDALONE, "Neither Sync In or Sync Out connections are used.",
       "standalone"},
      {K4A_WIRED_SYNC_MODE_MASTER,
       "The Sync Out jack is enabled and synchronization data it driven out the connected wire. "
       "While in master mode the color camera must be enabled as part of the multi device sync "
       "signalling logic. Even if the color image is not needed, the color camera must be running.",
       "master"},
      {K4A_WIRED_SYNC_MODE_SUBORDINATE,
       "The Sync In jack is used for synchronization and Sync Out is driven for the next device in "
       "the chain. Sync Out is a mirror of Sync In for this mode.",
       "slave"},
      {0, NULL, NULL},
    };
    etype = g_enum_register_static("k4a_wired_sync_mode_t", values);
  }
  return etype;
}

/* K4A Color Resolution */
#define DEFAULT_COLOR_RESOLUTION K4A_COLOR_RESOLUTION_720P
#define GST_TYPE_K4A_SRC_COLOR_RESOLUTION (gst_k4a_src_color_resolution_get_type())
static GType gst_k4a_src_color_resolution_get_type(void)
{
  static GType etype = 0;
  if(etype == 0)
  {
    static const GEnumValue values[] = {
      {K4A_COLOR_RESOLUTION_OFF, "Color camera will be turned off with this setting.", "off"},
      {K4A_COLOR_RESOLUTION_720P, "1280 * 720 16:9", "720p"},
      {K4A_COLOR_RESOLUTION_1080P, "1920 * 1080 16:9", "1080p"},
      {K4A_COLOR_RESOLUTION_1440P, "2560 * 1440 16:9", "1440p"},
      {K4A_COLOR_RESOLUTION_1536P, "2048 * 1536 4:3", "1536p"},
      {K4A_COLOR_RESOLUTION_2160P, "3840 * 2160 16:9", "2160p"},
      {K4A_COLOR_RESOLUTION_3072P, "4096 * 3072 4:3", "3072p"},
      {0, NULL, NULL},
    };
    etype = g_enum_register_static("k4a_color_resolution_t", values);
  }
  return etype;
}

/* K4A Color Format */
#define DEFAULT_COLOR_FORMAT K4A_IMAGE_FORMAT_COLOR_BGRA32
#define GST_TYPE_K4A_SRC_COLOR_FORMAT (gst_k4a_src_color_format_get_type())
static GType gst_k4a_src_color_format_get_type(void)
{
  static GType etype = 0;
  if(etype == 0)
  {
    static const GEnumValue values[] = {
      {K4A_IMAGE_FORMAT_COLOR_MJPG, "", "MJPEG"},  {K4A_IMAGE_FORMAT_COLOR_NV12, "", "NV12"},
      {K4A_IMAGE_FORMAT_COLOR_YUY2, "", "YUY2"},   {K4A_IMAGE_FORMAT_COLOR_BGRA32, "", "BGRA32"},
      {K4A_IMAGE_FORMAT_DEPTH16, "don't use", ""}, {K4A_IMAGE_FORMAT_IR16, "don't use", ""},
      {K4A_IMAGE_FORMAT_CUSTOM8, "don't use", ""}, {K4A_IMAGE_FORMAT_CUSTOM16, "don't use", ""},
      {K4A_IMAGE_FORMAT_CUSTOM, "don't use", ""},  {0, NULL, NULL},
    };
    etype = g_enum_register_static("k4a_image_format_t", values);
  }
  return etype;
}

/* K4A Camera Frame Rate */
#define DEFAULT_CAMERA_FPS K4A_FRAMES_PER_SECOND_30
#define GST_TYPE_K4A_SRC_CAMERA_FPS (gst_k4a_src_camera_fps_get_type())
static GType gst_k4a_src_camera_fps_get_type(void)
{
  static GType etype = 0;
  if(etype == 0)
  {
    static const GEnumValue values[] = {
      {K4A_FRAMES_PER_SECOND_5, "", "5 fps"},
      {K4A_FRAMES_PER_SECOND_15, "", "15 fps"},
      {K4A_FRAMES_PER_SECOND_30, "", "30 fps"},
      {0, NULL, NULL},
    };
    etype = g_enum_register_static("k4a_fps_t", values);
  }
  return etype;
}

/* K4A Depth Mode */
#define DEFAULT_DEPTH_MODE K4A_DEPTH_MODE_NFOV_UNBINNED
#define GST_TYPE_K4A_SRC_DEPTH_MODE (gst_k4a_src_depth_mode_get_type())
static GType gst_k4a_src_depth_mode_get_type(void)
{
  static GType etype = 0;
  if(etype == 0)
  {
    static const GEnumValue values[] = {
      {K4A_DEPTH_MODE_OFF, "Depth sensor will be turned off with this setting.", "OFF"},
      {K4A_DEPTH_MODE_NFOV_2X2BINNED,
       "Depth captured at 320x288.Passive IR is also captured at 320x288.", "NFOV_2X2BINNED"},
      {K4A_DEPTH_MODE_NFOV_UNBINNED,
       "Depth captured at 640x576. Passive IR is also captured at 640x576.", "NFOV_UNBINNED"},
      {K4A_DEPTH_MODE_WFOV_2X2BINNED,
       "Depth captured at 512x512. Passive IR is also captured at 512x512.", "WFOV_2X2BINNED"},
      {K4A_DEPTH_MODE_WFOV_UNBINNED,
       "Depth captured at 1024x1024. Passive IR is also captured at 1024x1024.", "WFOV_UNBINNED"},
      {K4A_DEPTH_MODE_PASSIVE_IR, "Passive IR only, captured at 1024x1024.", "PASSIVE_IR"},
      {0, NULL, NULL},
    };
    etype = g_enum_register_static("k4a_depth_mode_t", values);
  }
  return etype;
}

/* K4A Depth Mode */
#define DEFAULT_COLOR_CONTROL_MODE K4A_COLOR_CONTROL_MODE_AUTO
#define GST_TYPE_K4A_SRC_COLOR_CONTROL_MODE (gst_k4a_src_color_control_mode_get_type())
static GType gst_k4a_src_color_control_mode_get_type(void)
{
  static GType etype = 0;
  if(etype == 0)
  {
    static const GEnumValue values[] = {
      {K4A_COLOR_CONTROL_MODE_AUTO, "Set the associated k4a_color_control_command_t to auto.",
       "AUTO"},
      {K4A_COLOR_CONTROL_MODE_MANUAL, "Set the associated k4a_color_control_command_t to manual.",
       "MANUAL"},
      {0, NULL, NULL},
    };
    etype = g_enum_register_static("k4a_color_control_command_t", values);
  }
  return etype;
}

/* GObject methods */
static void gst_k4a_src_dispose(GObject *object);
static void gst_k4a_src_finalize(GObject *gobject);
static void gst_k4a_src_set_property(GObject *object, guint prop_id, const GValue *value,
                                     GParamSpec *pspec);
static void gst_k4a_src_get_property(GObject *object, guint prop_id, GValue *value,
                                     GParamSpec *pspec);

/* basesrc methods */
static gboolean gst_k4a_src_start(GstBaseSrc *bsrc);
static gboolean gst_k4a_src_stop(GstBaseSrc *bsrc);
static gboolean gst_k4a_src_set_caps(GstBaseSrc *src, GstCaps *caps);
static GstCaps *gst_k4a_src_get_caps(GstBaseSrc *src, GstCaps *filter);
static gboolean gst_k4asrc_decide_allocation(GstBaseSrc *bsrc, GstQuery *query);

/* element methods */
static GstStateChangeReturn gst_k4a_src_change_state(GstElement *element,
                                                     GstStateChange transition);

/* pushsrc method */
static GstFlowReturn gst_k4asrc_fill(GstPushSrc *src, GstBuffer *buf);

/* K4A interaction methods */
// static gboolean k4a_initialise_library ();
static gboolean k4a_initialise_devices(GstK4ASrc *src);
static GstFlowReturn k4a_read_gstbuffer(GstK4ASrc *src, GstBuffer *buf);

#define parent_class gst_k4a_src_parent_class
G_DEFINE_TYPE(GstK4ASrc, gst_k4a_src, GST_TYPE_PUSH_SRC);

static void gst_k4a_src_class_init(GstK4ASrcClass *klass)
{
  GObjectClass *gobject_class;
  GstPushSrcClass *pushsrc_class;
  GstBaseSrcClass *basesrc_class;
  GstElementClass *element_class = GST_ELEMENT_CLASS(klass);

  gobject_class = (GObjectClass *)klass;
  basesrc_class = (GstBaseSrcClass *)klass;
  pushsrc_class = (GstPushSrcClass *)klass;

  gobject_class->dispose      = gst_k4a_src_dispose;
  gobject_class->finalize     = gst_k4a_src_finalize;
  gobject_class->set_property = gst_k4a_src_set_property;
  gobject_class->get_property = gst_k4a_src_get_property;

  g_object_class_install_property(
    gobject_class, PROP_DEVICE_INDEX,
    g_param_spec_int(
      "device-index", "Device Index", "Index of a device.", 0, 8, 0,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_SERIAL_NUMBER,
    g_param_spec_string(
      "serial-number", "Serial Number", "Serial number of a device.", "0",
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_WIRED_SYNC_MODE,
    g_param_spec_enum(
      "sync-mode", "Synchronization mode.",
      "Synchronization mode when connecting two or more devices together.",
      GST_TYPE_K4A_SRC_WIRED_SYNC_MODE, DEFAULT_WIRED_SYNC_MODE,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_COLOR_RESOLUTION,
    g_param_spec_enum(
      "color-resolution", "Color sensor resolution",
      "Color sensor resolution coresonding to k4a_color_resolution_t enum value",
      GST_TYPE_K4A_SRC_COLOR_RESOLUTION, DEFAULT_COLOR_RESOLUTION,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_COLOR_FORMAT,
    g_param_spec_enum(
      "color-format", "Color format.",
      "The image format indicates how the k4a_image_t buffer data is interpreted.",
      GST_TYPE_K4A_SRC_COLOR_FORMAT, DEFAULT_COLOR_FORMAT,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_CAMERA_FPS,
    g_param_spec_enum(
      "camera-fps", "", "Color and depth sensor frame rate.", GST_TYPE_K4A_SRC_CAMERA_FPS,
      DEFAULT_CAMERA_FPS,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_DEPTH_MODE,
    g_param_spec_enum(
      "depth-mode", "Depth sensor cature mode",
      "Depth sensor cature mode coresonding to k4a_depth_mode_t enum value",
      GST_TYPE_K4A_SRC_DEPTH_MODE, DEFAULT_DEPTH_MODE,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  // TODO it could be done as enum value
  g_object_class_install_property(
    gobject_class, PROP_MAPPING_MODE,
    g_param_spec_int(
      "mapping-mode", "Mapping mode", "0 - mapping depth to color, 1 mapping color to depth", 0, 1,
      0, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_INTRINSIC_FILEPATH,
    g_param_spec_string(
      "intrinsic-filepath", "Intrinisc filepath",
      "Filepath to store the intrinisc parameters of the camera.", NULL,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_SYNCHRONIZED_IMAGES_ONLY,
    g_param_spec_boolean(
      "synchronized-images-only",
      "Only produce k4a_capture_t objects if they contain synchronized color and depth images.",
      "If set to true, k4a_capture_t objects will only be produced with both color and depth "
      "images. If set to false, k4a_capture_t objects may be produced only a single image when the "
      "corresponding image is dropped.",
      true, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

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
    gobject_class, PROP_COLOR_CONTROL_MODE,
    g_param_spec_enum(
      "color-control-mode", "Color sensor control mode.",
      "Color sensor control mode coresonding to k4a_color_control_mode_t enum value",
      GST_TYPE_K4A_SRC_COLOR_CONTROL_MODE, DEFAULT_COLOR_CONTROL_MODE,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_EXPOSURE_TIME,
    g_param_spec_int(
      "exposure-time", "Exposure time is measured in microseconds.",
      "The Azure Kinect supports a limited number of fixed expsore settings. When setting this, "
      "expect the exposure to be rounded up to the nearest setting. Exceptions are 1) The last "
      "value in the table is the upper limit, so a value larger than this will be overridden to "
      "the largest entry in the table. 2) The exposure time cannot be larger than the equivelent "
      "FPS. So expect 100ms exposure time to be reduced to 30ms or 33.33ms when the camera is "
      "started. The most recent copy of the table 'device_exposure_mapping' is in "
      "https://github.com/microsoft/Azure-Kinect-Sensor-SDK/blob/develop/src/color/color_priv.h",
      1, INT_MAX, 10000,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));
  
  g_object_class_install_property(
    gobject_class, PROP_BRIGHTNESS,
    g_param_spec_int(
      "brightness", "Brightness setting.",
      "The valid range is 0 to 255. The default value is 128.",
      0, 255, 128,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_WHITE_BALANCE,
    g_param_spec_int(
      "white-balance", "White balance setting", "The unit is degrees Kelvin. The setting must be set to a value evenly divisible by 10 degrees.",
      0, INT32_MAX, 4500, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));
  
  g_object_class_install_property(
    gobject_class, PROP_SATURATION,
    g_param_spec_int(
      "saturation", "Saturation setting.", "Saturation setting",
      0, INT32_MAX, 0, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_BODY_MAP,
    g_param_spec_int(
      "body-map", "Body segmentation", "0 - body segmentation extration off, 1 - body segmentation extration on", 0, 1,
      0, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  basesrc_class->start             = GST_DEBUG_FUNCPTR(gst_k4a_src_start);
  basesrc_class->stop              = GST_DEBUG_FUNCPTR(gst_k4a_src_stop);
  basesrc_class->get_caps          = GST_DEBUG_FUNCPTR(gst_k4a_src_get_caps);
  basesrc_class->set_caps          = GST_DEBUG_FUNCPTR(gst_k4a_src_set_caps);
  basesrc_class->decide_allocation = GST_DEBUG_FUNCPTR(gst_k4asrc_decide_allocation);

  gst_element_class_add_static_pad_template(element_class, &srctemplate);

  gst_element_class_set_static_metadata(element_class, "Kinect for Azure camera source element", "Source/Video",
                                        "Extract frames from K4A device (Azure Kinect). ",
                                        "Lukasz Kondrad <lukasz.kondrad@nokia.com>");

  element_class->change_state = gst_k4a_src_change_state;

  pushsrc_class->fill = GST_DEBUG_FUNCPTR(gst_k4asrc_fill);

  GST_DEBUG_CATEGORY_INIT(k4asrc_debug, "k4asrc", 0, "K4A Device Source");
}

static void gst_k4a_src_init(GstK4ASrc *k4asrc)
{
  gst_base_src_set_live(GST_BASE_SRC(k4asrc), TRUE);
  gst_base_src_set_format(GST_BASE_SRC(k4asrc), GST_FORMAT_TIME);

  k4asrc->device              = NULL;
  k4asrc->k4a_timestamp_start = GST_CLOCK_TIME_NONE;
  k4asrc->transformation      = NULL;
}

static void gst_k4a_src_dispose(GObject *object)
{
  GstK4ASrc *k4asrc = GST_K4A_SRC(object);

  if(k4asrc->gst_caps) gst_caps_unref(k4asrc->gst_caps);

  G_OBJECT_CLASS(parent_class)->dispose(object);
}

static void gst_k4a_src_finalize(GObject *gobject)
{
  GstK4ASrc *k4asrc = GST_K4A_SRC(gobject);

  if(k4asrc->serial_number)
  {
    g_free(k4asrc->serial_number);
    k4asrc->serial_number = "0";
  }

  if(k4asrc->gst_caps)
  {
    gst_caps_unref(k4asrc->gst_caps);
    k4asrc->gst_caps = NULL;
  }

  if(k4asrc->device)
  {
    k4a_device_close(k4asrc->device);
    k4asrc->device = NULL;
  }

  if(k4asrc->transformation != NULL)
  {
    k4a_transformation_destroy(k4asrc->transformation);
    k4asrc->transformation = NULL;
  }

/*
  if (k4asrc->tracker != NULL)
  {
    k4abt_tracker_shutdown(k4asrc->tracker);
    k4abt_tracker_destroy(k4asrc->tracker);
    k4asrc->tracker = NULL;
  }
*/

  G_OBJECT_CLASS(parent_class)->finalize(gobject);
}

static void gst_k4a_src_set_property(GObject *object, guint prop_id, const GValue *value,
                                     GParamSpec *pspec)
{
  GstK4ASrc *k4asrc = GST_K4A_SRC(object);

  GST_OBJECT_LOCK(k4asrc);
  switch(prop_id)
  {
  case PROP_DEVICE_INDEX:
    k4asrc->device_index = g_value_get_int(value);
    break;
  case PROP_SERIAL_NUMBER:
    if(!g_value_get_string(value))
    {
      GST_WARNING("Serial number property cannot be NULL");
      break;
    }

    if(k4asrc->serial_number != NULL)
    {
      g_free(k4asrc->serial_number);
      k4asrc->serial_number = NULL;
    }

    k4asrc->serial_number = g_value_dup_string(value);

    break;
  case PROP_WIRED_SYNC_MODE:
    k4asrc->wired_sync_mode = g_value_get_enum(value);
    break;
  case PROP_COLOR_RESOLUTION:
    k4asrc->color_resolution = g_value_get_enum(value);
    break;
  case PROP_COLOR_FORMAT:
    k4asrc->color_format = g_value_get_enum(value);
    break;
  case PROP_CAMERA_FPS:
    k4asrc->camera_fps = g_value_get_enum(value);
    break;
  case PROP_DEPTH_MODE:
    k4asrc->depth_mode = g_value_get_enum(value);
    break;
  case PROP_MAPPING_MODE:
    k4asrc->mapping_mode = g_value_get_int(value);
    break;
  case PROP_INTRINSIC_FILEPATH:
    if(k4asrc->intrinsic_filepath != NULL)
    {
      g_free(k4asrc->intrinsic_filepath);
      k4asrc->intrinsic_filepath = NULL;
    }
    k4asrc->intrinsic_filepath = g_value_dup_string(value);
    break;
  case PROP_SYNCHRONIZED_IMAGES_ONLY:
    k4asrc->synchronized_images_only = g_value_get_boolean(value);
    break;
  case PROP_DEPTH_DELAY_OFF_COLOR_USEC:
    k4asrc->depth_delay_off_color_usec = g_value_get_int(value);
    break;
  case PROP_SUBORDINATE_DELAY_OFF_MASTER_USEC:
    k4asrc->subordinate_delay_off_master_usec = g_value_get_int(value);
    break;
  case PROP_COLOR_CONTROL_MODE:
    k4asrc->color_control_mode = g_value_get_enum(value);
    break;
  case PROP_EXPOSURE_TIME:
    k4asrc->exposure_time_ms = g_value_get_int(value);
    break;
  case PROP_BRIGHTNESS:
    k4asrc->brightness = g_value_get_int(value);
    break;
  case PROP_WHITE_BALANCE:
    k4asrc->white_balance_kelvins = g_value_get_int(value);
    break;
  case PROP_SATURATION:
    k4asrc->saturation = g_value_get_int(value);
    break;
  case PROP_BODY_MAP:
    k4asrc->body_map = g_value_get_int(value);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
    break;
  }

  GST_OBJECT_UNLOCK(k4asrc);
}

static void gst_k4a_src_get_property(GObject *object, guint prop_id, GValue *value,
                                     GParamSpec *pspec)
{
  GstK4ASrc *k4asrc = GST_K4A_SRC(object);

  GST_OBJECT_LOCK(k4asrc);
  switch(prop_id)
  {
  case PROP_DEVICE_INDEX:
    g_value_set_int(value, k4asrc->device_index);
    break;
  case PROP_SERIAL_NUMBER:
    g_value_set_string(value, k4asrc->serial_number);
    break;
  case PROP_WIRED_SYNC_MODE:
    g_value_set_enum(value, k4asrc->wired_sync_mode);
    break;
  case PROP_COLOR_RESOLUTION:
    g_value_set_enum(value, k4asrc->color_resolution);
    break;
  case PROP_COLOR_FORMAT:
    g_value_set_enum(value, k4asrc->color_format);
    break;
  case PROP_CAMERA_FPS:
    g_value_set_enum(value, k4asrc->camera_fps);
    break;
  case PROP_DEPTH_MODE:
    g_value_set_enum(value, k4asrc->depth_mode);
    break;
  case PROP_MAPPING_MODE:
    g_value_set_int(value, k4asrc->mapping_mode);
    break;
  case PROP_INTRINSIC_FILEPATH:
    g_value_set_string(value, k4asrc->intrinsic_filepath);
    break;
  case PROP_SYNCHRONIZED_IMAGES_ONLY:
    g_value_set_boolean(value, k4asrc->synchronized_images_only);
    break;
  case PROP_DEPTH_DELAY_OFF_COLOR_USEC:
    g_value_set_int(value, k4asrc->depth_delay_off_color_usec);
    break;
  case PROP_SUBORDINATE_DELAY_OFF_MASTER_USEC:
    g_value_set_int(value, k4asrc->subordinate_delay_off_master_usec);
    break;
  case PROP_COLOR_CONTROL_MODE:
    g_value_set_enum(value, k4asrc->color_control_mode);
    break;
  case PROP_EXPOSURE_TIME:
    g_value_set_int(value, k4asrc->exposure_time_ms);
    break;
  case PROP_BRIGHTNESS:
    g_value_set_int(value, k4asrc->brightness);
    break;
  case PROP_WHITE_BALANCE:
    g_value_set_int(value, k4asrc->white_balance_kelvins);
    break;
  case PROP_SATURATION:
    g_value_set_int(value, k4asrc->saturation);
    break;
  case PROP_BODY_MAP:
    g_value_set_int(value, k4asrc->body_map);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
    break;
  }
  GST_OBJECT_UNLOCK(k4asrc);
}

/* Interesting info from gstv4l2src.c:
 * "start and stop are not symmetric -- start will open the device, but not
 * start capture. it's setcaps that will start capture, which is called via
 * basesrc's negotiate method. stop will both stop capture and close t device."
 */
static gboolean gst_k4a_src_start(GstBaseSrc *bsrc)
{
  // TODO should I copy here the opening device?
  GstK4ASrc *k4asrc = GST_K4A_SRC (bsrc);

  // This plugin needs to inform about it's own "device-index" property to downstream plugin (patch-gen)
  GstStructure *s = gst_structure_new("k4asrc", "device-index", G_TYPE_INT, k4asrc->device_index, NULL);
  GstEvent *e     = gst_event_new_custom(GST_EVENT_CUSTOM_DOWNSTREAM, s);
  printf("camera index : %d\n", k4asrc->device_index);

  return gst_pad_push_event(bsrc->srcpad, e);
}

static gboolean gst_k4a_src_stop(GstBaseSrc *bsrc)
{
  // TODO I am closing in finalize or should I here ?
  // GstK4ASrc *src = GST_K4A_SRC (bsrc);
  return TRUE;
}

static GstCaps *gst_k4a_src_get_caps(GstBaseSrc *src, GstCaps *filter)
{
  GstK4ASrc *k4asrc;
  GstCaps *caps;
  GstVideoInfo info;
  GstVideoFormat format;

  k4asrc = GST_K4A_SRC(src);

  GST_OBJECT_LOCK(k4asrc);
  if(k4asrc->gst_caps) goto out;

  // The format does not matter as long we have enough space to put
  // color and depth. The k4ademux plugin will take the data and split
  // to appropriate formats
  // This needs only 6 bytes per pixel whereas GST_VIDEO_FORMAT_ARGB64 8 bytes
  if(k4asrc->body_map) // Body map needs more data in the video frame
  {
    format = GST_VIDEO_FORMAT_ARGB64;
  }
  else
  {
    format = GST_VIDEO_FORMAT_Y444_16LE;
  }

  gint width  = 1920;
  gint height = 1080;

  if(!k4asrc->mapping_mode)
  {
    // mapping to color, enum from k4a_color_resolution_t
    switch(k4asrc->color_resolution)
    {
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
      width  = 2048;
      height = 1536;
      break;
    case 5:
      width  = 3840;
      height = 2160;
      break;
    case 6:
      width  = 4096;
      height = 3072;
      break;
    }
  }
  else
  {
    // maping to depth, enum from k4a_depth_mode_t
    switch(k4asrc->depth_mode)
    {
    case 1:
      width  = 320;
      height = 288;
      break;
    case 2:
      width  = 640;
      height = 576;
      break;
    case 3:
      width  = 512;
      height = 512;
      break;
    case 4:
      width  = 1024;
      height = 1024;
      break;
    case 5:
      width  = 1024;
      height = 1024;
      break;
    }
  }

  gst_video_info_init(&info);

  gst_video_info_set_format(&info, format, width, height);
  info.fps_n = 30;
  info.fps_d = 1;
  caps       = gst_video_info_to_caps(&info);

  GST_INFO_OBJECT(k4asrc, "probed caps: %" GST_PTR_FORMAT, caps);
  k4asrc->gst_caps = caps;

out:
  GST_OBJECT_UNLOCK(k4asrc);

  if(!k4asrc->gst_caps) return gst_pad_get_pad_template_caps(GST_BASE_SRC_PAD(k4asrc));

  return (filter) ? gst_caps_intersect_full(filter, k4asrc->gst_caps, GST_CAPS_INTERSECT_FIRST)
                  : gst_caps_ref(k4asrc->gst_caps);
}

static gboolean gst_k4a_src_set_caps(GstBaseSrc *src, GstCaps *caps)
{
  GstK4ASrc *k4asrc;

  k4asrc = GST_K4A_SRC(src);

  return gst_video_info_from_caps(&k4asrc->info, caps);
}

static GstStateChangeReturn gst_k4a_src_change_state(GstElement *element, GstStateChange transition)
{
  GstStateChangeReturn ret = GST_STATE_CHANGE_FAILURE;
  GstK4ASrc *src           = GST_K4A_SRC(element);

  switch(transition)
  {
  case GST_STATE_CHANGE_NULL_TO_READY:
    /* Action! */
    if(!k4a_initialise_devices(src)) return GST_STATE_CHANGE_FAILURE;
    break;
  case GST_STATE_CHANGE_READY_TO_PAUSED:
    break;
  case GST_STATE_CHANGE_PAUSED_TO_PLAYING:
    break;
  default:
    break;
  }

  ret = GST_ELEMENT_CLASS(parent_class)->change_state(element, transition);
  if(ret == GST_STATE_CHANGE_FAILURE)
  {
    return ret;
  }

  switch(transition)
  {
  case GST_STATE_CHANGE_READY_TO_NULL:
    gst_k4a_src_stop(GST_BASE_SRC(src));
    if(src->gst_caps)
    {
      gst_caps_unref(src->gst_caps);
      src->gst_caps = NULL;
    }
    break;
  case GST_STATE_CHANGE_PLAYING_TO_PAUSED:
    break;
  case GST_STATE_CHANGE_PAUSED_TO_READY:
    src->k4a_timestamp_start = GST_CLOCK_TIME_NONE;
    break;
  default:
    break;
  }

  return ret;
}

static GstFlowReturn gst_k4asrc_fill(GstPushSrc *src, GstBuffer *buf)
{
  GstK4ASrc *k4asrc = GST_K4A_SRC(src);
  return k4a_read_gstbuffer(k4asrc, buf);
}

static gboolean gst_k4asrc_decide_allocation(GstBaseSrc *bsrc, GstQuery *query)
{
  GstBufferPool *pool;
  guint size, min, max;
  gboolean update;
  GstStructure *config;
  GstCaps *caps;
  GstVideoInfo info;

  gst_query_parse_allocation(query, &caps, NULL);
  gst_video_info_from_caps(&info, caps);

  if(gst_query_get_n_allocation_pools(query) > 0)
  {
    gst_query_parse_nth_allocation_pool(query, 0, &pool, &size, &min, &max);
    update = TRUE;
  }
  else
  {
    pool = NULL;
    min = max = 0;
    size      = info.size;
    update    = FALSE;
  }

  GST_DEBUG_OBJECT(
    bsrc, "allocation: size:%u min:%u max:%u pool:%" GST_PTR_FORMAT " caps:%" GST_PTR_FORMAT, size,
    min, max, pool, caps);

  if(!pool) pool = gst_video_buffer_pool_new();

  config = gst_buffer_pool_get_config(pool);
  gst_buffer_pool_config_set_params(config, caps, size, min, max);

  if(gst_query_find_allocation_meta(query, GST_VIDEO_META_API_TYPE, NULL))
  {
    GST_DEBUG_OBJECT(pool, "activate Video Meta");
    gst_buffer_pool_config_add_option(config, GST_BUFFER_POOL_OPTION_VIDEO_META);
  }

  gst_buffer_pool_set_config(pool, config);

  if(update) gst_query_set_nth_allocation_pool(query, 0, pool, size, min, max);
  else
    gst_query_add_allocation_pool(query, pool, size, min, max);

  gst_object_unref(pool);

  return GST_BASE_SRC_CLASS(parent_class)->decide_allocation(bsrc, query);
}

static gboolean k4a_initialise_devices(GstK4ASrc *src)
{
  uint32_t device_count = k4a_device_get_installed_count();

  GST_DEBUG_OBJECT(src, "k4a_initialise_devices ");

  if(device_count == 0)
  {
    GST_ERROR_OBJECT(src, "No K4A devices found");
    return FALSE;
  }

  if(src->serial_number == NULL)
  {
    src->serial_number = "0";
  }

  GST_DEBUG_OBJECT(src, "SERIAL NUMBER %s", src->serial_number);

  src->config                                   = K4A_DEVICE_CONFIG_INIT_DISABLE_ALL;
  src->config.color_format                      = src->color_format;
  src->config.color_resolution                  = src->color_resolution;
  src->config.depth_mode                        = src->depth_mode;
  src->config.camera_fps                        = src->camera_fps;
  src->config.synchronized_images_only          = src->synchronized_images_only;
  src->config.subordinate_delay_off_master_usec = src->subordinate_delay_off_master_usec;
  src->config.wired_sync_mode                   = src->wired_sync_mode;
  src->config.depth_delay_off_color_usec        = src->depth_delay_off_color_usec;

  // TODO: we could just stop in the loop
  GST_LOG_OBJECT(src, "OPENING %d ", src->device_index);
  if(K4A_RESULT_SUCCEEDED != k4a_device_open(src->device_index, &src->device))
  {
    GST_ERROR_OBJECT(src, "K4A device open failed");
    return FALSE;
  }

  // exposure time can be set regardless of the color control mode
  // if(K4A_RESULT_SUCCEEDED != 
  //     k4a_device_set_color_control(src->device, K4A_COLOR_CONTROL_EXPOSURE_TIME_ABSOLUTE,
  //                                 K4A_COLOR_CONTROL_MODE_AUTO, src->exposure_time_ms))
  // {
  //   GST_ERROR_OBJECT(src, "K4A set color controls failed");
  //   return FALSE;
  // }

  if(K4A_RESULT_SUCCEEDED != k4a_device_start_cameras(src->device, &src->config))
  {
    GST_ERROR_OBJECT(src, "Failed to start K4A device");
    return FALSE;
  }

  // TBD: when the brightness, whitebalance and saturation are configured manually
  // The cameras should be first started in auto-calibrations mode. Only after that
  // the manual settings can be set.


  // Brightness, white balance and saturation can be set only with manual color control mode.
  if(src->color_control_mode == K4A_COLOR_CONTROL_MODE_MANUAL)
  {
    if(K4A_RESULT_SUCCEEDED !=
       k4a_device_set_color_control(src->device, K4A_COLOR_CONTROL_EXPOSURE_TIME_ABSOLUTE,
                                    K4A_COLOR_CONTROL_MODE_MANUAL, src->exposure_time_ms))
    {
      GST_ERROR_OBJECT(src, "K4A set color controls failed");
      return FALSE;
    }
      
    if(K4A_RESULT_SUCCEEDED !=
       k4a_device_set_color_control(src->device, K4A_COLOR_CONTROL_BRIGHTNESS,
                                    K4A_COLOR_CONTROL_MODE_MANUAL, src->brightness))
    {
      GST_ERROR_OBJECT(src, "K4A set color brightness controls failed");
      return FALSE;
    }

    if(K4A_RESULT_SUCCEEDED !=
       k4a_device_set_color_control(src->device, K4A_COLOR_CONTROL_WHITEBALANCE,
                                    K4A_COLOR_CONTROL_MODE_MANUAL, src->white_balance_kelvins))
    {
      GST_ERROR_OBJECT(src, "K4A set color white balance controls failed");
      return FALSE;
    }

    if(K4A_RESULT_SUCCEEDED !=
       k4a_device_set_color_control(src->device, K4A_COLOR_CONTROL_SATURATION,
                                    K4A_COLOR_CONTROL_MODE_MANUAL, src->saturation))
    {
      GST_ERROR_OBJECT(src, "K4A set color saturation controls failed");
      return FALSE;
    }
  }
  else
  {
    if(K4A_RESULT_SUCCEEDED !=
       k4a_device_set_color_control(src->device, K4A_COLOR_CONTROL_EXPOSURE_TIME_ABSOLUTE,
                                    K4A_COLOR_CONTROL_MODE_AUTO, 0))
    {
      GST_ERROR_OBJECT(src, "K4A set color controls  to auto failed");
      return FALSE;
    }

    if(K4A_RESULT_SUCCEEDED !=
       k4a_device_set_color_control(src->device, K4A_COLOR_CONTROL_BRIGHTNESS,
                                                            K4A_COLOR_CONTROL_MODE_MANUAL, 128))
    {
      GST_ERROR_OBJECT(src, "K4A set color brightness controls  to default failed");
      return FALSE;
    }

    if(K4A_RESULT_SUCCEEDED !=
       k4a_device_set_color_control(src->device, K4A_COLOR_CONTROL_WHITEBALANCE,
                                                 K4A_COLOR_CONTROL_MODE_MANUAL, 4500))
    {
      GST_ERROR_OBJECT(src, "K4A set color white balance controls to default failed");
      return FALSE;
    }

    if(K4A_RESULT_SUCCEEDED !=
       k4a_device_set_color_control(src->device, K4A_COLOR_CONTROL_SATURATION,
                                                 K4A_COLOR_CONTROL_MODE_MANUAL, 32))
    {
      GST_ERROR_OBJECT(src, "K4A set color saturation controls  to default failed");
      return FALSE;
    }

    if(K4A_RESULT_SUCCEEDED != k4a_device_set_color_control(src->device,
                                                            K4A_COLOR_CONTROL_GAIN,
                                                            K4A_COLOR_CONTROL_MODE_MANUAL, 0))
    {
      GST_ERROR_OBJECT(src, "K4A set color gain controls  to default failed");
      return FALSE;
    }

    if(K4A_RESULT_SUCCEEDED != k4a_device_set_color_control(src->device,
                                                            K4A_COLOR_CONTROL_SHARPNESS,
                                                            K4A_COLOR_CONTROL_MODE_MANUAL, 2))
    {
      GST_ERROR_OBJECT(src, "K4A set color sharpness controls  to default failed");
      return FALSE;
    }
  }

  if(K4A_RESULT_SUCCEEDED != k4a_device_get_calibration(src->device, src->config.depth_mode,
                                                        src->config.color_resolution,
                                                        &src->calibration))
  {
    GST_ERROR_OBJECT(src, "Failed to get K4A calibrartion info");
    return FALSE;
  }

  src->transformation = k4a_transformation_create(&src->calibration);

  if(src->intrinsic_filepath != NULL)
  {
    printf("Saving intrinsic to %s\n", src->intrinsic_filepath);
    fflush(stderr);

    FILE *fp = fopen(src->intrinsic_filepath, "w");

    if(fp == NULL)
    {
      GST_ERROR_OBJECT(src, "Failed to open file");
      return FALSE;
    }

    // depending on the mode we save color or depth intrinsic
    if(!src->mapping_mode)
    {
      fprintf(fp, "kinect camera local parameters %d\n",
              src->calibration.color_camera_calibration.intrinsics.parameter_count);
      fprintf(fp, "fx :%.3f\n",
              src->calibration.color_camera_calibration.intrinsics.parameters.param.fx);
      fprintf(fp, "fy :%.3f\n",
              src->calibration.color_camera_calibration.intrinsics.parameters.param.fy);
      fprintf(fp, "cx :%.3f\n",
              src->calibration.color_camera_calibration.intrinsics.parameters.param.cx);
      fprintf(fp, "cy :%.3f\n",
              src->calibration.color_camera_calibration.intrinsics.parameters.param.cy);
    }
    else
    {
      fprintf(fp, "kinect camera local parameters %d\n",
              src->calibration.depth_camera_calibration.intrinsics.parameter_count);
      fprintf(fp, "fx :%.3f\n",
              src->calibration.depth_camera_calibration.intrinsics.parameters.param.fx);
      fprintf(fp, "fy :%.3f\n",
              src->calibration.depth_camera_calibration.intrinsics.parameters.param.fy);
      fprintf(fp, "cx :%.3f\n",
              src->calibration.depth_camera_calibration.intrinsics.parameters.param.cx);
      fprintf(fp, "cy :%.3f\n",
              src->calibration.depth_camera_calibration.intrinsics.parameters.param.cy);
    }

    fprintf(fp, "r1 :0.0\n");
    fprintf(fp, "r2 :0.0\n");
    fprintf(fp, "r3 :0.0\n");
    fprintf(fp, "r4 :0.0\n");
    fprintf(fp, "r5 :0.0\n");
    fprintf(fp, "r6 :0.0\n");
    fprintf(fp, "r7 :0.0\n");
    fprintf(fp, "r8 :0.0\n");
    fprintf(fp, "r9 :0.0\n");
    fprintf(fp, "tx :0.0\n");
    fprintf(fp, "ty :0.0\n");
    fprintf(fp, "tz :0.0\n");

    fclose(fp);
  }

  src->tracker = NULL;
  if (src->body_map)
  {
    src->tracker_config = K4ABT_TRACKER_CONFIG_DEFAULT;
    if(K4A_RESULT_FAILED == k4abt_tracker_create(&src->calibration, src->tracker_config, &src->tracker))
    {
      printf("Body tracker initialization failed! \n");
    }
    else
    {
      printf("Body tracker initialization success! \n");
    }
  }

  return TRUE;
}

static GstFlowReturn k4a_read_gstbuffer(GstK4ASrc *src, GstBuffer *buf)
{
  GST_DEBUG_OBJECT(src, "k4a_read_gstbuffer ");

  const int32_t TIMEOUT_IN_MS = 1000;
  k4a_capture_t capture       = NULL;
  k4a_image_t image_color = NULL;
  k4a_image_t image_depth = NULL;
  k4abt_frame_t body_frame = NULL;
  k4a_image_t body_map = NULL;
  k4a_image_t image_color_transformed = NULL;
  k4a_image_t image_depth_transformed = NULL;
  k4a_image_t image_body_transformed = NULL;

  size_t k4a_color_buffer_size =0;
  size_t k4a_depth_buffer_size = 0;
  size_t k4a_color_transformed_buffer_size = 0;
  size_t k4a_depth_transformed_buffer_size = 0;
  size_t k4a_body_transformed_buffer_size = 0;

  int image_color_height = 0;
  int image_color_width  = 0;
  int image_color_stride = 0;

  int image_depth_height = 0;
  int image_depth_width  = 0;
  int image_depth_stride = 0;

  int64_t ts_color = 0;
  uint64_t ts_color_system = 0;
  int64_t ts_depth = 0;

  // Get a depth frame
  switch(k4a_device_get_capture(src->device, &capture, TIMEOUT_IN_MS))
  {
  case K4A_WAIT_RESULT_SUCCEEDED:
    break;
  case K4A_WAIT_RESULT_TIMEOUT:
    GST_WARNING_OBJECT(src, "Timed out waiting for a capture");
    // TODO what do we do if no frame provided ?
    return GST_FLOW_ERROR;
  case K4A_WAIT_RESULT_FAILED:
    GST_ERROR_OBJECT(src, "Failed to read a capture");
    return GST_FLOW_ERROR;
  }

  image_color = k4a_capture_get_color_image(capture);
  if(image_color)
  {
    ts_color              = (int64_t)k4a_image_get_device_timestamp_usec(image_color);
    ts_color_system       = k4a_image_get_system_timestamp_nsec(image_color);
    k4a_color_buffer_size = k4a_image_get_size(image_color);

    image_color_height = k4a_image_get_height_pixels(image_color);
    image_color_width  = k4a_image_get_width_pixels(image_color);
    image_color_stride = k4a_image_get_stride_bytes(image_color);

    GST_DEBUG_OBJECT(src, " | Color res:%4dx%4d stride:%5d ts:%zu buffer size:%zu",
                     image_color_height, image_color_width, image_color_stride, ts_color,
                     k4a_color_buffer_size);
  }
  else
  {
    GST_ERROR_OBJECT(src, "No DEPTH\n");
    return GST_FLOW_ERROR;
  }

  image_depth = k4a_capture_get_depth_image(capture);
  if(image_depth != NULL)
  {
    ts_depth              = (int64_t)k4a_image_get_device_timestamp_usec(image_depth);
    k4a_depth_buffer_size = k4a_image_get_size(image_depth);

    image_depth_height = k4a_image_get_height_pixels(image_depth);
    image_depth_width  = k4a_image_get_width_pixels(image_depth);
    image_depth_stride = k4a_image_get_stride_bytes(image_depth);

    GST_DEBUG_OBJECT(src, " | Depth16 res:%4dx%4d stride:%5d ts:%zu buffer size:%zu",
                     image_depth_height, image_depth_width, image_depth_stride, ts_depth,
                     k4a_depth_buffer_size);
  }
  else
  {
    GST_ERROR_OBJECT(src, "No DEPTH\n");
    return GST_FLOW_ERROR;
  }


  if(src->body_map)
  {
    //enque capture and pop results - synchronous
    k4a_wait_result_t wait_result = k4abt_tracker_enqueue_capture(src->tracker, capture, K4A_WAIT_INFINITE);
    if (wait_result == K4A_WAIT_RESULT_FAILED)
    {
      GST_DEBUG_OBJECT(src, "Error! Add capture to tracker process queue failed! \n");
    }

    wait_result = k4abt_tracker_pop_result(src->tracker, &body_frame, K4A_WAIT_INFINITE);
    if (wait_result == K4A_WAIT_RESULT_SUCCEEDED)
    {
      body_map = k4abt_frame_get_body_index_map(body_frame);

      uint h = k4a_image_get_height_pixels(body_map);
      uint w = k4a_image_get_width_pixels(body_map);
      uint s = k4a_image_get_stride_bytes(body_map);

      //printf(" seg mask height %d width %d stride %d \n", h, w, s);

      /*const uint8_t* body_map_buffer = k4a_image_get_buffer(body_map);

      uint h = k4a_image_get_height_pixels(body_map);
      uint w = k4a_image_get_width_pixels(body_map);

      for (int i = 0; i < w * h; i++)
      {
          uint8_t body_index = body_map_buffer[i];
          if (body_index != K4ABT_BODY_INDEX_MAP_BACKGROUND)
          {
              uint32_t body_id = k4abt_frame_get_body_id(body_frame, body_index);
              printf("%d",  body_id);
          }
      }*/ 
    }
    else
    {
      GST_DEBUG_OBJECT(src, "Pop body frame result failed! \n");
    }
  }


  /* Make transformation of depth to color image domain */
  if(!src->mapping_mode)
  {
    if(K4A_RESULT_SUCCEEDED !=
       k4a_image_create(K4A_IMAGE_FORMAT_DEPTH16, image_color_width, image_color_height,
                        image_color_width * sizeof(uint16_t), &image_depth_transformed))
    {
      GST_ERROR_OBJECT(src, "Creation of depth transformed image failed");
      return GST_FLOW_ERROR;
    }

    if(src->body_map)
    {
      if(K4A_RESULT_SUCCEEDED !=
        k4a_image_create(K4A_IMAGE_FORMAT_CUSTOM8, image_color_width, image_color_height,
                          image_color_width * sizeof(uint8_t), &image_body_transformed))
      {
        GST_ERROR_OBJECT(src, "Creation of body map transformed image failed");
        return GST_FLOW_ERROR;
      }

      if(K4A_RESULT_SUCCEEDED != k4a_transformation_depth_image_to_color_camera_custom(
                                  src->transformation, image_depth, body_map,
                                  image_depth_transformed, image_body_transformed,
                                  K4A_TRANSFORMATION_INTERPOLATION_TYPE_LINEAR, 0))
      {
        GST_ERROR_OBJECT(src, "Transformation of depth and body map to color image failed");
        return GST_FLOW_ERROR;
      }
    }
    else
    {
      if(K4A_RESULT_SUCCEEDED != k4a_transformation_depth_image_to_color_camera(
                                 src->transformation, image_depth, image_depth_transformed));
    }

    /* Copy information */
    uint8_t *k4a_color_buf             = k4a_image_get_buffer(image_color);
    uint8_t *k4a_depth_transformed_buf = k4a_image_get_buffer(image_depth_transformed);
    k4a_depth_transformed_buffer_size  = k4a_image_get_size(image_depth_transformed);

    uint8_t *k4a_body_transformed_buf = NULL;
    if(image_body_transformed != NULL )
    {
      k4a_body_transformed_buf = k4a_image_get_buffer(image_body_transformed);
    }
    if(image_body_transformed != NULL)
    {
      k4a_body_transformed_buffer_size  = k4a_image_get_size(image_body_transformed);
    }

    GstVideoFrame vframe;
    gst_video_frame_map(&vframe, &src->info, buf, GST_MAP_WRITE);

    guint8 *pData = (guint8 *)GST_VIDEO_FRAME_PLANE_DATA(&vframe, 0);

    memcpy(pData, k4a_color_buf, k4a_color_buffer_size);
    memcpy(pData + k4a_color_buffer_size, k4a_depth_transformed_buf, k4a_depth_transformed_buffer_size);

    if (k4a_body_transformed_buffer_size > 0)
    {
      memcpy(pData + k4a_color_buffer_size + k4a_depth_transformed_buffer_size, k4a_body_transformed_buf,
             k4a_body_transformed_buffer_size);
    }

    gst_video_frame_unmap(&vframe);
    k4a_image_release(image_depth_transformed);

    if (image_body_transformed)
    {
      k4a_image_release(image_body_transformed);
      image_body_transformed = NULL;
    }
  }
  /* Make transformation of color image to depth domain */
  else
  {
    if(K4A_RESULT_SUCCEEDED !=
       k4a_image_create(K4A_IMAGE_FORMAT_COLOR_BGRA32, image_depth_width, image_depth_height,
                        image_depth_width * sizeof(uint8_t) * 4, &image_color_transformed))
    {
      GST_ERROR_OBJECT(src, "Creation of color transformed image failed");
      return GST_FLOW_ERROR;
    }

    if(K4A_RESULT_SUCCEEDED !=
       k4a_transformation_color_image_to_depth_camera(src->transformation, image_depth, image_color,
                                                      image_color_transformed))
    {
      GST_ERROR_OBJECT(src, "Transformation of color to depth image failed");
      return GST_FLOW_ERROR;
    }

    /* Copy information */
    uint8_t *k4a_color_transformed_buf = k4a_image_get_buffer(image_color_transformed);
    k4a_color_transformed_buffer_size  = k4a_image_get_size((k4a_image_t)k4a_color_transformed_buf);
    uint8_t *k4a_depth_buf             = k4a_image_get_buffer(image_depth);
    k4a_depth_buffer_size              = (size_t)k4a_image_get_buffer(image_depth);

    GstVideoFrame vframe;
    gst_video_frame_map(&vframe, &src->info, buf, GST_MAP_WRITE);

    guint8 *pData = (guint8 *)GST_VIDEO_FRAME_PLANE_DATA(&vframe, 0);

    memcpy(pData, k4a_color_transformed_buf, k4a_color_transformed_buffer_size);
    memcpy(pData + k4a_color_transformed_buffer_size, k4a_depth_buf, k4a_depth_buffer_size);

    gst_video_frame_unmap(&vframe);
    k4a_image_release(image_color_transformed);
  }

  if(G_UNLIKELY(src->k4a_timestamp_start == GST_CLOCK_TIME_NONE))
  {
    src->k4a_timestamp_start = ts_color;
  }

  GstClockTime base_time_clock = gst_element_get_base_time(src);

  if (ts_color_system < base_time_clock)
  {
      GST_ERROR_OBJECT(src, "Camera timestamp smaller than the gstreamer base timestamp");
      GST_BUFFER_PTS(buf) = (base_time_clock - base_time_clock);
  }
  else
  {
    GST_BUFFER_PTS(buf) = (ts_color_system - base_time_clock);
  }

  GST_LOG_OBJECT(src, " | Color res:%4dx%4d stride:%5d ts:%zu buffer size:%zu",
                     image_color_height, image_color_width, image_color_stride, ts_color,
                     k4a_color_buffer_size);
  GST_LOG_OBJECT(src, "base %zu src->k4a_timestamp_start %zu  ts_color %zu ts_color_system %zu", base_time_clock, src->k4a_timestamp_start, ts_color, ts_color_system);
  GST_LOG_OBJECT(src, "Calculated PTS as %" GST_TIME_FORMAT, GST_TIME_ARGS(GST_BUFFER_PTS(buf)));

  // release capture
  k4a_image_release(image_color);
  k4a_image_release(image_depth);

  k4a_capture_release(capture);


  if (body_frame)
  {
    k4abt_frame_release(body_frame);
  }

  if(body_map)
  {
    k4a_image_release(body_map);
  }

  return GST_FLOW_OK;
}
