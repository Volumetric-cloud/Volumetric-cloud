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

#include <gst/gst.h>
#include <iostream>
#include "atlas-encap.h"

GST_DEBUG_CATEGORY_STATIC (gst_atlas_encap_debug);
#define GST_CAT_DEFAULT gst_atlas_encap_debug
#define gst_atlas_encap_parent_class parent_class
G_DEFINE_TYPE(GstAtlasEncap, gst_atlas_encap, GST_TYPE_AGGREGATOR);

constexpr auto MAX_PATCH_INFO_DATA = 1024;

enum
{
    PROP_0,
    PROP_TEST_FLAG,
};


/* the capabilities of the inputs and outputs.
 *
 * describe the real formats here.
 */
static GstStaticPadTemplate sink_factory = GST_STATIC_PAD_TEMPLATE ("sink_%u",
    GST_PAD_SINK,
    GST_PAD_REQUEST,
    GST_STATIC_CAPS ("ANY")
    );

static GstStaticPadTemplate src_factory = GST_STATIC_PAD_TEMPLATE ("src",
    GST_PAD_SRC,
    GST_PAD_ALWAYS,
    GST_STATIC_CAPS("video/x-atlas, stream-format=(string)v3cg, "
        "alignment=(string)au; "));

static void
gst_atlas_encap_finalize(GObject * object);

static void
gst_atlas_encap_set_property (GObject * object, guint prop_id,
                                    const GValue * value, GParamSpec * pspec);
static void
gst_atlas_encap_get_property (GObject * object, guint prop_id,
                                    GValue * value, GParamSpec * pspec);
static GstPad*
gst_atlas_encap_request_new_pad(GstElement * element, GstPadTemplate * templ,
                                    const gchar* req_name, const GstCaps * caps);
static void
gst_atlas_encap_release_pad(GstElement * element, GstPad* pad);

static gboolean
gst_atlas_encap_sink_event(GstAggregator* agg, GstAggregatorPad* aggpad,
                                GstEvent* event);

static GstFlowReturn
gst_atlas_encap_update_src_caps(GstAggregator* agg, GstCaps* caps, GstCaps** ret);

static GstFlowReturn
gst_atlas_encap_aggregate(GstAggregator * agg, gboolean timeout);

static void
gst_atlas_encap_class_init(GstAtlasEncapClass* klass)
{
    GObjectClass* gobject_class;
    GstElementClass* gstelement_class;
    GstAggregatorClass* aggregator_class;

    gobject_class = (GObjectClass*)klass;
    gstelement_class = (GstElementClass*)klass;
    aggregator_class = (GstAggregatorClass*)klass;

    gobject_class->finalize = gst_atlas_encap_finalize;
    gobject_class->set_property = gst_atlas_encap_set_property;
    gobject_class->get_property = gst_atlas_encap_get_property;

    gst_element_class_set_details_simple(gstelement_class,
        "Atlas Encapsulator",
        "Effect/Metadata",
        "Encapsulate patch data units into atlas",
        "Sudarshan Bisht <sudarshan.bisht@nokia.com>");

    g_object_class_install_property(
        gobject_class, PROP_TEST_FLAG,
        g_param_spec_int(
        "test-flag", "Flag for testing", "Send static patch", 0, 1, 0,
        (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

    gst_element_class_add_static_pad_template_with_gtype(gstelement_class,
        &sink_factory, GST_TYPE_AGGREGATOR_PAD);
    gst_element_class_add_static_pad_template_with_gtype(gstelement_class,
        &src_factory, GST_TYPE_AGGREGATOR_PAD);

    gstelement_class->request_new_pad = GST_DEBUG_FUNCPTR(gst_atlas_encap_request_new_pad);
    gstelement_class->release_pad = GST_DEBUG_FUNCPTR(gst_atlas_encap_release_pad);

    aggregator_class->sink_event = GST_DEBUG_FUNCPTR(gst_atlas_encap_sink_event);
    aggregator_class->update_src_caps = gst_atlas_encap_update_src_caps;
    aggregator_class->aggregate = gst_atlas_encap_aggregate;

    GST_DEBUG_CATEGORY_INIT(gst_atlas_encap_debug, "atlas-encap", 0, "Atlas encapsulator plugin");

}

static void
gst_atlas_encap_init(GstAtlasEncap* atlas_encap)
{
    atlas_encap->sinkpad_count = 0;
    atlas_encap->patch_information_data_index = 0;

    // 23090-12 restrictions:
    //   * asps_long_term_ref_atlas_frames_flag == 0
    //   * afps_raw_3d_offset_bit_count_explicit_mode_flag == 0
    //   * ath_type in { I_TILE, SKIP_TILE }
    //
    // Limitations of the implementation:
    //   * asps_num_ref_atlas_frame_lists_in_asps == 1
    //   * ath_ref_atlas_frame_list_asps_flag == 1

    atlas_encap->aspsV = std::vector<AtlasSequenceParameterSetRBSP>(1);
    atlas_encap->aspsV.front()
        .asps_geometry_3d_bit_depth_minus1(14) // FIXME:
        .asps_miv_extension()
        .asme_depth_occ_threshold_flag(true);
    atlas_encap->aspsV.front().asps_num_ref_atlas_frame_lists_in_asps(1); // Required

    atlas_encap->afpsV = std::vector<AtlasFrameParameterSetRBSP>(1);

    atlas_encap->ath = AtlasTileHeader{};
    atlas_encap->ath.ath_type(AthType::I_TILE).ath_ref_atlas_frame_list_asps_flag(true);

    atlas_encap->atlas_tile_data_unit = AtlasTileDataUnit{};
    atlas_encap->atlas_tile_layer_rbsp = AtlasTileLayerRBSP{};

    atlas_encap->nal_unit_header = NalUnitHeader{ NalUnitType::NAL_IDR_N_LP, 0, 1 };

    atlas_encap->asps_sample_stream = std::vector<std::stringstream>(1);
    atlas_encap->afps_sample_stream = std::vector<std::stringstream>(1);
    atlas_encap->nal_sample_stream = std::vector<std::stringstream>(1);
    atlas_encap->nal_stream = std::vector<std::stringstream>(1);
    atlas_encap->rbsp_stream = std::vector<std::stringstream>(1);

    atlas_encap->atlas_tile_data = (GstAtlasTileData*)g_malloc(sizeof(GstAtlasTileData));
    memset(atlas_encap->atlas_tile_data, 0, sizeof(GstAtlasTileData));

    atlas_encap->width = 0;
    atlas_encap->height = 0;
    atlas_encap->grid_size = 1;
}

static void
gst_atlas_encap_finalize(GObject* object)
{
    G_OBJECT_CLASS(parent_class)->finalize(object);
}

static void
gst_atlas_encap_set_property(GObject* object, guint prop_id,
    const GValue* value, GParamSpec* pspec)
{
    GstAtlasEncap* atlas_encap = GST_ATLAS_ENCAP(object);

    switch (prop_id) {
    case PROP_TEST_FLAG:
        atlas_encap->test_flag = g_value_get_int(value);
        break;
    default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
        break;
    }
}

static void
gst_atlas_encap_get_property(GObject* object, guint prop_id,
    GValue* value, GParamSpec* pspec)
{
    GstAtlasEncap* atlas_encap = GST_ATLAS_ENCAP(object);

    switch (prop_id) {
    case PROP_TEST_FLAG:
        g_value_set_int(value, atlas_encap->test_flag);
        break;
    default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
        break;
    }
}

static GstPad*
gst_atlas_encap_request_new_pad(GstElement* element,
    GstPadTemplate* templ, const gchar* req_name, const GstCaps* caps)
{
    GstElementClass* klass = GST_ELEMENT_GET_CLASS(element);
    GstAggregatorPad* agg_pad;
    GstAtlasEncap* atlas_encap = GST_ATLAS_ENCAP(element);
    gint pad_id;

    if (templ == gst_element_class_get_pad_template(klass, "sink_%u")) {

        if (req_name != NULL && sscanf(req_name, "sink_%u", &pad_id) == 1) {
            req_name = g_strdup(req_name);
        }
        else {
            req_name = g_strdup_printf("sink_%u", atlas_encap->sinkpad_count++);
        }
    }
    //std::cout << "Created pad:" << req_name << "\n";

    agg_pad = (GstAggregatorPad*)GST_ELEMENT_CLASS(parent_class)->request_new_pad(element,
        templ, req_name, caps);

    if(req_name)
        g_free((void*)req_name);

    return GST_PAD(agg_pad);
}

static void
gst_atlas_encap_release_pad(GstElement* element, GstPad* pad)
{
    /* Take a ref to the pad so we can clean it up after removing it from the element */
    pad = (GstPad*)gst_object_ref(pad);

    /* Do aggregate level cleanup */
    GST_ELEMENT_CLASS(parent_class)->release_pad(element, pad);

    gst_object_unref(pad);
}

static gboolean
gst_atlas_encap_sink_event(GstAggregator* agg,
    GstAggregatorPad* aggpad, GstEvent* event)
{
    GstAtlasEncap* atlas_encap = GST_ATLAS_ENCAP(agg);
    //GstAggregatorPad* aaggpad = GST_AGGREGATOR_PAD(aggpad);
    gboolean res = TRUE;

    switch (GST_EVENT_TYPE(event)) {
    case GST_EVENT_EOS:
    {
        atlas_encap->aspsV.clear();
        atlas_encap->aspsV.shrink_to_fit();
        atlas_encap->afpsV.clear();
        atlas_encap->afpsV.shrink_to_fit();
        atlas_encap->asps_sample_stream .clear();
        atlas_encap->asps_sample_stream.shrink_to_fit();
        atlas_encap->afps_sample_stream.clear();
        atlas_encap->afps_sample_stream.shrink_to_fit();
        atlas_encap->nal_sample_stream.clear();
        atlas_encap->nal_sample_stream.shrink_to_fit();
        atlas_encap->nal_stream.clear();
        atlas_encap->nal_stream.shrink_to_fit();
        atlas_encap->rbsp_stream.clear();
        atlas_encap->rbsp_stream.shrink_to_fit();

        g_free(atlas_encap->atlas_tile_data);
        atlas_encap->atlas_tile_data = NULL;
        break;
    }
    case GST_EVENT_CAPS:
    {
        GstCaps* caps;
        gst_event_parse_caps(event, &caps);
        GstVideoInfo vinfo_in;
        gst_video_info_from_caps(&vinfo_in, caps);

        atlas_encap->width = vinfo_in.width;
        atlas_encap->height = vinfo_in.height;

        //printf("\n atlas-encap : width %d, height %d\n", vinfo_in.width, vinfo_in.height);

        break;
    }
    case GST_EVENT_CUSTOM_DOWNSTREAM:
    {
        //This plugin needs to know about grid size info from upstream plugin
        const GstStructure* s_in = gst_event_get_structure(event);
        if (s_in != NULL && gst_structure_has_name(s_in, "depth-split-info"))
        {
            gst_structure_get_int(s_in, "downsample-left", &atlas_encap->grid_size);
            //printf("\n atlas-encap : grid size : %d\n", atlas_encap->grid_size);
        }
        break;
    }
    default:
        break;
    }
    if (event != NULL)
        res = GST_AGGREGATOR_CLASS(parent_class)->sink_event(agg, aggpad,
            event);

    return res;
}

void
reset_streams(GstAtlasEncap* atlas_encap)
{
    std::stringstream temp1;
    atlas_encap->asps_sample_stream.front().swap(temp1);
    std::stringstream temp2;
    atlas_encap->afps_sample_stream.front().swap(temp2);
    std::stringstream temp3;
    atlas_encap->nal_sample_stream.front().swap(temp3);
    std::stringstream temp4;
    atlas_encap->nal_stream.front().swap(temp4);
    std::stringstream temp5;
    atlas_encap->rbsp_stream.front().swap(temp5);
}

void
push_atlas_bitstream(GstAtlasEncap* atlas_encap, GstClockTime pts, GstClockTime dts, GstClockTime ts)
{
    std::stringstream sample_stream;
    sample_stream << atlas_encap->asps_sample_stream.front().str().substr(1, atlas_encap->asps_sample_stream.front().str().size())
                  << atlas_encap->afps_sample_stream.front().str().substr(1, atlas_encap->afps_sample_stream.front().str().size())
                  << atlas_encap->nal_sample_stream.front().str().substr(1, atlas_encap->nal_sample_stream.front().str().size()); // neglect first byte as atlas bitstream does not contain it

    GstBuffer* out_buf = gst_buffer_new_allocate(NULL, sample_stream.str().size(), NULL);
    GstMapInfo out_map;

    if (gst_buffer_map(out_buf, &out_map, (GstMapFlags)(GST_MAP_READWRITE)))
    {
        memcpy(out_map.data, (guint8*)sample_stream.str().c_str(), sample_stream.str().size());

#if 0
        std::cout << "\n Atlas bitstream size : " << sample_stream.str().size();
        std::cout << "\n Atlas bitstream data : ";
        for (int i = 0; i < sample_stream.str().size(); i++)
            printf("%x ", out_map.data[i]);
        std::cout << "\n";
#endif

        GST_BUFFER_PTS(out_buf) = pts;
        GST_BUFFER_DTS(out_buf) = dts;
        GST_BUFFER_TIMESTAMP(out_buf) = ts;

        gst_aggregator_finish_buffer(GST_AGGREGATOR(atlas_encap), out_buf);

        gst_buffer_unmap(out_buf, &out_map);
    }
}

void
debug_print_syntax(GstAtlasEncap* atlas_encap)
{
    std::cout << " \n\n -------- ASPS Syntax ---------\n";
    std::stringstream debug1;
    debug1 << atlas_encap->aspsV.front();
    std::cout << debug1.str();
    debug1.flush();
    std::cout << " --------------------------------\n ";

    std::cout << " \n -------- AFPS Syntax ---------\n";
    std::stringstream debug2;
    debug2 << atlas_encap->afpsV.front();
    std::cout << debug2.str();
    debug2.flush();
    std::cout << "  --------------------------------\n ";

    std::cout << " \n -------- NAL Syntax --------- \n";
    std::stringstream debug3;
    //debug3 << atlas_encap->nal_unit;
    std::cout << debug3.str();
    debug3.flush();
    std::cout << " --------------------------------\n ";

    std::cout << " \n --- Atlas Tile Layer RBSP ---\n";
    std::stringstream debug4;
    debug4 << atlas_encap->atlas_tile_layer_rbsp;
    std::cout << debug4.str();
    debug4.flush();
    std::cout << " --------------------------------\n ";
}

void
encode_asps_sample_stream_nal_unit(GstAtlasEncap* atlas_encap)
{
    // ASPS NAL Unit
    const auto asps_nal_unit_header = NalUnitHeader{ NalUnitType::NAL_ASPS, 0, 1 };
    std::stringstream asps_stream;
    atlas_encap->aspsV.front().encodeTo(asps_stream);
    const auto asps_nal_unit = NalUnit{ asps_nal_unit_header, asps_stream.str() };
    std::stringstream asps_nal_stream;
    asps_nal_unit.encodeTo(asps_nal_stream);

    SampleStreamNalHeader asps_sample_stream_nal_header{ 3 }; // 4 byte for size
    asps_sample_stream_nal_header.encodeTo(atlas_encap->asps_sample_stream.front());
    SampleStreamNalUnit asps_sample_stream_nal_unit{ asps_nal_stream.str() };
    asps_sample_stream_nal_unit.encodeTo(atlas_encap->asps_sample_stream.front(), asps_sample_stream_nal_header);
}

void
encode_afps_sample_stream_nal_unit(GstAtlasEncap* atlas_encap)
{
    // AFPS NAL Unit
    const auto afps_nal_unit_header = NalUnitHeader{ NalUnitType::NAL_AFPS, 0, 1 };
    std::stringstream afps_stream;
    atlas_encap->afpsV.front().encodeTo(afps_stream, atlas_encap->aspsV);
    const auto afps_nal_unit = NalUnit{ afps_nal_unit_header, afps_stream.str() };
    std::stringstream afps_nal_stream;
    afps_nal_unit.encodeTo(afps_nal_stream);

    SampleStreamNalHeader afps_sample_stream_nal_header{ 3 }; // 4 byte for size
    afps_sample_stream_nal_header.encodeTo(atlas_encap->afps_sample_stream.front());
    SampleStreamNalUnit afps_sample_stream_nal_unit{ afps_nal_stream.str() };
    afps_sample_stream_nal_unit.encodeTo(atlas_encap->afps_sample_stream.front(), afps_sample_stream_nal_header);
}

// D.2 Sample stream NAL unit
void
encode_sample_stream_nal_unit(GstAtlasEncap* atlas_encap)
{
    SampleStreamNalHeader sample_stream_nal_header{ 3 }; // 4 byte for size
    sample_stream_nal_header.encodeTo(atlas_encap->nal_sample_stream.front());
    SampleStreamNalUnit sample_stream_nal_unit{ atlas_encap->nal_stream.front().str() };
    sample_stream_nal_unit.encodeTo(atlas_encap->nal_sample_stream.front(), sample_stream_nal_header);
}

// 8.3.5 NAL unit
void
encode_nal_unit(GstAtlasEncap* atlas_encap)
{
    auto nal_unit = NalUnit{ atlas_encap->nal_unit_header, atlas_encap->rbsp_stream.front().str() };
    nal_unit.encodeTo(atlas_encap->nal_stream.front());
}

void
encode_atlas_tile_layer_rbsp(GstAtlasEncap* atlas_encap)
{
    atlas_encap->atlas_tile_layer_rbsp.encodeTo(atlas_encap->rbsp_stream.front(), atlas_encap->nal_unit_header, atlas_encap->aspsV, atlas_encap->afpsV);
    atlas_encap->atlas_tile_layer_rbsp = {};
}

// 8.3.6 Raw byte sequence payloads
void
build_atlas_tile_layer_rbsp(GstAtlasEncap* atlas_encap)
{
    atlas_encap->atlas_tile_layer_rbsp.atlas_tile_header() = atlas_encap->ath;
    atlas_encap->atlas_tile_layer_rbsp.atlas_tile_data_unit() = atlas_encap->atlas_tile_data_unit;
}

// 8.3.6.1 Atlas sequence parameter set RBSP
void
build_atlas_seq_param_set_rbsp(GstAtlasEncap* atlas_encap)
{
    atlas_encap->aspsV.front().asps_frame_width(atlas_encap->width /** atlas_encap->grid_size*/); // FixMe: multiply with grid size to get original width?
    atlas_encap->aspsV.front().asps_frame_height(atlas_encap->height /** atlas_encap->grid_size*/); // FixMe: multiply with grid size to get original height?
}

// 8.3.7 Atlas tile data unit syntax
GstFlowReturn
build_atlas_tile_data_unit(GstAtlasEncap *atlas_encap, GstBuffer *in_buf)
{
  GstFlowReturn flow_return = GST_FLOW_OK;

  GstMapInfo in_map;

  if (gst_buffer_map(in_buf, &in_map, (GstMapFlags)(GST_MAP_READ)))
  {
    //printf("atlas-encap data: \n");
    //for (int i=0;i<32;i++)
    //   printf("%x ", in_map.data[i]);
    //printf("\n");
    memset(atlas_encap->atlas_tile_data, 0, sizeof(GstAtlasTileData));
    memcpy(atlas_encap->atlas_tile_data, in_map.data, sizeof(GstAtlasTileData));

       // For testing, will be deleted later
      // hard-coded few values here so that we simulate that the whole frame as a patch
      // This block will be called as many times as many sink pads this plugin has i.e. 4, per chain function
      // That is why number of patches are defined as 1, becuase it will eventually make 4 patches when combined
      if (atlas_encap->test_flag)
      {
          atlas_encap->atlas_tile_data->num_patches = 1;

          guint16 orginal_patch_size_x = 960;
          guint16 orginal_patch_size_y = 720;

          guint16 patch_size_x[4] = { 960, 960, 960, 960 };
          guint16 patch_size_y[4] = { 720, 720, 720, 720 };

          guint16 pos_x[4] = { 960, 0, 960, 0 };
          guint16 pos_y[4] = { 720, 720, 0, 0 };
          guint16 offset_u[4] = { 160, 160, 160, 160 };
          guint16 offset_v[4] = { 0, 0, 0, 0 };

          int i = atlas_encap->atlas_tile_data->patches[atlas_encap->atlas_tile_data->num_patches-1].pdu_projection_id; // Take projection id i.e. camera id from first patch

          guint16 video_frame_patch_size_x = patch_size_x[i];
          guint16 video_frame_patch_size_y = patch_size_y[i];
          guint16 scale_x = orginal_patch_size_x / video_frame_patch_size_x;
          guint16 scale_y = orginal_patch_size_y / video_frame_patch_size_y;

          atlas_encap->atlas_tile_data->patches[i].pdu_2d_pos_x = pos_x[i] * scale_x;
          atlas_encap->atlas_tile_data->patches[i].pdu_2d_pos_y = pos_y[i] * scale_y;

          atlas_encap->atlas_tile_data->patches[i].pdu_2d_size_x_minus1 = orginal_patch_size_x - 1;
          atlas_encap->atlas_tile_data->patches[i].pdu_2d_size_y_minus1 = orginal_patch_size_y - 1;

          atlas_encap->atlas_tile_data->patches[i].pdu_3d_offset_u = offset_u[i];
          atlas_encap->atlas_tile_data->patches[i].pdu_3d_offset_v = offset_v[i];
          atlas_encap->atlas_tile_data->patches[i].pdu_3d_offset_d = 0;
      }

      for (guint32 i = 0; i < atlas_encap->atlas_tile_data->num_patches; i++)
      {
          atlas_encap->atlas_tile_data_unit.atdu_patch_mode(atlas_encap->patch_information_data_index, AtduPatchMode::I_INTRA);
          atlas_encap->atlas_tile_data_unit.patch_information_data(atlas_encap->patch_information_data_index).patch_data_unit()
              .pdu_2d_pos_x(atlas_encap->atlas_tile_data->patches[i].pdu_2d_pos_x)
              .pdu_2d_pos_y(atlas_encap->atlas_tile_data->patches[i].pdu_2d_pos_y)
              .pdu_2d_size_x_minus1(atlas_encap->atlas_tile_data->patches[i].pdu_2d_size_x_minus1)
              .pdu_2d_size_y_minus1(atlas_encap->atlas_tile_data->patches[i].pdu_2d_size_y_minus1)
              .pdu_3d_offset_u(atlas_encap->atlas_tile_data->patches[i].pdu_3d_offset_u)
              .pdu_3d_offset_v(atlas_encap->atlas_tile_data->patches[i].pdu_3d_offset_v)
              .pdu_3d_offset_d(atlas_encap->atlas_tile_data->patches[i].pdu_3d_offset_d)
              .pdu_3d_range_d(atlas_encap->atlas_tile_data->patches[i].pdu_3d_range_d)
              .pdu_projection_id(ViewId{ atlas_encap->atlas_tile_data->patches[i].pdu_projection_id })
              .pdu_orientation_index(FlexiblePatchOrientation::FPO_NULL)
              .pdu_lod_enabled_flag(atlas_encap->atlas_tile_data->patches[i].pdu_lod_enabled_flag)
              .pdu_lod_scale_x_minus1(atlas_encap->atlas_tile_data->patches[i].pdu_lod_scale_x_minus1)
              .pdu_lod_scale_y_idc(atlas_encap->atlas_tile_data->patches[i].pdu_lod_scale_y_idc)
              .pdu_miv_extension()
              .pdu_entity_id(atlas_encap->atlas_tile_data->patches[i].pdu_miv_ext.pdu_entity_id)
              .pdu_depth_occ_threshold(atlas_encap->atlas_tile_data->patches[i].pdu_miv_ext.pdu_depth_occ_threshold)
              .pdu_texture_offset(0, atlas_encap->atlas_tile_data->patches[i].pdu_miv_ext.pdu_attribute_offset[0])
              .pdu_texture_offset(1, atlas_encap->atlas_tile_data->patches[i].pdu_miv_ext.pdu_attribute_offset[1])
              .pdu_texture_offset(2, atlas_encap->atlas_tile_data->patches[i].pdu_miv_ext.pdu_attribute_offset[2])
              .pdu_inpaint_flag(atlas_encap->atlas_tile_data->patches[i].pdu_miv_ext.pdu_inpaint_flag);

          //printf("atlas_tile_data.patches[%d].pdu_projection_id %d\n", i, atlas_tile_data.patches[i].pdu_projection_id);
          atlas_encap->patch_information_data_index++;
      }
  }
  else
  {
      flow_return = GST_FLOW_ERROR;
  }

  gst_buffer_unmap(in_buf, &in_map);
  return flow_return;
}

static GstFlowReturn
gst_atlas_encap_update_src_caps(GstAggregator* agg, GstCaps* caps,
    GstCaps** ret)
{
    GstBuffer* codec_data;
    GstMapInfo code_data_map;
    GstBuffer* vuh_data;
    GstMapInfo vuh_data_map;

    *ret = gst_caps_new_simple("video/x-atlas", "stream-format", G_TYPE_STRING,
        "v3cg", "alignment", G_TYPE_STRING, "au", NULL);

    codec_data = gst_buffer_new_allocate(NULL, 3, NULL); // 3 bytes are enough
    gst_buffer_map(codec_data, &code_data_map, GST_MAP_READWRITE);
    memset(code_data_map.data, 0, code_data_map.size);
    guint8 unit_size_precision_bytes_minus1 = 3;
    code_data_map.data[0] = unit_size_precision_bytes_minus1 << 5;

    gst_caps_set_simple(*ret, "codec_data", GST_TYPE_BUFFER, codec_data, NULL);
    gst_buffer_unmap(codec_data, &code_data_map);
    gst_buffer_unref(codec_data);

    vuh_data = gst_buffer_new_allocate(NULL, 4, NULL); // 4 bytes are enough
    gst_buffer_map(vuh_data, &vuh_data_map, GST_MAP_READWRITE);
    memset(vuh_data_map.data, 0, vuh_data_map.size);
    vuh_data_map.data[0] = 0x08;
    gst_caps_set_simple(*ret, "vuh_data", GST_TYPE_BUFFER, vuh_data, NULL);

    gst_buffer_unmap(vuh_data, &vuh_data_map);
    gst_buffer_unref(vuh_data);

    return GST_FLOW_OK;
}

static GstFlowReturn
gst_atlas_encap_aggregate(GstAggregator *agg, gboolean timeout)
{
    GstAtlasEncap* atlas_encap = (GstAtlasEncap*)agg;
    GList* l;
    GstFlowReturn flow_return = GST_FLOW_OK;
    GstBuffer* in_buf;
    GstClockTime pts = 0;
    GstClockTime dts = 0;
    GstClockTime ts = 0;

    //printf("gst_atlas_encap_aggregate \n");
    atlas_encap->patch_information_data_index = 0;

    // resetting all the memebers for next run
    atlas_encap->atlas_tile_data_unit = {};

    GST_OBJECT_LOCK(atlas_encap);

    // Let's go through all the sink pads to check if any of them has any buffer
    for (l = GST_ELEMENT_CAST(agg)->sinkpads; l; l = l->next)
    {
        GstAggregatorPad* pad = (GstAggregatorPad*)l->data;

        if (gst_aggregator_pad_has_buffer(pad))
        {
            in_buf = gst_aggregator_pad_pop_buffer(pad);
            if (in_buf)
            {
                if (gst_aggregator_pad_is_eos(pad))
                {
                    //std::cout << "EOS, we're done\n";
                    flow_return = GST_FLOW_EOS;
                    break;
                }

                flow_return = build_atlas_tile_data_unit(atlas_encap, in_buf);

                gst_aggregator_pad_drop_buffer(GST_AGGREGATOR_PAD(pad));
                pts = GST_BUFFER_PTS(in_buf);
                dts = GST_BUFFER_DTS(in_buf);
                ts = GST_BUFFER_TIMESTAMP(in_buf);

                gst_buffer_unref(in_buf);
            }
        }
        else
        {
            //std::cout << "No more buffers, we're done\n";
            flow_return = GST_FLOW_EOS;
            break;
        }
    }

    GST_OBJECT_UNLOCK(atlas_encap);

    // Once we build atlas tile data unit successfully, we proceed to prepend data on it
    if (flow_return == GST_FLOW_OK)
    {
        // Marking end of sequence, indicate that there are no more patch data units in this bundle
        atlas_encap->atlas_tile_data_unit.atdu_patch_mode(atlas_encap->patch_information_data_index, AtduPatchMode::I_END);

        build_atlas_seq_param_set_rbsp(atlas_encap);

        build_atlas_tile_layer_rbsp(atlas_encap);

        encode_atlas_tile_layer_rbsp(atlas_encap);

        encode_nal_unit(atlas_encap);

        encode_sample_stream_nal_unit(atlas_encap);

        encode_afps_sample_stream_nal_unit(atlas_encap);

        encode_asps_sample_stream_nal_unit(atlas_encap);

#if 0
        debug_print_syntax(atlas_encap);
#endif

        push_atlas_bitstream(atlas_encap, pts, dts, ts);

        reset_streams(atlas_encap);
    }

    return flow_return;
}
