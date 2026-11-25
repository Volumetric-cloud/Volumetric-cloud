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

#ifndef __ATLAS_H__
#define __ATLAS_H__

#include <gst/base/gstbitreader.h>
#include <gst/base/gstbytereader.h>
#include <gst/gst.h>

G_BEGIN_DECLS

#define DEFAULT_ATLAS_NAL_SIZE_LENGTH 4

#define GST_ATLAS_MAX_ASPS_COUNT 8
#define GST_ATLAS_MAX_AFPS_COUNT 8
#define GST_ATLAS_MAX_AAPS_COUNT 8
#define GST_ATLAS_MAX_CASPS_COUNT 8
#define GST_ATLAS_MAX_PARTITION_COLUMNS 4
#define GST_ATLAS_MAX_PARTITION_ROWS 4
#define GST_ATLAS_MAX_PARTITIONS                                               \
  GST_ATLAS_MAX_PARTITION_COLUMNS *GST_ATLAS_MAX_PARTITION_ROWS
#define GST_ATLAS_MAX_TILE_ROWS 4
#define GST_ATLAS_MAX_TILES GST_ATLAS_MAX_PARTITIONS

#define GST_ATLAS_MAX_MAPS_COUNT 16
#define GST_ATLAS_MAX_ATLAS_FRAMES 1
#define GST_ATLAS_MAX_PATCHES 4*128*72 // number of views * downscaled resolution with factor 10

// specs allows 2^16 views but we never have so many
#define GST_ATLAS_MIV_MAX_VIEWS 32

#define RESERVED_NON_IRAP_SUBLAYER_NAL_TYPE_MIN 12
#define RESERVED_NON_IRAP_SUBLAYER_NAL_TYPE_MAX 15

#define RESERVED_IRAP_NAL_TYPE_MIN 28
#define RESERVED_IRAP_NAL_TYPE_MAX 29

#define RESERVED_NON_IRAP_NAL_TYPE_MIN 30
#define RESERVED_NON_IRAP_NAL_TYPE_MAX 35

#define RESERVED_NON_VCL_NAL_TYPE_MIN 51
#define RESERVED_NON_VCL_NAL_TYPE_MAX 55

#define UNSPECIFIED_NON_VCL_NAL_TYPE_MIN 56
#define UNSPECIFIED_NON_VCL_NAL_TYPE_MAX 63

#define GST_ATLAS_IS_P_TILE(tile) ((tile)->type == GST_ATLAS_P_TILE)
#define GST_ATLAS_IS_I_TILE(tile) ((tile)->type == GST_ATLAS_I_TILE)
#define GST_ATLAS_IS_SKIP_TILE(tile) ((tile)->type == GST_ATLAS_SKIP_TILE)

#define GST_ATLAS_IS_NAL_TYPE_IDR(nal_type)                                    \
  ((nal_type) == GST_ATLAS_NAL_IDR_W_RADL ||                                   \
   (nal_type) == GST_ATLAS_NAL_IDR_N_LP)

#define GST_ATLAS_IS_NAL_TYPE_IRAP(nal_type)                                   \
  ((nal_type) >= GST_ATLAS_NAL_BLA_W_LP &&                                     \
   (nal_type) <= RESERVED_IRAP_NAL_TYPE_MAX)

#define GST_ATLAS_IS_NAL_TYPE_BLA(nal_type)                                    \
  ((nal_type) >= GST_ATLAS_NAL_SLICE_BLA_W_LP &&                               \
   (nal_type) <= GST_ATLAS_NAL_SLICE_BLA_N_LP)

#define GST_ATLAS_IS_NAL_TYPE_CRA(nal_type) ((nal_type) == GST_ATLAS_NAL_CRA)

#define GST_ATLAS_IS_NAL_TYPE_RADL(nal_type)                                   \
  ((nal_type) == GST_ATLAS_NAL_RADL_N || (nal_type) == GST_ATLAS_NAL_RADL_R)

#define GST_ATLAS_IS_NAL_TYPE_RASL(nal_type)                                   \
  ((nal_type) == GST_ATLAS_NAL_RASL_N || (nal_type) == GST_ATLAS_NAL_RASL_R)

typedef enum {
  GST_ATLAS_NAL_TRAIL_N = 0,
  GST_ATLAS_NAL_TRAIL_R = 1,
  GST_ATLAS_NAL_TSA_N = 2,
  GST_ATLAS_NAL_TSA_R = 3,
  GST_ATLAS_NAL_STSA_N = 4,
  GST_ATLAS_NAL_STSA_R = 5,
  GST_ATLAS_NAL_RADL_N = 6,
  GST_ATLAS_NAL_RADL_R = 7,
  GST_ATLAS_NAL_RASL_N = 8,
  GST_ATLAS_NAL_RASL_R = 9,
  GST_ATLAS_NAL_SKIP_N = 10,
  GST_ATLAS_NAL_SKIP_R = 11,
  GST_ATLAS_NAL_BLA_W_LP = 16,
  GST_ATLAS_NAL_BLA_W_RADL = 17,
  GST_ATLAS_NAL_BLA_N_LP = 18,
  GST_ATLAS_NAL_GBLA_W_LP = 19,
  GST_ATLAS_NAL_GBLA_W_RADL = 20,
  GST_ATLAS_NAL_GBLA_N_LP = 21,
  GST_ATLAS_NAL_IDR_W_RADL = 22,
  GST_ATLAS_NAL_IDR_N_LP = 23,
  GST_ATLAS_NAL_GIDR_W_RADL = 24,
  GST_ATLAS_NAL_GIDR_N_LP = 25,
  GST_ATLAS_NAL_CRA = 26,
  GST_ATLAS_NAL_GCRA = 27,
  GST_ATLAS_NAL_RSV_IRAP_ACL_29 = 29,
  GST_ATLAS_NAL_ASPS = 36,
  GST_ATLAS_NAL_AFPS = 37,
  GST_ATLAS_NAL_AUD = 38,
  GST_ATLAS_NAL_V3C_AUD = 39,
  GST_ATLAS_NAL_EOS = 40,
  GST_ATLAS_NAL_EOB = 41,
  GST_ATLAS_NAL_FD = 42,
  GST_ATLAS_NAL_PREFIX_NSEI = 43,
  GST_ATLAS_NAL_SUFFIX_NSEI = 44,
  GST_ATLAS_NAL_PREFIX_ESEI = 45,
  GST_ATLAS_NAL_SUFFIX_ESEI = 46,
  GST_ATLAS_NAL_AAPS = 47,
  GST_ATLAS_NAL_CASPS = 48,
  GST_ATLAS_NAL_CAF_IDR = 49,
  GST_ATLAS_NAL_CAF_TRAIL = 50
} GstAtlasNalUnitType;

typedef enum {
  GST_ATLAS_PARSER_OK,
  GST_ATLAS_PARSER_BROKEN_DATA,
  GST_ATLAS_PARSER_BROKEN_LINK,
  GST_ATLAS_PARSER_ERROR,
  GST_ATLAS_PARSER_NO_NAL,
  GST_ATLAS_PARSER_NO_NAL_END
} GstAtlasParserResult;

typedef enum {
  GST_ATLAS_SEI_BUF_PERIOD = 0,
  /* and more...  */
} GstAtlasSEIPayloadType;

typedef enum {
  GST_ATLAS_I_FRAME = 0,
  GST_ATLAS_I_P_FRAME = 1,
  GST_ATLAS_I_P_SKIP_FRAME = 2,
  GST_ATLAS_SKIP_FRAME = 3,
} GstAtlasFrameType;

typedef enum {
  GST_ATLAS_P_TILE = 0,
  GST_ATLAS_I_TILE = 1,
  GST_ATLAS_SKIP_TILE = 2,
} GstAtlasTileType;

typedef enum {
  GST_ATLAS_I_TILE_PATCH_I_INTRA = 0,
  GST_ATLAS_I_TILE_PATCH_I_RAW = 1,
  GST_ATLAS_I_TILE_PATCH_I_EOM = 2,
  GST_ATLAS_I_TILE_PATCH_I_END = 14,
} GstAtlasITilePatchType;

typedef struct _GstAtlasParser GstAtlasParser;
typedef struct _GstAtlasNalUnit GstAtlasNalUnit;
typedef struct _GstAtlasRefList GstAtlasRefList;

typedef struct _GstAtlasASPS GstAtlasASPS;
typedef struct _GstAtlasASME GstAtlasASME;
typedef struct _GstAtlasAFPS GstAtlasAFPS;
typedef struct _GstAtlasAAPS GstAtlasAAPS;
typedef struct _GstAtlasCASME GstAtlasCASME;
typedef struct _GstAtlasCASPS GstAtlasCASPS;
typedef struct _GstAtlasTileInformation GstAtlasTileInformation;
typedef struct _GstAtlasVUIParams GstAtlasVUIParams;

typedef struct _GstAtlasTile GstAtlasTile;
typedef struct _GstAtlasTileHdr GstAtlasTileHdr;
typedef struct _GstAtlasTileData GstAtlasTileData;
typedef struct _GstAtlasPatchDataUnit GstAtlasPatchDataUnit;
typedef struct _GstAtlasPatchPlrData GstAtlasPatchPlrData;
typedef struct _GstAtlasPatchMIVData GstAtlasPatchMIVData;

typedef struct _GstAtlasPicTiming GstAtlasPicTiming;
typedef struct _GstAtlasTimeCode GstAtlasTimeCode;

typedef struct _GstAtlasSEIMessage GstAtlasSEIMessage;

typedef struct _GstAtlasCommonAtlasFrame GstAtlasCommonAtlasFrame;
typedef struct _GstAtlasCommonAtlasFrameMivExt GstAtlasCommonAtlasFrameMivExt;

typedef struct _GstAtlasMIVCameraExtrinsics GstAtlasMIVCameraExtrinsics;
typedef struct _GstAtlasMIVCameraIntrinsics GstAtlasMIVCameraIntrinsics;
typedef struct _GstAtlasMIVDepthQuantization GstAtlasMIVDepthQuantization;
typedef struct _GstAtlasMIVPruningParents GstAtlasMIVPruningParents;

typedef struct _GstAtlasMIVCameraERP GstAtlasMIVCameraERP;
typedef struct _GstAtlasMIVCameraPerspective GstAtlasMIVCameraPerspective;
typedef struct _GstAtlasMIVCameraOrto GstAtlasMIVCameraOrto;

struct _GstAtlasNalUnit {
  guint8 type;
  guint8 layer_id;
  guint8 temporal_id_plus1;

  /* calculated values */
  guint size;
  guint offset;
  guint size_offset;
  gboolean valid;

  guint8 *data;
  guint8 header_bytes;
};

struct _GstAtlasVUIParams {
  // TODO
  guint8 dummy;
};

struct _GstAtlasRefList {
  // TODO change the magic number to define
  guint16 num_ref_entries;
  guint8 st_ref_atlas_frame_flag[16];
  guint8 abs_delta_afoc_st[16];
  guint8 straf_entry_sign_flag[16];
  guint16 afoc_lsb_lt[16];
};

struct _GstAtlasASME {
  guint8 asme_ancillary_atlas_flag;
  guint8 asme_embedded_occupancy_enabled_flag;
  guint8 asme_depth_occ_threshold_flag;
  guint8 asme_geometry_scale_enabled_flag;
  guint8 asme_geometry_scale_factor_x_minus1;
  guint8 asme_geometry_scale_factor_y_minus1;
  guint8 asme_occupancy_scale_enabled_flag;
  guint8 asme_occupancy_scale_factor_x_minus1;
  guint8 asme_occupancy_scale_factor_y_minus1;
  guint8 asme_patch_constant_depth_flag;
  guint8 asme_patch_attribute_offset_enabled_flag;
  guint16 asme_patch_attribute_offset_bit_depth_minus1;
  guint16 asme_max_entity_id;
  guint8 asme_inpaint_enabled_flag;
};

struct _GstAtlasASPS {
  guint8 asps_atlas_sequence_parameter_set_id;
  guint16 asps_frame_width;
  guint16 asps_frame_height;
  guint8 asps_geometry_3d_bit_depth_minus1;
  guint8 asps_geometry_2d_bit_depth_minus1;
  guint8 asps_log2_max_atlas_frame_order_cnt_lsb_minus4;
  guint8 asps_max_dec_atlas_frame_buffering_minus1;
  guint8 asps_long_term_ref_atlas_frames_flag;
  guint8 asps_num_ref_atlas_frame_lists_in_asps;
  guint8 asps_use_eight_orientations_flag;
  guint8 asps_extended_projection_enabled_flag;
  guint8 asps_max_number_projections_minus1;
  guint8 asps_normal_axis_limits_quantization_enabled_flag;
  guint8 asps_normal_axis_max_delta_value_enabled_flag;
  guint8 asps_patch_precedence_order_flag;
  guint8 asps_log2_patch_packing_block_size;
  guint8 asps_patch_size_quantizer_present_flag;
  guint8 asps_map_count_minus1;
  guint8 asps_pixel_deinterleaving_enabled_flag;
  guint8 asps_map_pixel_deinterleaving_flag[GST_ATLAS_MAX_MAPS_COUNT];
  guint8 asps_raw_patch_enabled_flag;
  guint8 asps_eom_patch_enabled_flag;
  guint8 asps_eom_fix_bit_count_minus1;
  guint8 asps_auxiliary_video_enabled_flag;
  guint8 asps_plr_enabled_flag;
  guint8 asps_vui_parameters_present_flag;
  guint8 asps_extension_present_flag;
  guint8 asps_vpcc_extension_present_flag;
  guint8 asps_miv_extension_present_flag;
  guint8 asps_extension_6bits;


  GstAtlasVUIParams asps_vui;
  // TODO do not use magic list
  GstAtlasRefList asps_ref_list[4];

  GstAtlasASME asme;

  gboolean valid;
};

struct _GstAtlasCASME {
  guint8 casme_depth_low_quality_flag;
  guint8 casme_depth_quantization_params_present_flag;
  guint8 casme_vui_params_present_flag;
};

struct _GstAtlasCASPS {
  guint8 casps_common_atlas_sequence_parameter_set_id;
  guint16 casps_log2_max_common_atlas_frame_order_cnt_lsb_minus4;
  guint8 casps_extension_present_flag;
  guint8 casps_miv_extension_present_flag;
  guint8 casps_extension_7bits;

  GstAtlasCASME casps_miv_ext;

  gboolean valid;
};

struct _GstAtlasTileInformation {
  guint8 afti_single_tile_in_atlas_frame_flag;
  guint8 afti_uniform_partition_spacing_flag;
  guint16 afti_partition_cols_width_minus1;
  guint16 afti_partition_rows_height_minus1;
  guint16 afti_num_partition_columns_minus1;
  guint16 afti_num_partition_rows_minus1;
  guint16 afti_partition_column_width_minus1[GST_ATLAS_MAX_PARTITION_COLUMNS];
  guint16 afti_partition_row_height_minus1[GST_ATLAS_MAX_PARTITION_ROWS];
  guint8 afti_single_partition_per_tile_flag;
  guint16 afti_num_tiles_in_atlas_frame_minus1;
  guint16 afti_top_left_partition_idx[GST_ATLAS_MAX_PARTITIONS];
  guint16 afti_bottom_right_partition_column_offset[GST_ATLAS_MAX_PARTITIONS];
  guint16 afti_bottom_right_partition_row_offset[GST_ATLAS_MAX_PARTITIONS];
  guint16 afti_auxiliary_video_tile_row_width_minus1;
  guint16 afti_auxiliary_video_tile_row_height[GST_ATLAS_MAX_TILE_ROWS];
  guint8 afti_signalled_tile_id_flag;
  guint8 afti_signalled_tile_id_length_minus1_flag;
  guint16 afti_signalled_tile_id_length_minus1;

  guint16 afti_tile_id[GST_ATLAS_MAX_TILES];
};

struct _GstAtlasAFPS {
  GstAtlasASPS *asps;
  guint8 afps_atlas_frame_parameter_set_id;
  guint8 afps_atlas_sequence_parameter_set_id;
  GstAtlasTileInformation afti;
  guint8 afps_output_flag_present_flag;
  guint8 afps_num_ref_idx_default_active_minus1;
  guint8 afps_additional_lt_afoc_lsb_len;
  guint8 afps_lod_mode_enabled_flag;
  guint8 afps_raw_3d_offset_bit_count_explicit_mode_flag;
  guint8 afps_extension_present_flag;

  gboolean valid;
};

struct _GstAtlasAAPS {
  guint id;
  // TODO
  gboolean valid;
};

struct _GstAtlasTileHdr {
  GstAtlasASPS *asps;
  GstAtlasAFPS *afps;

  guint8 ath_no_output_of_prior_atlas_frames_flag;
  guint8 ath_atlas_frame_parameter_set_id;
  guint8 ath_atlas_adaptation_parameter_set_id;
  guint16 ath_id;
  guint8 ath_type;
  guint8 ath_atlas_output_flag;
  guint32 ath_atlas_frm_order_cnt_lsb;
  guint8 ath_ref_atlas_frame_list_asps_flag;
  guint8 ath_ref_atlas_frame_list_idx;
  // TODO do not use magic number
  guint8 ath_additional_afoc_lsb_present_flag[16];
  guint8 ath_additional_afoc_lsb_val[16];
  guint16 ath_pos_min_d_quantizer;
  guint8 ath_pos_delta_max_d_quantizer;
  guint8 ath_patch_size_x_info_quantizer;
  guint8 ath_patch_size_y_info_quantizer;
  guint8 ath_raw_3d_offset_axis_bit_count_minus1;
  guint8 ath_num_ref_idx_active_override_flag;
  guint8 ath_num_ref_idx_active_minus1;
  GstAtlasRefList ath_ref_list;

  gboolean valid;
};

struct _GstAtlasPatchPlrData {

  guint8 plrd_level[GST_ATLAS_MAX_MAPS_COUNT];
  // TODO change magic number to max value possible
  guint8 plrd_present_block_flag[GST_ATLAS_MAX_MAPS_COUNT][16];
  guint8 plrd_block_mode_minus1[GST_ATLAS_MAX_MAPS_COUNT][16];
  guint8 plrd_present_flag[GST_ATLAS_MAX_MAPS_COUNT];
  guint8 plrd_mode_minus1[GST_ATLAS_MAX_MAPS_COUNT];
};

struct _GstAtlasPatchMIVData {

  guint16 pdu_entity_id;
  guint16 pdu_depth_occ_threshold;
  guint16 pdu_attribute_offset[3];
  guint8 pdu_inpaint_flag;
};

struct _GstAtlasPatchDataUnit {
  guint16 pdu_2d_pos_x;
  guint16 pdu_2d_pos_y;
  guint16 pdu_2d_size_x_minus1;
  guint16 pdu_2d_size_y_minus1;
  guint16 pdu_3d_offset_u;
  guint16 pdu_3d_offset_v;
  guint16 pdu_3d_offset_d;
  guint16 pdu_3d_range_d;
  guint8 pdu_projection_id;
  guint8 pdu_orientation_index;
  guint8 pdu_lod_enabled_flag;
  guint8 pdu_lod_scale_x_minus1;
  guint8 pdu_lod_scale_y_idc;

  GstAtlasPatchPlrData pdu_plr;
  GstAtlasPatchMIVData pdu_miv_ext;
};

struct _GstAtlasTileData {
  guint16 num_patches;
  GstAtlasPatchDataUnit patches[GST_ATLAS_MAX_PATCHES];
};

struct _GstAtlasTile {
  GstAtlasTileHdr atlas_tile_header;
  GstAtlasTileData atlas_tile_data;

  gboolean valid;
};

struct _GstAtlasMIVCameraExtrinsics {
  gfloat ce_view_pos_x;
  gfloat ce_view_pos_y;
  gfloat ce_view_pos_z;
  gint32 ce_view_quat_x;
  gint32 ce_view_quat_y;
  gint32 ce_view_quat_z;
};

struct _GstAtlasMIVCameraERP {
  gfloat ci_erp_phi_min;
  gfloat ci_erp_phi_max;
  gfloat ci_erp_theta_min;
  gfloat ci_erp_theta_max;
};

struct _GstAtlasMIVCameraPerspective {
  gfloat ci_perspective_focal_hor;
  gfloat ci_perspective_focal_ver;
  gfloat ci_perspective_principal_point_hor;
  gfloat ci_perspective_principal_point_ver;
};

struct _GstAtlasMIVCameraOrto {
  gfloat ci_ortho_width;
  gfloat ci_ortho_height;
};

struct _GstAtlasMIVCameraIntrinsics {
  guint8 ci_cam_type;
  guint16 ci_projection_plane_width_minus1;
  guint16 ci_projection_plane_height_minus1;

  GstAtlasMIVCameraERP erp;
  GstAtlasMIVCameraPerspective perspective;
  GstAtlasMIVCameraOrto ortho;

};

struct _GstAtlasMIVDepthQuantization {
  guint32 dq_quantization_law;
  gfloat dq_norm_disp_low;
  gfloat dq_norm_disp_high;
  guint32 dq_depth_occ_threshold_default;
};

struct _GstAtlasMIVPruningParents {
  guint8 pp_is_root_flag;
  guint16 pp_num_parents_minus1;
  guint16 pp_parent_idx[GST_ATLAS_MIV_MAX_VIEWS];
};

struct _GstAtlasCommonAtlasFrameMivExt {

  guint16 mvp_num_views_minus1;
  guint8 mvp_explicit_view_id_flag;
  guint8 mvp_intrinsic_params_equal_flag;
  guint8 mvp_depth_quantization_params_equal_flag;
  guint8 mvp_pruning_graph_params_present_flag;
  guint8 came_update_extrinsics_flag;
  guint8 came_update_intrinsics_flag;
  guint8 came_update_depth_quantization_flag;

  guint16 mvp_view_id[GST_ATLAS_MIV_MAX_VIEWS];
  guint8 mvp_inpaint_flag[GST_ATLAS_MIV_MAX_VIEWS];

  GstAtlasMIVCameraExtrinsics camera_extrinsics[GST_ATLAS_MIV_MAX_VIEWS];
  GstAtlasMIVCameraIntrinsics camera_intrinsics[GST_ATLAS_MIV_MAX_VIEWS];
  GstAtlasMIVDepthQuantization depth_quantization[GST_ATLAS_MIV_MAX_VIEWS];
  GstAtlasMIVPruningParents pruning_parents[GST_ATLAS_MIV_MAX_VIEWS];
};

struct _GstAtlasCommonAtlasFrame {

  GstAtlasCASPS *casps;

  guint8 caf_common_atlas_sequence_parameter_set_id;
  guint32 caf_common_atlas_frm_order_cnt_lsb;
  guint8 caf_extension_present_flag;
  guint8 caf_miv_extension_present_flag;
  guint8 caf_extension_7bits;

  GstAtlasCommonAtlasFrameMivExt caf_miv_ext;

  gboolean valid;
};

struct _GstAtlasPicTiming {
  guint8 pic_struct;
  guint8 source_scan_type;
  guint8 duplicate_flag;

  guint8 au_cpb_removal_delay_minus1;
  guint8 pic_dpb_output_delay;
  guint8 pic_dpb_output_du_delay;
  guint32 num_decoding_units_minus1;
  guint8 du_common_cpb_removal_delay_flag;
  guint8 du_common_cpb_removal_delay_increment_minus1;
  guint32 *num_nalus_in_du_minus1;
  guint8 *du_cpb_removal_delay_increment_minus1;
};

struct _GstAtlasTimeCode {
  guint8 num_clock_ts;
  guint8 clock_timestamp_flag[3];
  guint8 units_field_based_flag[3];
  guint8 counting_type[3];
  guint8 full_timestamp_flag[3];
  guint8 discontinuity_flag[3];
  guint8 cnt_dropped_flag[3];
  guint16 n_frames[3];
  guint8 seconds_flag[3];
  guint8 seconds_value[3];
  guint8 minutes_flag[3];
  guint8 minutes_value[3];
  guint8 hours_flag[3];
  guint8 hours_value[3];
  guint8 time_offset_length[3];
  guint32 time_offset_value[3];
};

struct _GstAtlasSEIMessage {
  GstAtlasSEIPayloadType payloadType;

  union {
    GstAtlasPicTiming pic_timing;
    GstAtlasTimeCode time_code;
    /* ... could implement more */
  } payload;
};

struct _GstAtlasParser {
  GstAtlasASPS asps[GST_ATLAS_MAX_ASPS_COUNT];
  GstAtlasAFPS afps[GST_ATLAS_MAX_AFPS_COUNT];
  GstAtlasAAPS aaps[GST_ATLAS_MAX_AAPS_COUNT];
  GstAtlasTile tiles[GST_ATLAS_MAX_TILES];

  GstAtlasCASPS casps[GST_ATLAS_MAX_CASPS_COUNT];
  GstAtlasCommonAtlasFrame caf;
};

GstAtlasParser *gst_atlas_parser_new(void);
void gst_atlas_parser_free(GstAtlasParser *parser);

GstAtlasParserResult gst_atlas_parser_identify_nalu(GstAtlasParser *parser,
                                                    const guint8 *data,
                                                    guint offset, gsize size,
                                                    GstAtlasNalUnit *nalu);

GstAtlasParserResult gst_atlas_parser_parse_nal(GstAtlasParser *parser,
                                                GstAtlasNalUnit *nalu);

GstAtlasParserResult gst_atlas_parser_parse_tile(GstAtlasParser *parser,
                                                 GstAtlasNalUnit *nalu,
                                                 GstAtlasTile *tile);

GstAtlasParserResult gst_atlas_parser_parse_caf(GstAtlasParser *parser,
                                                GstAtlasNalUnit *nalu,
                                                GstAtlasCommonAtlasFrame *caf);

GstAtlasParserResult gst_atlas_parser_parse_asps(GstAtlasParser *parser,
                                                 GstAtlasNalUnit *nalu,
                                                 GstAtlasASPS *asps,
                                                 gboolean parse_vui_params);

GstAtlasParserResult gst_atlas_parser_parse_afps(GstAtlasParser *parser,
                                                 GstAtlasNalUnit *nalu,
                                                 GstAtlasAFPS *afps);

GstAtlasParserResult gst_atlas_parser_parse_aaps(GstAtlasParser *parser,
                                                 GstAtlasNalUnit *nalu,
                                                 GstAtlasAAPS *pps);

GstAtlasParserResult gst_atlas_parser_parse_casps(GstAtlasParser *parser,
                                                  GstAtlasNalUnit *nalu,
                                                  GstAtlasCASPS *casps,
                                                  gboolean parse_vui_params);

GstAtlasParserResult gst_atlas_parser_update_asps(GstAtlasParser *parser,
                                                  GstAtlasASPS *asps);

GstAtlasParserResult gst_atlas_parser_update_afps(GstAtlasParser *parser,
                                                  GstAtlasAFPS *afps);

GstAtlasParserResult gst_atlas_parser_update_aaps(GstAtlasParser *parser,
                                                  GstAtlasAAPS *aaps);

gboolean gst_atlas_parse_nalu_header(GstAtlasNalUnit *nalu);

GstAtlasParserResult atlas_parse_asps(GstAtlasNalUnit *nalu,
                                      GstAtlasASPS *asps);

GstAtlasParserResult atlas_parse_afps(GstAtlasParser *parser,
                                      GstAtlasNalUnit *nalu,
                                      GstAtlasAFPS *afps);

GstAtlasParserResult atlas_parse_casps(GstAtlasNalUnit *nalu,
                                       GstAtlasCASPS *casps);

GstAtlasParserResult atlas_parse_tile(GstAtlasParser *parser,
                                      GstAtlasNalUnit *nalu,
                                      GstAtlasTile *tile);

GstAtlasParserResult atlas_parse_tile_header(GstAtlasParser *parser,
                                             GstBitReader *reader,
                                             guint8 nalu_type,
                                             GstAtlasTileHdr *ath);

GstAtlasParserResult atlas_parse_tile_data(GstBitReader *reader,
                                           GstAtlasTileHdr *ath,
                                           GstAtlasTileData *data);

GstAtlasParserResult atlas_parse_ref_list_struct(GstBitReader *reader,
                                                 GstAtlasASPS *asps,
                                                 GstAtlasRefList *list);

GstAtlasParserResult atlas_parse_caf(GstAtlasParser *parser,
                                     GstAtlasNalUnit *nalu,
                                     GstAtlasCommonAtlasFrame *caf);

GstAtlasParserResult atlas_parse_caf_miv_ext(GstBitReader *reader,
                                             GstAtlasCommonAtlasFrame *caf,
                                             guint8 nalu_type);

G_END_DECLS
#endif
