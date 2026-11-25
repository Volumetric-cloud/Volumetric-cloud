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
#include <iostream>
#include <gst/video/video.h>
#include "atlas-decoder.h"

GST_DEBUG_CATEGORY_STATIC (gst_plugin_atlasdec_debug);
#define GST_CAT_DEFAULT gst_plugin_atlasdec_debug

constexpr auto SIZE_FIELD_LEN = 4;
constexpr auto UNIT_SIZE_PRECISION_BYTES_MINUS1 = SIZE_FIELD_LEN - 1;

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
    GST_STATIC_CAPS("video/x-atlas, stream-format = (string) { v3cg, v3ag },"
        "alignment = (string)au; ")
);

static GstStaticPadTemplate src_factory = GST_STATIC_PAD_TEMPLATE("src",
    GST_PAD_SRC,
    GST_PAD_ALWAYS,
    GST_STATIC_CAPS("ANY")
);

#define gst_plugin_atlasdec_parent_class parent_class
G_DEFINE_TYPE(GstPluginAtlasDec, gst_plugin_atlasdec, GST_TYPE_ELEMENT);

static void gst_plugin_atlasdec_set_property (GObject * object,
    guint prop_id, const GValue * value, GParamSpec * pspec);
static void gst_plugin_atlasdec_get_property (GObject * object,
    guint prop_id, GValue * value, GParamSpec * pspec);

static gboolean gst_plugin_atlasdec_sink_event (GstPad * pad,
    GstObject * parent, GstEvent * event);
static GstFlowReturn gst_plugin_atlasdec_chain (GstPad * pad,
    GstObject * parent, GstBuffer * buf);


/* initialize the plugin's class */
static void gst_plugin_atlasdec_class_init(GstPluginAtlasDecClass *klass)
{
  GObjectClass *gobject_class;
  GstElementClass *gstelement_class;

  gobject_class = (GObjectClass *) klass;
  gstelement_class = (GstElementClass *) klass;

  gobject_class->set_property = gst_plugin_atlasdec_set_property;
  gobject_class->get_property = gst_plugin_atlasdec_get_property;

  gst_element_class_set_details_simple (gstelement_class,
      "Atlas Decapsulator",
      "Effect/Video",
      "Decapsulate atlas Data", "Sudarshan Bisht <sudarshan.bisht@nokia.com>");

  gst_element_class_add_pad_template(gstelement_class, gst_static_pad_template_get(&src_factory));
  gst_element_class_add_pad_template(gstelement_class, gst_static_pad_template_get(&sink_factory));

  GST_DEBUG_CATEGORY_INIT(gst_plugin_atlasdec_debug, "atlas-decap", 0, "Atlas decapsulator plugin");
}

/* initialize the new element
 * instantiate pads and add them to element
 * set pad callback functions
 * initialize instance structure
 */
static void gst_plugin_atlasdec_init(GstPluginAtlasDec *atlasdec)
{
  atlasdec->sinkpad = gst_pad_new_from_static_template(&sink_factory, "sink");
  gst_pad_set_event_function (atlasdec->sinkpad,
      GST_DEBUG_FUNCPTR (gst_plugin_atlasdec_sink_event));
  gst_pad_set_chain_function (atlasdec->sinkpad,
      GST_DEBUG_FUNCPTR (gst_plugin_atlasdec_chain));
  GST_PAD_SET_PROXY_CAPS (atlasdec->sinkpad);
  gst_element_add_pad (GST_ELEMENT (atlasdec), atlasdec->sinkpad);

  atlasdec->srcpad = gst_pad_new_from_static_template(&src_factory, "src");
  GST_PAD_SET_PROXY_CAPS (atlasdec->srcpad);
  gst_element_add_pad (GST_ELEMENT (atlasdec), atlasdec->srcpad);

  atlasdec->atlas_asps = (GstAtlasASPS*)g_malloc(sizeof(GstAtlasASPS));
  memset(atlasdec->atlas_asps, 0, sizeof(GstAtlasASPS));

  atlasdec->atlas_afps = (GstAtlasAFPS*)g_malloc(sizeof(GstAtlasAFPS));
  memset(atlasdec->atlas_afps, 0, sizeof(GstAtlasAFPS));

  atlasdec->atlas_tile = (GstAtlasTile*)g_malloc(sizeof(GstAtlasTile));
  memset(atlasdec->atlas_tile, 0, sizeof(GstAtlasTile));

  atlasdec->aspsV = std::vector<AtlasSequenceParameterSetRBSP>(1);
  atlasdec->afpsV = std::vector<AtlasFrameParameterSetRBSP>(1);
  atlasdec->atlV = std::vector<AtlasTileLayerRBSP>(1);
}

static void gst_plugin_atlasdec_set_property (GObject * object, guint prop_id,
    const GValue * value, GParamSpec * pspec)
{
  GstPluginAtlasDec *atlasdec = GST_PLUGIN_ATLASDEC(object);

  switch (prop_id) {
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (atlasdec, prop_id, pspec);
      break;
  }
}

static void gst_plugin_atlasdec_get_property (GObject * object, guint prop_id,
    GValue * value, GParamSpec * pspec)
{
  GstPluginAtlasDec *atlasdec = GST_PLUGIN_ATLASDEC(object);

  switch (prop_id) {
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (atlasdec, prop_id, pspec);
      break;
  }
}

/* this function handles sink events */
static gboolean gst_plugin_atlasdec_sink_event (GstPad * pad, GstObject * parent, GstEvent * event)
{
  GstPluginAtlasDec *atlasdec;
  gboolean ret= TRUE;

  atlasdec = GST_PLUGIN_ATLASDEC(parent);

  GST_LOG_OBJECT (atlasdec, "Received %s event: %" GST_PTR_FORMAT, GST_EVENT_TYPE_NAME (event), event);

  switch (GST_EVENT_TYPE (event)) {
    case GST_EVENT_CAPS:
    {
      ret = gst_pad_event_default (pad, parent, event);
      break;
    }
    case GST_EVENT_EOS:
    {
      atlasdec->aspsV.clear();
      atlasdec->afpsV.clear();
      atlasdec->atlV.clear();

      g_free(atlasdec->atlas_asps);
      g_free(atlasdec->atlas_afps);
      g_free(atlasdec->atlas_tile);

      ret = gst_pad_event_default(pad, parent, event);
      break;
    }
    default:
      ret = gst_pad_event_default (pad, parent, event);
      break;
  }
  return ret;
}

static gint getNalUnitSize(guint8* data, guint index)
{
    return data[index + 0] << 24 | data[index + 1] << 16 | data[index + 2] << 8 | data[index + 3];
}

static void handleNalAsps(GstPluginAtlasDec* atlasdec, const NalUnit& nal_unit)
{
    std::istringstream asps_rbsp_stream(nal_unit.rbsp());
    const auto asps_rbsp = AtlasSequenceParameterSetRBSP::decodeFrom(asps_rbsp_stream);

    // fill the only the non-zero values
    atlasdec->atlas_asps->asps_frame_width = asps_rbsp.asps_frame_width();
    atlasdec->atlas_asps->asps_frame_height = asps_rbsp.asps_frame_height();
    atlasdec->atlas_asps->asps_geometry_3d_bit_depth_minus1 = asps_rbsp.asps_geometry_3d_bit_depth_minus1();
    atlasdec->atlas_asps->asps_num_ref_atlas_frame_lists_in_asps = asps_rbsp.asps_num_ref_atlas_frame_lists_in_asps();
    atlasdec->atlas_asps->asps_extension_present_flag = asps_rbsp.asps_extension_present_flag();
    atlasdec->atlas_asps->asps_miv_extension_present_flag = asps_rbsp.asps_miv_extension_present_flag();
    atlasdec->atlas_asps->asme.asme_embedded_occupancy_enabled_flag = asps_rbsp.asps_miv_extension().asme_embedded_occupancy_enabled_flag();
    atlasdec->atlas_asps->asme.asme_depth_occ_threshold_flag = asps_rbsp.asps_miv_extension().asme_depth_occ_threshold_flag();

    atlasdec->aspsV.erase(atlasdec->aspsV.begin(), atlasdec->aspsV.end());
    atlasdec->aspsV.insert(atlasdec->aspsV.begin(), asps_rbsp);
}

static void handleNalAfps(GstPluginAtlasDec* atlasdec, const NalUnit& nal_unit)
{
    std::istringstream afps_rbsp_stream(nal_unit.rbsp());
    const auto afps_rbsp = AtlasFrameParameterSetRBSP::decodeFrom(afps_rbsp_stream, atlasdec->aspsV);

    // fill the only the non-zero values
    atlasdec->atlas_afps->afti.afti_single_tile_in_atlas_frame_flag = afps_rbsp.atlas_frame_tile_information().afti_single_tile_in_atlas_frame_flag();

    atlasdec->afpsV.erase(atlasdec->afpsV.begin(), atlasdec->afpsV.end());
    atlasdec->afpsV.insert(atlasdec->afpsV.begin(), afps_rbsp);
}

static void handleNalAtl(GstPluginAtlasDec* atlasdec, const NalUnit& nal_unit)
{
    std::istringstream atl_rbsp_stream(nal_unit.rbsp());

    const auto atl_rbsp = AtlasTileLayerRBSP::decodeFrom(atl_rbsp_stream, atlasdec->nal_unit_header, atlasdec->aspsV, atlasdec->afpsV);

    atlasdec->atlV.erase(atlasdec->atlV.begin(), atlasdec->atlV.end());
    atlasdec->atlV.insert(atlasdec->atlV.begin(), atl_rbsp);

    // fill the only the non-zero values
    atlasdec->atlas_tile->atlas_tile_header.ath_id = static_cast<guint16>(atl_rbsp.atlas_tile_header().ath_type());
    atlasdec->atlas_tile->atlas_tile_header.ath_ref_atlas_frame_list_asps_flag = atl_rbsp.atlas_tile_header().ath_ref_atlas_frame_list_asps_flag();

    atlasdec->atlas_tile->atlas_tile_data.num_patches = atl_rbsp.atlas_tile_data_unit().atduTotalNumberOfPatches();

    for (int i = 0; i < atlasdec->atlas_tile->atlas_tile_data.num_patches; i++)
    {
        atlasdec->atlas_tile->atlas_tile_data.patches[i].pdu_2d_pos_x = atl_rbsp.atlas_tile_data_unit().patch_information_data(i).patch_data_unit().pdu_2d_pos_x();
        atlasdec->atlas_tile->atlas_tile_data.patches[i].pdu_2d_pos_y = atl_rbsp.atlas_tile_data_unit().patch_information_data(i).patch_data_unit().pdu_2d_pos_y();
        atlasdec->atlas_tile->atlas_tile_data.patches[i].pdu_2d_size_x_minus1 = atl_rbsp.atlas_tile_data_unit().patch_information_data(i).patch_data_unit().pdu_2d_size_x_minus1();
        atlasdec->atlas_tile->atlas_tile_data.patches[i].pdu_2d_size_y_minus1 = atl_rbsp.atlas_tile_data_unit().patch_information_data(i).patch_data_unit().pdu_2d_size_y_minus1();
        atlasdec->atlas_tile->atlas_tile_data.patches[i].pdu_3d_offset_u = atl_rbsp.atlas_tile_data_unit().patch_information_data(i).patch_data_unit().pdu_3d_offset_u();
        std::stringstream stream;
        stream << atl_rbsp.atlas_tile_data_unit().patch_information_data(i).patch_data_unit().pdu_projection_id();
        atlasdec->atlas_tile->atlas_tile_data.patches[i].pdu_projection_id = std::stoi(stream.str());
    }
}

static gint decodeNalUnit(GstPluginAtlasDec* atlasdec, guint8* data, guint index, guint64 len)
{
    gint lenNalUnit = 1+SIZE_FIELD_LEN + len;
    guint8* dataNalUnit = (guint8*)g_malloc(lenNalUnit);
    memset(&dataNalUnit[0], UNIT_SIZE_PRECISION_BYTES_MINUS1 << 5, 1); //atlas bitstream does not contain it, so hardcoded
    memcpy(&dataNalUnit[1], data + index, lenNalUnit-1);


#if 0
    printf ("NAL unit data: ");
    for (int i = 0; i < lenNalUnit-1; i++)
        printf("%x ", dataNalUnit[i+1]);
    printf("\n");
#endif

    const auto bytes = std::string(dataNalUnit, dataNalUnit + lenNalUnit);
    g_free(dataNalUnit); // freed after being used
    std::istringstream sample_stream_nal_stream(bytes);

    const auto sample_stream_nal_header = SampleStreamNalHeader::decodeFrom(sample_stream_nal_stream);
    //printf("NAL unit header size %d\n", sample_stream_nal_header.ssnh_unit_size_precision_bytes_minus1() + 1);

    const auto sample_stream_nal_unit = SampleStreamNalUnit::decodeFrom(sample_stream_nal_stream, sample_stream_nal_header);
    //std::cout << "Nal unit payload size " << sample_stream_nal_unit.ssnu_nal_unit_size() << std::endl;

    if (sample_stream_nal_unit.ssnu_nal_unit_size() != len)
    {
        printf("Error with ssnu_nal_unit_size \n");
        return 0;
    }

    std::istringstream ssnu_nal_unit_stream(sample_stream_nal_unit.ssnu_nal_unit());
    const auto nal_unit = NalUnit::decodeFrom(ssnu_nal_unit_stream, sample_stream_nal_unit.ssnu_nal_unit_size());

    if (sample_stream_nal_unit.ssnu_nal_unit_size() != nal_unit.size())
    {
        printf("Error with nal_unit.size \n");
        return 0;
    }

    switch (nal_unit.nal_unit_header().nal_unit_type())
    {
    case NalUnitType::NAL_ASPS:
        //printf("NAL_ASPS\n");
        handleNalAsps(atlasdec, nal_unit);

        break;
    case NalUnitType::NAL_AFPS:
        //printf("NAL_AFPS\n");
        handleNalAfps(atlasdec, nal_unit);
        break;

    case NalUnitType::NAL_IDR_N_LP:
        //printf("NAL_IDR_N_LP\n");
        atlasdec->nal_unit_header = nal_unit.nal_unit_header();
        handleNalAtl(atlasdec, nal_unit);
        break;

    default:
        //printf("Error: No valid NalUnitType found\n");
        break;
    }

    return lenNalUnit -1;
}

void debug_print_syntax(GstPluginAtlasDec* atlasdec)
{
    std::cout << " \n\n -------- ASPS  ---------\n";
    std::stringstream debug1;
    debug1 << atlasdec->aspsV.front();
    std::cout << debug1.str();
    debug1.flush();
    std::cout << " --------------------------------\n ";

    std::cout << " \n\n -------- AFPS  ---------\n";
    std::stringstream debug2;
    debug2 << atlasdec->afpsV.front();
    std::cout << debug2.str();
    debug2.flush();
    std::cout << " --------------------------------\n ";

    std::cout << " \n\n -------- ATL  ---------\n";
    std::stringstream debug3;
    debug3 << atlasdec->atlV.front();
    std::cout << debug3.str();
    debug3.flush();
    std::cout << " --------------------------------\n ";
}

GstFlowReturn push_atlas_data(GstPluginAtlasDec* atlasdec, GstBuffer *in_buf)
{
    GstFlowReturn ret = GST_FLOW_ERROR;
    GstBuffer* out_buf = gst_buffer_new_and_alloc(sizeof(GstAtlasASPS) + sizeof(GstAtlasAFPS) + sizeof(GstAtlasTile));
    GstMapInfo out_map;

    if (gst_buffer_map(out_buf, &out_map, (GstMapFlags)(GST_MAP_READWRITE)))
    {
        memcpy(out_map.data, atlasdec->atlas_asps, sizeof(GstAtlasASPS));
        memcpy(out_map.data + sizeof(GstAtlasASPS), atlasdec->atlas_afps, sizeof(GstAtlasAFPS));
        memcpy(out_map.data + sizeof(GstAtlasASPS) + sizeof(GstAtlasAFPS), atlasdec->atlas_tile, sizeof(GstAtlasTile));

        GST_BUFFER_PTS(out_buf) = GST_BUFFER_PTS(in_buf);
        GST_BUFFER_DTS(out_buf) = GST_BUFFER_DTS(in_buf);
        GST_BUFFER_TIMESTAMP(out_buf) = GST_BUFFER_TIMESTAMP(in_buf);

        ret = gst_pad_push(atlasdec->srcpad, out_buf);

        gst_buffer_unmap(out_buf, &out_map);
    }

    return ret;
}

/* chain function
 * this function does the actual processing
 */
static GstFlowReturn gst_plugin_atlasdec_chain(GstPad *pad, GstObject *parent, GstBuffer *in_buf)
{
  GstFlowReturn ret = GST_FLOW_ERROR;
  GstPluginAtlasDec* atlasdec;
  atlasdec = GST_PLUGIN_ATLASDEC(parent);
  guint64 asps_len = 0;
  guint64 afps_len = 0;
  guint64 atl_len = 0;
  gint read_index = 0;

  GstMapInfo in_map;
  if (gst_buffer_map(in_buf, &in_map, GST_MAP_READ))
  {
#if 0
      std::cout << "Atlas bitstream size : " << gst_buffer_get_size(in_buf)  << "\n";
      std::cout << "Atlas bitstream data : ";
      for (int i = 0; i < gst_buffer_get_size(in_buf); i++)
          printf("%x ", in_map.data[i]);
      std::cout << "\n";
#endif

      // Decode ASPS
      asps_len = getNalUnitSize(in_map.data, read_index);
      //printf("asps len %d\n", asps_len);
      read_index += decodeNalUnit(atlasdec, in_map.data, read_index, asps_len);

      // Decode AFPS
      afps_len = getNalUnitSize(in_map.data, read_index);
      //printf("afps len %d\n", afps_len);
      read_index += decodeNalUnit(atlasdec, in_map.data, read_index, afps_len);

      // Decode ATL
      atl_len = getNalUnitSize(in_map.data, read_index);
      //printf("atl len %d\n", atl_len);
      read_index += decodeNalUnit(atlasdec, in_map.data, read_index, atl_len);

#if 0
      debug_print_syntax(atlasdec);
#endif

      ret = push_atlas_data(atlasdec, in_buf);

  }
  else
  {
      ret = GST_FLOW_ERROR;
  }

  return ret;
}
