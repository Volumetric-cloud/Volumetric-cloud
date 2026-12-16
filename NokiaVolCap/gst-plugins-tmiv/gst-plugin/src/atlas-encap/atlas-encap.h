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

#ifndef __GST_ATLAS_ENCAP_H__
#define __GST_ATLAS_ENCAP_H__

#include <gst/gst.h>
#include <gst/base/base.h>
#include <gst/video/video.h>
#include <gst/base/gstaggregator.h>
#include "TMIV/MivBitstream/AtlasTileLayerRBSP.h"
#include "TMIV/MivBitstream/NalUnit.h"
#include "atlas.h"

using namespace TMIV::MivBitstream;

G_BEGIN_DECLS

/* #defines don't like whitespacey bits */
#define GST_TYPE_ATLAS_ENCAP \
  (gst_atlas_encap_get_type())
#define GST_ATLAS_ENCAP(obj) \
  (G_TYPE_CHECK_INSTANCE_CAST((obj),GST_TYPE_ATLAS_ENCAP,GstAtlasEncap))
#define GST_ATLAS_ENCAP_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_CAST((klass),GST_TYPE_ATLAS_ENCAP,GstAtlasEncapClass))
#define GST_IS_ATLAS_ENCAP(obj) \
  (G_TYPE_CHECK_INSTANCE_TYPE((obj),GST_TYPE_ATLAS_ENCAP))
#define GST_IS_ATLAS_ENCAP_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_TYPE((klass),GST_TYPE_ATLAS_ENCAP))

typedef struct _GstAtlasEncap      GstAtlasEncap;
typedef struct _GstAtlasEncapClass GstAtlasEncapClass;

struct _GstAtlasEncap
{
  GstAggregator parent;

  guint sinkpad_count;

  std::vector<AtlasSequenceParameterSetRBSP> aspsV;
  std::vector<AtlasFrameParameterSetRBSP> afpsV;
  AtlasTileHeader ath;

  gint32 patch_information_data_index;

  AtlasTileDataUnit atlas_tile_data_unit;
  AtlasTileLayerRBSP atlas_tile_layer_rbsp;
  NalUnitHeader nal_unit_header;
  GstAtlasTileData *atlas_tile_data;

  std::vector<std::stringstream> asps_sample_stream;
  std::vector<std::stringstream> afps_sample_stream;
  std::vector<std::stringstream> nal_sample_stream;
  std::vector<std::stringstream> nal_stream;
  std::vector<std::stringstream> rbsp_stream;

  gint grid_size;
  gint width;
  gint height;

  gint test_flag;
};

struct _GstAtlasEncapClass
{
  GstAggregatorClass parent_class;
};

GType gst_atlas_encap_get_type (void);

G_END_DECLS

#endif /* __GST_ATLAS_ENCAP_H__ */
