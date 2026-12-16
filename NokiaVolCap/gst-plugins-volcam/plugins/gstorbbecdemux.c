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
 * SECTION:element-obdemux
 * @title: obdemux
 *
 * ORBBEC camera data demux element can demux the color and depth data from captured frameset
 *
 * ## Example launch lines
 * |[
 * gst-launch-1.0 obsrc ! obdemux name=d d.src_depth ! queue ! videoconvert ! autovideosink d.src_color ! queue ! videoconvert ! autovideosink
 * ]| This pipeline shows the videos (color and depth in separate windows) captured from ORBBEC cameras.
 * |[
 * 
 */

#include "gstorbbecdemux.h"

#define COLOR_DATA_CHANNEL_PER_PIXEL 4
#define DEPTH_DATA_CHANNEL_PER_PIXEL 2

GST_DEBUG_CATEGORY_STATIC(gst_ob_demux_debug);
#define GST_CAT_DEFAULT gst_ob_demux_debug


/* the capabilities of the inputs and outputs.
 *
 * describe the real formats here.
 */
static GstStaticPadTemplate sink_factory =
  GST_STATIC_PAD_TEMPLATE("sink", GST_PAD_SINK, GST_PAD_ALWAYS,
                          GST_STATIC_CAPS(("video/x-raw, "
                                           "format = (string)Y444_16LE, "
                                           "width = (int) [ 1, 2147483647], "
                                           "height = (int) [ 1, 2147483647], "
                                           "framerate = (fraction) { 15, 30 }"
                                           ";")));

static GstStaticPadTemplate src_color_factory =
  GST_STATIC_PAD_TEMPLATE("src_color", GST_PAD_SRC, GST_PAD_ALWAYS,
                          GST_STATIC_CAPS(("video/x-raw, "
                                           "format = (string)BGRA, "
                                           "width = (int) [ 1, 2147483647], "
                                           "height = (int) [ 1, 2147483647], "
                                           "framerate = (fraction) { 15, 30 }"
                                           ";")));

static GstStaticPadTemplate src_depth_factory =
  GST_STATIC_PAD_TEMPLATE("src_depth", GST_PAD_SRC, GST_PAD_ALWAYS,
                          GST_STATIC_CAPS(("video/x-raw, "
                                           "format = (string)GRAY16_LE, "
                                           "width = (int) [ 1, 2147483647], "
                                           "height = (int) [ 1, 2147483647], "
                                           "framerate = (fraction) { 15, 30}"
                                           ";")));


G_DEFINE_TYPE(GstObDemux, gst_ob_demux, GST_TYPE_ELEMENT);


static gboolean gst_ob_demux_sink_event(GstPad *pad, GstObject *parent, GstEvent *event);
static GstFlowReturn gst_ob_demux_chain(GstPad *pad, GstObject *parent, GstBuffer *buf);

static void gst_ob_demux_class_init(GstObDemuxClass *klass)
{
  GstElementClass *gstelement_class = GST_ELEMENT_CLASS(klass);

  gst_element_class_set_static_metadata(gstelement_class, "ORBBEC camera data demuxer", "Demuxer/Video",
                                        "ORBBEC camera data demuxer",
                                        "Lukasz Kondrad <lukasz.kondrad@nokia.com>");

  gst_element_class_add_pad_template(gstelement_class,
                                     gst_static_pad_template_get(&src_color_factory));
  gst_element_class_add_pad_template(gstelement_class,
                                     gst_static_pad_template_get(&src_depth_factory));

  gst_element_class_add_pad_template(gstelement_class, gst_static_pad_template_get(&sink_factory));

  GST_DEBUG_CATEGORY_INIT(gst_ob_demux_debug, "obdemux", 0, "ORBBEC camera data demuxerr");
}


static void gst_ob_demux_init(GstObDemux *demux)
{
  GST_DEBUG_OBJECT(demux, "init");

  demux->sinkpad = gst_pad_new_from_static_template(&sink_factory, "sink");
  gst_element_add_pad(GST_ELEMENT(demux), demux->sinkpad);

  demux->srcpad_color = gst_pad_new_from_static_template(&src_color_factory, "src_color");
  gst_element_add_pad(GST_ELEMENT(demux), demux->srcpad_color);

  demux->srcpad_depth = gst_pad_new_from_static_template(&src_depth_factory, "src_depth");
  gst_element_add_pad(GST_ELEMENT(demux), demux->srcpad_depth);

  gst_pad_set_event_function(demux->sinkpad, GST_DEBUG_FUNCPTR(gst_ob_demux_sink_event));
  gst_pad_set_chain_function(demux->sinkpad, GST_DEBUG_FUNCPTR(gst_ob_demux_chain));

  demux->caps_color = NULL;
  demux->caps_depth = NULL;
  demux->width      = 0;
  demux->height     = 0;
}

static gboolean gst_set_out_caps(GstObDemux *demux, GstCaps *sink_caps)
{
  GstVideoInfo vinfo_in;
  GstVideoInfo vinfo_color;
  GstVideoInfo vinfo_depth;

  GST_DEBUG_OBJECT(demux, "sink caps %" GST_PTR_FORMAT, sink_caps);

  if (demux->caps_color) {
    gst_caps_unref(demux->caps_color);
  }

  gst_video_info_from_caps(&vinfo_in, sink_caps);
  gst_video_info_init(&vinfo_color);
  gst_video_info_set_format(&vinfo_color, GST_VIDEO_FORMAT_BGRA, vinfo_in.width, vinfo_in.height);

  vinfo_color.fps_d = vinfo_in.fps_d;
  vinfo_color.fps_n = vinfo_in.fps_n;
  demux->caps_color = gst_video_info_to_caps(&vinfo_color);

  GST_DEBUG_OBJECT(demux, "created color data caps %" GST_PTR_FORMAT, demux->caps_color);
  if (gst_pad_set_caps(demux->srcpad_color, demux->caps_color) == FALSE) {
    GST_ERROR_OBJECT(demux, "failed to create color data caps %" GST_PTR_FORMAT, demux->caps_depth);
    return FALSE;
  }

  if(demux->caps_depth) {
    gst_caps_unref(demux->caps_depth);
  }

  gst_video_info_init(&vinfo_depth);
  gst_video_info_set_format(&vinfo_depth, GST_VIDEO_FORMAT_GRAY16_LE, vinfo_in.width,
                            vinfo_in.height);
  vinfo_depth.fps_d = vinfo_in.fps_d;
  vinfo_depth.fps_n = vinfo_in.fps_n;
  demux->caps_depth = gst_video_info_to_caps(&vinfo_depth);

  GST_DEBUG_OBJECT(demux, "created depth data caps %" GST_PTR_FORMAT, demux->caps_depth);
  if (gst_pad_set_caps(demux->srcpad_depth, demux->caps_depth) == FALSE) {
    GST_ERROR_OBJECT(demux, "failed to create depth data caps %" GST_PTR_FORMAT, demux->caps_depth);
    return FALSE;
  }

  demux->width  = vinfo_in.width;
  demux->height = vinfo_in.height;

  return TRUE;
}

static gboolean gst_ob_demux_sink_event(GstPad *pad, GstObject *parent, GstEvent *event)
{
  GstObDemux *demux;
  gboolean ret;

  demux = GST_OB_DEMUX(parent);

  GST_LOG_OBJECT(demux, "received %s event: %" GST_PTR_FORMAT, GST_EVENT_TYPE_NAME(event), event);

  switch(GST_EVENT_TYPE(event)) {
  case GST_EVENT_CAPS:
    GstCaps *caps;
    gst_event_parse_caps(event, &caps);
    ret = gst_set_out_caps(demux, caps);
    break;
  default:
    ret = gst_pad_event_default(pad, parent, event);
    break;
  }

  return ret;
}

static GstFlowReturn gst_ob_demux_chain(GstPad *pad, GstObject *parent, GstBuffer *buf)
{
  GstObDemux *demux;

  demux = GST_OB_DEMUX(parent);

  GST_TRACE_OBJECT(demux, "Chain");

  GstMapInfo map_in;
  GstMapInfo map_out_color;
  GstMapInfo map_out_depth;

  GstFlowReturn ret_color = GST_FLOW_ERROR;
  GstFlowReturn ret_depth = GST_FLOW_ERROR;

  gsize color_frame_size = (demux->width) * (demux->height) * COLOR_DATA_CHANNEL_PER_PIXEL;
  gsize depth_frame_size = (demux->width) * (demux->height) * DEPTH_DATA_CHANNEL_PER_PIXEL;

  if (gst_buffer_map(buf, &map_in, GST_MAP_READ)) {
    GstBuffer *color_proc_buf = gst_buffer_new_allocate(NULL, color_frame_size, NULL);

    if (!GST_IS_BUFFER(color_proc_buf)) {
      GST_ERROR_OBJECT(demux, "error to allocate color buffer");
      gst_buffer_unmap(buf, &map_in);

      return GST_FLOW_ERROR;
    }

    if (gst_buffer_map(color_proc_buf, &map_out_color, (GstMapFlags)(GST_MAP_WRITE))) {
      // copying color data
      memcpy(map_out_color.data, map_in.data, color_frame_size);

      GST_BUFFER_PTS(color_proc_buf)       = GST_BUFFER_PTS(buf);
      GST_BUFFER_DTS(color_proc_buf)       = GST_BUFFER_DTS(buf);
      GST_BUFFER_TIMESTAMP(color_proc_buf) = GST_BUFFER_TIMESTAMP(buf);

      ret_color = gst_pad_push(demux->srcpad_color, color_proc_buf);

      if (ret_color != GST_FLOW_OK) {
        GST_ERROR_OBJECT(demux, "error pushing color buffer: %s", gst_flow_get_name(ret_color));
        gst_buffer_unmap(buf, &map_in);
        gst_buffer_unmap(color_proc_buf, &map_out_color);

        return ret_color;
      }

      gst_buffer_unmap(color_proc_buf, &map_out_color);
    }
    else {
      GST_ELEMENT_ERROR(pad, RESOURCE, FAILED, ("failed to map color buffer for writing"), (NULL));
      return GST_FLOW_ERROR;
    }

    GstBuffer *depth_proc_buf = gst_buffer_new_allocate(NULL, depth_frame_size, NULL);

    if (!GST_IS_BUFFER(depth_proc_buf)) {
      GST_ERROR_OBJECT(demux, "Error to allocate depth buffer");
      gst_buffer_unmap(buf, &map_in);
      return GST_FLOW_ERROR;
    }

    if (gst_buffer_map(depth_proc_buf, &map_out_depth, (GstMapFlags)(GST_MAP_WRITE))) {
      // copying depth data
      memcpy(map_out_depth.data, map_in.data + color_frame_size, depth_frame_size);

      GST_BUFFER_PTS(depth_proc_buf)       = GST_BUFFER_PTS(buf);
      GST_BUFFER_DTS(depth_proc_buf)       = GST_BUFFER_DTS(buf);
      GST_BUFFER_TIMESTAMP(depth_proc_buf) = GST_BUFFER_TIMESTAMP(buf);

      ret_depth = gst_pad_push(demux->srcpad_depth, depth_proc_buf);

      if (ret_depth != GST_FLOW_OK) {
        GST_ERROR_OBJECT(demux, "error pushing depth buffer: %s", gst_flow_get_name(ret_color));
        gst_buffer_unmap(buf, &map_in);
        gst_buffer_unmap(depth_proc_buf, &map_out_depth);
        return ret_depth;
      }

      gst_buffer_unmap(depth_proc_buf, &map_out_depth);
    }
    else {
      GST_ELEMENT_ERROR(pad, RESOURCE, FAILED, ("failed to map depth buffer for writing"), (NULL));
      return GST_FLOW_ERROR;
    }

    gst_buffer_unmap(buf, &map_in);
    gst_buffer_unref(buf);
  }
  else {
    GST_ELEMENT_ERROR(pad, RESOURCE, FAILED, ("failed to map incoming buffer for reading"), (NULL));
    return GST_FLOW_ERROR;
  }

  if(ret_color == GST_FLOW_OK && ret_depth == GST_FLOW_OK) {
    GST_DEBUG_OBJECT( demux, "incoming buffer has been demuxed successfully");
    return GST_FLOW_OK;
  }

  return GST_FLOW_ERROR;
}
