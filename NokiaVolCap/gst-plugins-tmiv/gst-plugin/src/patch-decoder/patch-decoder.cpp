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
#include "patch-decoder.h"


#define parent_class gst_plugin_patchdec_parent_class
G_DEFINE_TYPE (GstPluginPatchDec, gst_plugin_patchdec, GST_TYPE_VIDEO_DECODER);

GST_DEBUG_CATEGORY_STATIC (gst_plugin_patchdec_debug);
#define GST_CAT_DEFAULT gst_plugin_patchdec_debug

/* Filter signals and args */
enum
{
  LAST_SIGNAL
};

enum
{
  PROP_0,
  PROP_CAMERA_COUNT,
};

/* the capabilities of the inputs and outputs.
 *
 * describe the real formats here.
 */
static GstStaticPadTemplate sink_factory = GST_STATIC_PAD_TEMPLATE("sink",
    GST_PAD_SINK,
    GST_PAD_ALWAYS,
    GST_STATIC_CAPS("video/x-atlas, stream-format = (string) { v3cg, v3ag },"
        "alignment = (string)au; "));

static GstStaticPadTemplate src_factory = GST_STATIC_PAD_TEMPLATE("src",
  GST_PAD_SRC,
  GST_PAD_ALWAYS,
  GST_STATIC_CAPS (GST_VIDEO_CAPS_MAKE ("{GRAY16_LE, RGBA, ARGB64}")));

static void gst_plugin_patchdec_set_property (GObject * object,
    guint prop_id, const GValue * value, GParamSpec * pspec);
static void gst_plugin_patchdec_get_property (GObject * object,
    guint prop_id, GValue * value, GParamSpec * pspec);

static gboolean gst_plugin_patchdec_sink_event (GstPad * pad,
    GstObject * parent, GstEvent * event);
static GstFlowReturn gst_plugin_patchdec_chain (GstPad * pad,
    GstObject * parent, GstBuffer * buf);


static void gst_plugin_patchdec_finalize (GObject * object);
static gboolean gst_plugin_patchdec_start (GstVideoDecoder * decoder);
static gboolean gst_plugin_patchdec_stop (GstVideoDecoder * decoder);
static gboolean gst_plugin_patchdec_set_format (GstVideoDecoder * decoder, GstVideoCodecState * state);
static gboolean gst_plugin_patchdec_flush (GstVideoDecoder * decoder);
static GstFlowReturn gst_plugin_patchdec_finish (GstVideoDecoder * decoder);
static GstFlowReturn gst_plugin_patchdec_return_image (GstVideoDecoder * decoder, GstVideoCodecFrame * frame, const struct de265_image *img);
static GstFlowReturn gst_plugin_patchdec_handle_frame (GstVideoDecoder * decoder, GstVideoCodecFrame * frame);
static GstFlowReturn gst__plugin_patchdec_image_available (GstVideoDecoder * decoder, int width, int height);


static void gst_plugin_patchdec_class_init(GstPluginPatchDecClass *klass)
{
  GObjectClass *gobject_class;
  GstElementClass *gstelement_class;
  GstVideoDecoderClass *decoder_class = GST_VIDEO_DECODER_CLASS (klass);

  gobject_class = (GObjectClass *) klass;
  gstelement_class = (GstElementClass *) klass;

  gobject_class->finalize = gst_plugin_patchdec_finalize;
  gobject_class->set_property = gst_plugin_patchdec_set_property;
  gobject_class->get_property = gst_plugin_patchdec_get_property;

  gst_element_class_set_details_simple (gstelement_class,
      "Patch decoder",
      "Effect/Video",
      "Decode patches from atlas data", "Sudarshan Bisht <sudarshan.bisht@nokia.com>");

  decoder_class->start = GST_DEBUG_FUNCPTR (gst_plugin_patchdec_start);
  decoder_class->stop = GST_DEBUG_FUNCPTR (gst_plugin_patchdec_stop);
  decoder_class->set_format = GST_DEBUG_FUNCPTR (gst_plugin_patchdec_set_format);
  decoder_class->flush = GST_DEBUG_FUNCPTR (gst_plugin_patchdec_flush);
  decoder_class->finish = GST_DEBUG_FUNCPTR (gst_plugin_patchdec_finish);
  decoder_class->handle_frame = GST_DEBUG_FUNCPTR (gst_plugin_patchdec_handle_frame);

  gst_element_class_add_pad_template(gstelement_class, gst_static_pad_template_get(&src_factory));
  gst_element_class_add_pad_template(gstelement_class, gst_static_pad_template_get(&sink_factory));

  g_object_class_install_property(
    gobject_class, PROP_CAMERA_COUNT,
    g_param_spec_int("camera-count", "Number of cameras", "Number of cameras on the sender's side", 1, 8, 1,
      (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

  GST_DEBUG_CATEGORY_INIT(gst_plugin_patchdec_debug, "patch-dec", 0, "Patch decoder plugin");
}


static void gst_plugin_patchdec_init(GstPluginPatchDec *patchdec)
{
  patchdec->atlas_asps = (GstAtlasASPS*)g_malloc(sizeof(GstAtlasASPS));
  memset(patchdec->atlas_asps, 0, sizeof(GstAtlasASPS));

  patchdec->atlas_afps = (GstAtlasAFPS*)g_malloc(sizeof(GstAtlasAFPS));
  memset(patchdec->atlas_afps, 0, sizeof(GstAtlasAFPS));

  patchdec->atlas_tile = (GstAtlasTile*)g_malloc(sizeof(GstAtlasTile));
  memset(patchdec->atlas_tile, 0, sizeof(GstAtlasTile));

  patchdec->camera_count = 1;
}


static void gst_plugin_patchdec_finalize (GObject * object)
{
  GstPluginPatchDec *patchdec = GST_PLUGIN_PATCHDEC(object);

  g_free(patchdec->atlas_asps);
  g_free(patchdec->atlas_afps);
  g_free(patchdec->atlas_tile);

  G_OBJECT_CLASS (parent_class)->finalize (object);
}


static void gst_plugin_patchdec_set_property (GObject * object, guint prop_id,
    const GValue * value, GParamSpec * pspec)
{
  GstPluginPatchDec *patchdec = GST_PLUGIN_PATCHDEC(object);

  switch (prop_id) {
    case PROP_CAMERA_COUNT:
      patchdec->camera_count = g_value_get_int(value);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (patchdec, prop_id, pspec);
      break;
  }
}


static void gst_plugin_patchdec_get_property (GObject * object, guint prop_id,
    GValue * value, GParamSpec * pspec)
{
  GstPluginPatchDec *patchdec = GST_PLUGIN_PATCHDEC(object);

  switch (prop_id) {
    case PROP_CAMERA_COUNT:
      g_value_set_int(value, patchdec->camera_count);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (patchdec, prop_id, pspec);
      break;
  }
}


static gboolean gst_plugin_patchdec_start (GstVideoDecoder * decoder)
{
  GstPluginPatchDec *patchdec = GST_PLUGIN_PATCHDEC(decoder);
  return TRUE;
}


static gboolean gst_plugin_patchdec_stop (GstVideoDecoder * decoder)
{
  GstPluginPatchDec *patchdec = GST_PLUGIN_PATCHDEC(decoder);

  if (patchdec->output_state)
  {
    gst_video_codec_state_unref (patchdec->output_state);
    patchdec->output_state = NULL;
  }
  gst_pad_push_event (GST_VIDEO_DECODER_SRC_PAD (decoder), gst_event_new_eos ());

  return TRUE;
}


static gboolean gst_plugin_patchdec_flush (GstVideoDecoder * decoder)
{
  GstPluginPatchDec *patchdec = GST_PLUGIN_PATCHDEC(decoder);
  return TRUE;
}


static GstFlowReturn gst_plugin_patchdec_finish (GstVideoDecoder * decoder)
{
  GstPluginPatchDec *patchdec = GST_PLUGIN_PATCHDEC(decoder);
  return GST_FLOW_EOS;
}


static gboolean gst_plugin_patchdec_set_format (GstVideoDecoder * decoder, GstVideoCodecState * state)
{
  GstPluginPatchDec *patchdec = GST_PLUGIN_PATCHDEC(decoder);

  if (patchdec->input_state)
    gst_video_codec_state_unref (patchdec->input_state);
  patchdec->input_state = gst_video_codec_state_ref (state);
  return TRUE;
}


static GstFlowReturn gst_plugin_patchdec_handle_frame (GstVideoDecoder * decoder, GstVideoCodecFrame * frame)
{
  GstPluginPatchDec     *patchdec = GST_PLUGIN_PATCHDEC(decoder);
  guint16               num_patches = 0;
  GstMapInfo            in_map;
  GstMapInfo            out_map;
  GstVideoCodecFrame    *out_frame;
  GstFlowReturn         ret = GST_FLOW_ERROR;
  GstVideoFrame         vframe;

  if (gst_buffer_map(frame->input_buffer, &in_map, GST_MAP_READ))
  {
    //printf("in buf size  = %d\n", gst_buffer_get_size(frame->input_buffer));

    memcpy(patchdec->atlas_asps, in_map.data, sizeof(GstAtlasASPS));
    memcpy(patchdec->atlas_afps, in_map.data + sizeof(GstAtlasASPS), sizeof(GstAtlasAFPS));
    memcpy(patchdec->atlas_tile, in_map.data + sizeof(GstAtlasASPS) + sizeof(GstAtlasAFPS), sizeof(GstAtlasTile));

    //printf("width = %d\n", patchdec->atlas_asps->asps_frame_width);
    //printf("height = %d\n", patchdec->atlas_asps->asps_frame_height);
    //printf("number of patches %d\n", patchdec->atlas_tile->atlas_tile_data.num_patches);

    patchdec->output_state = gst_video_decoder_set_output_state (GST_VIDEO_DECODER (patchdec), GST_VIDEO_FORMAT_RGBA,
      patchdec->atlas_asps->asps_frame_width * patchdec->camera_count, patchdec->atlas_asps->asps_frame_height, patchdec->input_state);

    if (!gst_video_decoder_negotiate (GST_VIDEO_DECODER (patchdec)))
      return GST_FLOW_NOT_NEGOTIATED;

    ret = gst_video_decoder_allocate_output_frame (GST_VIDEO_DECODER (patchdec), frame);
    if (G_UNLIKELY (ret != GST_FLOW_OK))
    {
     printf("failed to allocate output frame");
     ret = GST_FLOW_ERROR;
     gst_buffer_unmap (frame->input_buffer, &in_map);
     gst_video_codec_frame_unref (frame);
    }

    if (!gst_video_frame_map (&vframe, &patchdec->output_state->info, frame->output_buffer, GST_MAP_READWRITE))
    {
     printf("Failed to map output videoframe");
     ret = GST_FLOW_ERROR;
     gst_buffer_unmap (frame->input_buffer, &in_map);
     gst_video_codec_frame_unref (frame);
    }

    //printf("GST_VIDEO_FRAME_SIZE(&vframe) = %d\n", GST_VIDEO_FRAME_SIZE(&vframe));

    gpointer pixels = GST_VIDEO_FRAME_PLANE_DATA (&vframe, 0);
    memset (pixels, NULL, GST_VIDEO_FRAME_SIZE(&vframe));

    //guint stride = GST_VIDEO_FRAME_PLANE_STRIDE (&vframe, 0);
    //printf("stride %d\n", stride);

    guint pixel_stride = GST_VIDEO_FRAME_COMP_PSTRIDE (&vframe, 0);

    //printf("pixel_stride %d\n", pixel_stride);

    guint x=0;
    guint y=0;
    for (int i = 0;i < patchdec->atlas_tile->atlas_tile_data.num_patches; i++)
    {
        if (patchdec->atlas_tile->atlas_tile_data.patches[i].pdu_projection_id >=0)
        {
          x = patchdec->atlas_tile->atlas_tile_data.patches[i].pdu_2d_pos_x/(patchdec->atlas_tile->atlas_tile_data.patches[i].pdu_2d_size_x_minus1-1) + (patchdec->atlas_tile->atlas_tile_data.patches[i].pdu_projection_id * patchdec->atlas_asps->asps_frame_width);
          y = patchdec->atlas_tile->atlas_tile_data.patches[i].pdu_2d_pos_y/(patchdec->atlas_tile->atlas_tile_data.patches[i].pdu_2d_size_y_minus1-1);
        }

        //printf("x coordinate     %d\n", x);
        //printf("y coordinate     %d\n", y);

        guint pixel_id =  patchdec->atlas_asps->asps_frame_width * patchdec->camera_count * y * pixel_stride + x * pixel_stride;

        //printf("pixel_id %d\n", pixel_id);

        memset (pixels + pixel_id, 0xFF, pixel_stride);
    }

    gst_video_frame_unmap (&vframe);
    gst_buffer_unmap (frame->input_buffer, &in_map);

    ret = gst_video_decoder_finish_frame (GST_VIDEO_DECODER (patchdec), frame);
  }
  return ret;
}
