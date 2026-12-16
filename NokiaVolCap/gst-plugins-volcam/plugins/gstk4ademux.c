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

#include "gstk4ademux.h"

GST_DEBUG_CATEGORY_STATIC(gst_k4ademux_debug);
#define GST_CAT_DEFAULT gst_k4ademux_debug

/* Filter signals and args */
enum
{
  /* FILL ME */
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
static GstStaticPadTemplate sink_factory =
  GST_STATIC_PAD_TEMPLATE("sink", GST_PAD_SINK, GST_PAD_ALWAYS,
                          GST_STATIC_CAPS(("video/x-raw, "
                                           "format = {(string)ARGB64, (string)Y444_16LE}, "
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

static GstStaticPadTemplate src_body_factory =
  GST_STATIC_PAD_TEMPLATE("src_body", GST_PAD_SRC, GST_PAD_ALWAYS,
                          GST_STATIC_CAPS(("video/x-raw, "
                                           "format = (string)GRAY8, "
                                           "width = (int) [ 1, 2147483647], "
                                           "height = (int) [ 1, 2147483647], "
                                           "framerate = (fraction) { 15, 30}"
                                           ";")));

/* class initialization */
G_DEFINE_TYPE(GstK4ADemux, gst_k4ademux, GST_TYPE_ELEMENT);

static void gst_k4ademux_set_property(GObject *object, guint prop_id, const GValue *value,
                                      GParamSpec *pspec);
static void gst_k4ademux_get_property(GObject *object, guint prop_id, GValue *value,
                                      GParamSpec *pspec);

static gboolean gst_k4ademux_sink_event(GstPad *pad, GstObject *parent, GstEvent *event);
static GstFlowReturn gst_k4ademux_chain(GstPad *pad, GstObject *parent, GstBuffer *buf);

/* GObject vmethod implementations */

/* initialize the plugin's class */
static void gst_k4ademux_class_init(GstK4ADemuxClass *klass)
{
  GObjectClass *gobject_class       = G_OBJECT_CLASS(klass);
  GstElementClass *gstelement_class = GST_ELEMENT_CLASS(klass);

  gobject_class->set_property = gst_k4ademux_set_property;
  gobject_class->get_property = gst_k4ademux_get_property;

  gst_element_class_set_static_metadata(gstelement_class, "Kinect for Azure camera data demuxer", "Demuxer/Video",
                                        "K4A Source Stream Demuxer",
                                        "Lukasz Kondrad <lukasz.kondrad@nokia.com>");

  gst_element_class_add_pad_template(gstelement_class,
                                     gst_static_pad_template_get(&src_color_factory));
  gst_element_class_add_pad_template(gstelement_class,
                                     gst_static_pad_template_get(&src_depth_factory));
  gst_element_class_add_pad_template(gstelement_class,
                                     gst_static_pad_template_get(&src_body_factory));

  gst_element_class_add_pad_template(gstelement_class, gst_static_pad_template_get(&sink_factory));

  GST_DEBUG_CATEGORY_INIT(gst_k4ademux_debug, "k4ademux", 0, "K4A Demux Filter");
}

/* initialize the new element
 * instantiate pads and add them to element
 * set pad calback functions
 * initialize instance structure
 */
static void gst_k4ademux_init(GstK4ADemux *demux)
{
  GST_DEBUG_OBJECT(demux, "Filter Init");

  demux->sinkpad = gst_pad_new_from_static_template(&sink_factory, "sink");
  gst_element_add_pad(GST_ELEMENT(demux), demux->sinkpad);

  demux->srcpad_color = gst_pad_new_from_static_template(&src_color_factory, "src_color");
  gst_element_add_pad(GST_ELEMENT(demux), demux->srcpad_color);

  demux->srcpad_depth = gst_pad_new_from_static_template(&src_depth_factory, "src_depth");
  gst_element_add_pad(GST_ELEMENT(demux), demux->srcpad_depth);

  demux->srcpad_body = gst_pad_new_from_static_template(&src_body_factory, "src_body");
  gst_element_add_pad(GST_ELEMENT(demux), demux->srcpad_body);

  gst_pad_set_event_function(demux->sinkpad, GST_DEBUG_FUNCPTR(gst_k4ademux_sink_event));
  gst_pad_set_chain_function(demux->sinkpad, GST_DEBUG_FUNCPTR(gst_k4ademux_chain));

  demux->caps_color = NULL;
  demux->caps_depth = NULL;
  demux->width      = 0;
  demux->height     = 0;
}

gboolean gst_k4ademux_plugin_init(GstPlugin *plugin)
{
  return gst_element_register(plugin, "k4ademux", GST_RANK_NONE, GST_TYPE_K4ADEMUX);
}

static void gst_k4ademux_set_property(GObject *object, guint prop_id, const GValue *value,
                                      GParamSpec *pspec)
{
  switch(prop_id)
  {
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
    break;
  }
}

static void gst_k4ademux_get_property(GObject *object, guint prop_id, GValue *value,
                                      GParamSpec *pspec)
{
  switch(prop_id)
  {
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
    break;
  }
}

/* GstElement vmethod implementations */

static gboolean set_out_caps(GstK4ADemux *demux, GstCaps *sink_caps)
{
  GstVideoInfo vinfo_in;
  GstVideoInfo vinfo_color;
  GstVideoInfo vinfo_depth;
  GstVideoInfo vinfo_body;


  GST_DEBUG_OBJECT(demux, "Sink caps %" GST_PTR_FORMAT, sink_caps);

  if(demux->caps_color)
  {
    gst_caps_unref(demux->caps_color);
  }

  gst_video_info_from_caps(&vinfo_in, sink_caps);
  gst_video_info_init(&vinfo_color);
  gst_video_info_set_format(&vinfo_color, GST_VIDEO_FORMAT_BGRA, vinfo_in.width, vinfo_in.height);

  vinfo_color.fps_d = vinfo_in.fps_d;
  vinfo_color.fps_n = vinfo_in.fps_n;
  demux->caps_color = gst_video_info_to_caps(&vinfo_color);

  GST_DEBUG_OBJECT(demux, "Created color caps %" GST_PTR_FORMAT, demux->caps_color);
  if(gst_pad_set_caps(demux->srcpad_color, demux->caps_color) == FALSE)
  {
    GST_ERROR_OBJECT(demux, "Failed to create color caps %" GST_PTR_FORMAT, demux->caps_depth);
    return FALSE;
  }

  if(demux->caps_depth)
  {
    gst_caps_unref(demux->caps_depth);
  }

  gst_video_info_init(&vinfo_depth);
  gst_video_info_set_format(&vinfo_depth, GST_VIDEO_FORMAT_GRAY16_LE, vinfo_in.width,
                            vinfo_in.height);
  vinfo_depth.fps_d = vinfo_in.fps_d;
  vinfo_depth.fps_n = vinfo_in.fps_n;
  demux->caps_depth = gst_video_info_to_caps(&vinfo_depth);

  GST_DEBUG_OBJECT(demux, "Created depth caps %" GST_PTR_FORMAT, demux->caps_depth);
  if(gst_pad_set_caps(demux->srcpad_depth, demux->caps_depth) == FALSE)
  {
    GST_ERROR_OBJECT(demux, "Failed to create depth caps %" GST_PTR_FORMAT, demux->caps_depth);
    return FALSE;
  }

  if(demux->caps_body)
  {
    gst_caps_unref(demux->caps_body);
  }

  gst_video_info_init(&vinfo_body);
  gst_video_info_set_format(&vinfo_body, GST_VIDEO_FORMAT_GRAY8, vinfo_in.width,
                            vinfo_in.height);
  vinfo_body.fps_d = vinfo_in.fps_d;
  vinfo_body.fps_n = vinfo_in.fps_n;
  demux->caps_body = gst_video_info_to_caps(&vinfo_body);

  GST_DEBUG_OBJECT(demux, "Created body caps %" GST_PTR_FORMAT, demux->caps_body);
  if(gst_pad_set_caps(demux->srcpad_body, demux->caps_body) == FALSE)
  {
    GST_ERROR_OBJECT(demux, "Failed to create body caps %" GST_PTR_FORMAT, demux->caps_body);
    return FALSE;
  }

  demux->width  = vinfo_in.width;
  demux->height = vinfo_in.height;

  return TRUE;
}

/* this function handles sink events */
static gboolean gst_k4ademux_sink_event(GstPad *pad, GstObject *parent, GstEvent *event)
{
  GstK4ADemux *demux;
  gboolean ret;

  demux = GST_K4ADEMUX(parent);

  GST_LOG_OBJECT(demux, "Received %s event: %" GST_PTR_FORMAT, GST_EVENT_TYPE_NAME(event), event);

  switch(GST_EVENT_TYPE(event))
  {
  case GST_EVENT_CAPS:
  {
    GST_DEBUG_OBJECT(demux, "Event CAPS");
    GstCaps *caps;

    gst_event_parse_caps(event, &caps);
    /* do something with the caps */

    ret = set_out_caps(demux, caps);

    /* and forward */
    ret = gst_pad_event_default(pad, parent, event);
    break;
  }
  default:
    ret = gst_pad_event_default(pad, parent, event);
    break;
  }

  return ret;
}

/* chain function
 * this function does the actual processing
 */
static GstFlowReturn gst_k4ademux_chain(GstPad *pad, GstObject *parent, GstBuffer *buf)
{
  GstK4ADemux *demux;

  demux = GST_K4ADEMUX(parent);

  GST_TRACE_OBJECT(demux, "Chain");

  GstMapInfo map_in;
  GstMapInfo map_out_color;
  GstMapInfo map_out_depth;
  GstMapInfo map_out_body;

  GstFlowReturn ret_color = GST_FLOW_ERROR;
  GstFlowReturn ret_depth = GST_FLOW_ERROR;
  GstFlowReturn ret_body = GST_FLOW_ERROR;

  gsize color_frame_size = (demux->width) * (demux->height) * 4;
  gsize depth_frame_size = (demux->width) * (demux->height) * 2;
  gsize body_frame_size = (demux->width) * (demux->height) * 1;

  if(gst_buffer_map(buf, &map_in, GST_MAP_READ))
  {
    GstBuffer *color_proc_buf = gst_buffer_new_allocate(NULL, color_frame_size, NULL);

    if(!GST_IS_BUFFER(color_proc_buf))
    {
      GST_ERROR_OBJECT(demux, "Error to allocate color buffer");
      gst_buffer_unmap(buf, &map_in);

      return GST_FLOW_ERROR;
    }

    if(gst_buffer_map(color_proc_buf, &map_out_color, (GstMapFlags)(GST_MAP_WRITE)))
    {
      // copying color data
      memcpy(map_out_color.data, map_in.data, color_frame_size);

      GST_BUFFER_PTS(color_proc_buf)       = GST_BUFFER_PTS(buf);
      GST_BUFFER_DTS(color_proc_buf)       = GST_BUFFER_DTS(buf);
      GST_BUFFER_TIMESTAMP(color_proc_buf) = GST_BUFFER_TIMESTAMP(buf);

      ret_color = gst_pad_push(demux->srcpad_color, color_proc_buf);

      if(ret_color != GST_FLOW_OK)
      {
        GST_ERROR_OBJECT(demux, "Error pushing color buffer: %s", gst_flow_get_name(ret_color));
        gst_buffer_unmap(buf, &map_in);
        gst_buffer_unmap(color_proc_buf, &map_out_color);

        return ret_color;
      }

      gst_buffer_unmap(color_proc_buf, &map_out_color);
    }
    else
    {
      GST_ELEMENT_ERROR(pad, RESOURCE, FAILED, ("Failed to map buffer for writing\n"), (NULL));
      return GST_FLOW_ERROR;
    }

    GstBuffer *depth_proc_buf = gst_buffer_new_allocate(NULL, depth_frame_size, NULL);

    if(!GST_IS_BUFFER(depth_proc_buf))
    {
      GST_ERROR_OBJECT(demux, "Error to allocate depth buffer");
      gst_buffer_unmap(buf, &map_in);
      return GST_FLOW_ERROR;
    }

    if(gst_buffer_map(depth_proc_buf, &map_out_depth, (GstMapFlags)(GST_MAP_WRITE)))
    {
      // copying depth data
      memcpy(map_out_depth.data, map_in.data + color_frame_size, depth_frame_size);

      GST_BUFFER_PTS(depth_proc_buf)       = GST_BUFFER_PTS(buf);
      GST_BUFFER_DTS(depth_proc_buf)       = GST_BUFFER_DTS(buf);
      GST_BUFFER_TIMESTAMP(depth_proc_buf) = GST_BUFFER_TIMESTAMP(buf);

      ret_depth = gst_pad_push(demux->srcpad_depth, depth_proc_buf);

      if(ret_depth != GST_FLOW_OK)
      {
        GST_ERROR_OBJECT(demux, "Error pushing depth buffer: %s", gst_flow_get_name(ret_color));
        gst_buffer_unmap(buf, &map_in);
        gst_buffer_unmap(depth_proc_buf, &map_out_depth);
        return ret_depth;
      }

      gst_buffer_unmap(depth_proc_buf, &map_out_depth);
    }
    else
    {
      GST_ELEMENT_ERROR(pad, RESOURCE, FAILED, ("Failed to map buffer for writing\n"), (NULL));
      return GST_FLOW_ERROR;
    }

    // Check if body map AKA segmentation mask in present in incoming buffer
    if (map_in.size >= color_frame_size + depth_frame_size + body_frame_size)
    {
      GstBuffer *body_proc_buf = gst_buffer_new_allocate(NULL, body_frame_size, NULL);

      if(!GST_IS_BUFFER(body_proc_buf))
      {
        GST_ERROR_OBJECT(demux, "Error to allocate body buffer");
        gst_buffer_unmap(buf, &map_in);
        return GST_FLOW_ERROR;
      }

      if(gst_buffer_map(body_proc_buf, &map_out_body, (GstMapFlags)(GST_MAP_WRITE)))
      {
        // copying body data
        memcpy(map_out_body.data, map_in.data + color_frame_size + depth_frame_size, body_frame_size);

        GST_BUFFER_PTS(body_proc_buf)       = GST_BUFFER_PTS(buf);
        GST_BUFFER_DTS(body_proc_buf)       = GST_BUFFER_DTS(buf);
        GST_BUFFER_TIMESTAMP(body_proc_buf) = GST_BUFFER_TIMESTAMP(buf);

        ret_body = gst_pad_push(demux->srcpad_body, body_proc_buf);

        if(ret_body != GST_FLOW_OK)
        {
          GST_ERROR_OBJECT(demux, "Error pushing body buffer: %s", gst_flow_get_name(ret_color));
          gst_buffer_unmap(buf, &map_in);
          gst_buffer_unmap(body_proc_buf, &map_out_body);
          return ret_body;
        }

        gst_buffer_unmap(body_proc_buf, &map_out_body);
      }
      else
      {
        GST_ELEMENT_ERROR(pad, RESOURCE, FAILED, ("Failed to map buffer for writing\n"), (NULL));
        return GST_FLOW_ERROR;
      }
    }

    gst_buffer_unmap(buf, &map_in);
    // TODO NOT SURE ABOUT THIS !!!
    gst_buffer_unref(buf);
  }
  else
  {
    GST_ELEMENT_ERROR(pad, RESOURCE, FAILED, ("Failed to map buffer for reading"), (NULL));
    return GST_FLOW_ERROR;
  }

  if(ret_color == GST_FLOW_OK && ret_depth == GST_FLOW_OK)
  {
    return GST_FLOW_OK;
  }

  return GST_FLOW_ERROR;
}
