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
#  include <config.h>
#endif

#include <stdio.h>
#include <cmath>
#include <gst/gst.h>
#include <gst/video/video.h>
#include "patch-gen.h"

GST_DEBUG_CATEGORY_STATIC (gst_plugin_patchgen_debug);
#define GST_CAT_DEFAULT gst_plugin_patchgen_debug

constexpr auto PIXEL_SIZE_GRAY16_LE = 2;
constexpr auto PIXEL_SIZE_ARGB64 = 8;
constexpr auto PIXEL_SIZE_RGBA = 4;
constexpr auto X_OFFSET = 320;
constexpr auto DEFAULT_WIDTH = 16;
constexpr auto DEFAULT_HEIGHT = 9;
constexpr auto DEFAULT_GRID_SIZE = 80;

/* Filter signals and args */
enum
{
  LAST_SIGNAL
};

enum
{
  PROP_0,
};


/* the capabilities of the inputs and outputs.
 *
 * describe the real formats here.
 */
static GstStaticPadTemplate sink_factory = GST_STATIC_PAD_TEMPLATE("sink",
    GST_PAD_SINK,
    GST_PAD_ALWAYS,
    GST_STATIC_CAPS(("video/x-raw, "
         "format = {(string)RGBA, (string)Y444_16LE}, "
         "width = (int) [ 1, 2147483647], "
         "height = (int) [ 1, 2147483647], "";"))
);

static GstStaticPadTemplate src_factory = GST_STATIC_PAD_TEMPLATE("src",
    GST_PAD_SRC,
    GST_PAD_ALWAYS,
    GST_STATIC_CAPS("ANY")
);

#define gst_plugin_patchgen_parent_class parent_class
G_DEFINE_TYPE(GstPluginPatchGen, gst_plugin_patchgen, GST_TYPE_ELEMENT);

static void gst_plugin_patchgen_set_property (GObject * object,
    guint prop_id, const GValue * value, GParamSpec * pspec);
static void gst_plugin_patchgen_get_property (GObject * object,
    guint prop_id, GValue * value, GParamSpec * pspec);

static gboolean gst_plugin_patchgen_sink_event (GstPad * pad,
    GstObject * parent, GstEvent * event);
static GstFlowReturn gst_plugin_patchgen_chain (GstPad * pad,
    GstObject * parent, GstBuffer * buf);


/* initialize the plugin's class */
static void gst_plugin_patchgen_class_init(GstPluginPatchGenClass *klass)
{
  GObjectClass *gobject_class;
  GstElementClass *gstelement_class;

  gobject_class = (GObjectClass *) klass;
  gstelement_class = (GstElementClass *) klass;

  gobject_class->set_property = gst_plugin_patchgen_set_property;
  gobject_class->get_property = gst_plugin_patchgen_get_property;

  gst_element_class_set_details_simple (gstelement_class,
      "Patch generation",
      "Effect/Video",
      "Creates patches from occupancy data", "Sudarshan Bisht <sudarshan.bisht@nokia.com>");

  gst_element_class_add_pad_template(gstelement_class, gst_static_pad_template_get(&src_factory));
  gst_element_class_add_pad_template(gstelement_class, gst_static_pad_template_get(&sink_factory));

  GST_DEBUG_CATEGORY_INIT(gst_plugin_patchgen_debug, "patch-gen", 0, "Patch generation plugin");
}

/* initialize the new element
 * instantiate pads and add them to element
 * set pad callback functions
 * initialize instance structure
 */
static void gst_plugin_patchgen_init(GstPluginPatchGen *patchgen)
{
  patchgen->sinkpad = gst_pad_new_from_static_template(&sink_factory, "sink");
  gst_pad_set_event_function (patchgen->sinkpad,
      GST_DEBUG_FUNCPTR (gst_plugin_patchgen_sink_event));
  gst_pad_set_chain_function (patchgen->sinkpad,
      GST_DEBUG_FUNCPTR (gst_plugin_patchgen_chain));
  GST_PAD_SET_PROXY_CAPS (patchgen->sinkpad);
  gst_element_add_pad (GST_ELEMENT (patchgen), patchgen->sinkpad);

  patchgen->srcpad = gst_pad_new_from_static_template(&src_factory, "src");
  GST_PAD_SET_PROXY_CAPS (patchgen->srcpad);
  gst_element_add_pad (GST_ELEMENT (patchgen), patchgen->srcpad);


  patchgen->width  = DEFAULT_WIDTH;
  patchgen->height = DEFAULT_HEIGHT;
  patchgen->pixel_size = PIXEL_SIZE_RGBA;
  patchgen->grid_size = DEFAULT_GRID_SIZE;
  patchgen->device_index = 0;

  patchgen->atlas_tile_data = (GstAtlasTileData*)g_malloc(sizeof(GstAtlasTileData));
  memset(patchgen->atlas_tile_data, NULL, sizeof(GstAtlasTileData));
}

static void gst_plugin_patchgen_set_property (GObject * object, guint prop_id,
    const GValue * value, GParamSpec * pspec)
{
  GstPluginPatchGen *patchgen = GST_PLUGIN_PATCHGEN(object);

  switch (prop_id) {
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (patchgen, prop_id, pspec);
      break;
  }
}

static void gst_plugin_patchgen_get_property (GObject * object, guint prop_id,
    GValue * value, GParamSpec * pspec)
{
  GstPluginPatchGen *patchgen = GST_PLUGIN_PATCHGEN(object);

  switch (prop_id) {
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (patchgen, prop_id, pspec);
      break;
  }
}

static gboolean set_out_caps(GstPluginPatchGen *patchgen, GstCaps *sink_caps)
{
  GstVideoInfo vinfo_in;
  GstVideoInfo vinfo_depth;

  GST_DEBUG_OBJECT(patchgen, "Sink caps %" GST_PTR_FORMAT, sink_caps);

  gst_video_info_from_caps(&vinfo_in, sink_caps);

  if(vinfo_in.finfo->format == GST_VIDEO_FORMAT_GRAY16_LE || vinfo_in.finfo->format == GST_VIDEO_FORMAT_ARGB64 || vinfo_in.finfo->format == GST_VIDEO_FORMAT_RGBA)
  {
    if(patchgen->caps)
    {
        gst_caps_unref(patchgen->caps);
    }

    gst_video_info_init(&vinfo_depth);
    gst_video_info_set_format(&vinfo_depth, vinfo_in.finfo->format, vinfo_in.width, vinfo_in.height);
    vinfo_depth.fps_d = vinfo_in.fps_d;
    vinfo_depth.fps_n = vinfo_in.fps_n;
    patchgen->caps    = gst_video_info_to_caps(&vinfo_depth);

    GST_DEBUG_OBJECT(patchgen, "Created depth caps %" GST_PTR_FORMAT, patchgen->caps);
    if(gst_pad_set_caps(patchgen->srcpad, patchgen->caps) == FALSE)
    {
      GST_ERROR_OBJECT(patchgen, "Failed to create depth caps %" GST_PTR_FORMAT, patchgen->caps);
      return FALSE;
    }
  }

  patchgen->width       = vinfo_in.width;
  patchgen->height      = vinfo_in.height;

  //printf("\n patch-gen : width %d, height %d, format %d \n", patchgen->width, patchgen->height, vinfo_in.finfo->format);

  if (GST_VIDEO_FORMAT_ARGB64 == vinfo_in.finfo->format)
    patchgen->pixel_size = PIXEL_SIZE_ARGB64;
  else if(GST_VIDEO_FORMAT_GRAY16_LE == vinfo_in.finfo->format)
    patchgen->pixel_size = PIXEL_SIZE_GRAY16_LE;
  else
    patchgen->pixel_size = PIXEL_SIZE_RGBA;

  return TRUE;
}

/* this function handles sink events */
static gboolean gst_plugin_patchgen_sink_event (GstPad * pad, GstObject * parent, GstEvent * event)
{
  GstPluginPatchGen *patchgen;
  gboolean ret= TRUE;

  patchgen = GST_PLUGIN_PATCHGEN (parent);

  //printf("Received %s event: %" GST_PTR_FORMAT, GST_EVENT_TYPE_NAME (event), event);

  switch (GST_EVENT_TYPE (event)) {
    case GST_EVENT_CAPS:
    {
      GstCaps *caps;
      gst_event_parse_caps (event, &caps);
      ret = set_out_caps(patchgen, caps);
      break;
    }
    case GST_EVENT_EOS:
    {
      g_free(patchgen->atlas_tile_data);
      ret = gst_pad_event_default(pad, parent, event);
      break;
    }
    case GST_EVENT_CUSTOM_DOWNSTREAM:
    {
      // This plugin needs to know about grid size info from upstream plugin
      const GstStructure *s_in = gst_event_get_structure(event);
      if(s_in != NULL && gst_structure_has_name(s_in, "depth-split-info"))
      {
        gst_structure_get_int(s_in, "downsample-left", &patchgen->grid_size);
        printf("\n patch-gen: grid size : %d\n", patchgen->grid_size);
      }
      // Also need to pass it further
      GstStructure* s_out = gst_structure_new("depth-split-info", "downsample-left", G_TYPE_INT, patchgen->grid_size, NULL);
      GstEvent* e = gst_event_new_custom(GST_EVENT_CUSTOM_DOWNSTREAM, s_out);

      ret = gst_pad_push_event(patchgen->srcpad, e);

      // This plugin needs to know about the respective device index of camera src
      const GstStructure* s_in2 = gst_event_get_structure(event);
      if (s_in2 != NULL && gst_structure_has_name(s_in2, "ob-bolt-info"))
      {
          gst_structure_get_int(s_in2, "device-index", &patchgen->device_index);
          printf("\n patch-gen: device index : %d\n", patchgen->device_index);
      }

      break;
    }
    default:
      ret = gst_pad_event_default (pad, parent, event);
      break;
  }
  return ret;
}

/* chain function
 * this function does the actual processing
 */
static GstFlowReturn gst_plugin_patchgen_chain(GstPad *pad, GstObject *parent, GstBuffer *in_buf)
{
  GstFlowReturn         ret         = GST_FLOW_OK;
  GstPluginPatchGen     *patchgen   = GST_PLUGIN_PATCHGEN(parent);
  guint16               num_patches = 0;
  GstMapInfo            in_map;

  //printf("\n patch-gen: incoming buffer size %d\n", gst_buffer_get_size(in_buf));
  //printf("\n patch-gen : width %d, height %d, pixel size %d \n", patchgen->width, patchgen->height, patchgen->pixel_size);


  if (gst_buffer_map(in_buf, &in_map, GST_MAP_READ))
  {

    memset(patchgen->atlas_tile_data, NULL, sizeof(GstAtlasTileData));

    for (guint i = 0; i < patchgen->width * patchgen->height * patchgen->pixel_size; i += patchgen->pixel_size)
    {
#if 0
      // To visualize the patches in the occupancy data
      if ((i % (patchgen->width * patchgen->pixel_size)) == 0)
        printf("\n");
      printf("%x ", in_map.data[i]);
#endif
      // Take only valid pixels into account
      if (in_map.data[i] != 0xFF)
      {
        int occ_pix_id   = i / patchgen->pixel_size;

        patchgen->atlas_tile_data->patches[num_patches].pdu_2d_pos_x =
          (occ_pix_id % patchgen->width) * patchgen->grid_size;
        patchgen->atlas_tile_data->patches[num_patches].pdu_2d_pos_y =
          (guint16)floor(occ_pix_id / patchgen->width) * patchgen->grid_size;

        patchgen->atlas_tile_data->patches[num_patches].pdu_2d_size_x_minus1 = patchgen->grid_size + 1;
        patchgen->atlas_tile_data->patches[num_patches].pdu_2d_size_y_minus1 = patchgen->grid_size + 1;

        patchgen->atlas_tile_data->patches[num_patches].pdu_3d_offset_u = X_OFFSET;
        patchgen->atlas_tile_data->patches[num_patches].pdu_3d_offset_v = 0;
        patchgen->atlas_tile_data->patches[num_patches].pdu_3d_offset_d = 0;

        patchgen->atlas_tile_data->patches[num_patches].pdu_projection_id = patchgen->device_index;
#if 0
        printf("\n Patch info: \n");
        printf("i = %d  ", occ_pix_id);
        printf("x = %d  ", patchgen->atlas_tile_data->patches[num_patches].pdu_2d_pos_x);
        printf("y = %d  ", patchgen->atlas_tile_data->patches[num_patches].pdu_2d_pos_y);
        printf("u = %d  ", patchgen->atlas_tile_data->patches[num_patches].pdu_3d_offset_u);
        printf("v = %d  ", patchgen->atlas_tile_data->patches[num_patches].pdu_3d_offset_v);
        printf("c = %d  ", patchgen->atlas_tile_data->patches[num_patches].pdu_projection_id);
        printf("\n");
#endif
        num_patches++;
      }
    }

    patchgen->atlas_tile_data->num_patches = num_patches;

    GstBuffer* out_buf = gst_buffer_new_allocate(NULL, sizeof(GstAtlasTileData), NULL);
    GstMapInfo out_map;

    if ( gst_buffer_map(out_buf, &out_map, (GstMapFlags)(GST_MAP_READWRITE)))
    {
        memcpy((guint8*)out_map.data, (guint8*)patchgen->atlas_tile_data, sizeof(GstAtlasTileData));

        //printf("patch-gen for proj id %d\n", patchgen->device_index);
        //for (int i=0;i<32;i++)
        //   printf("%x ", out_map.data[i]);
        //printf("\n");

        GST_BUFFER_PTS(out_buf) = GST_BUFFER_PTS(in_buf);
        GST_BUFFER_DTS(out_buf) = GST_BUFFER_DTS(in_buf);
        GST_BUFFER_TIMESTAMP(out_buf) = GST_BUFFER_TIMESTAMP(in_buf);

        ret = gst_pad_push(patchgen->srcpad, out_buf);

        gst_buffer_unmap(out_buf, &out_map);
    }
    else
    {
        ret = GST_FLOW_ERROR;
    }
    gst_buffer_unmap(in_buf, &in_map);
  }
  else
  {
    ret = GST_FLOW_ERROR;
  }

  gst_buffer_unref(in_buf);
  return ret;
}
