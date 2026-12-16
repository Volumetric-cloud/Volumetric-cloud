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

#ifndef __GST_K4A_DEMUX_H__
#define __GST_K4A_DEMUX_H__

#include <stdio.h>
#include <gst/video/video.h>

G_BEGIN_DECLS

#define GST_TYPE_K4ADEMUX (gst_k4ademux_get_type())
#define GST_K4ADEMUX(obj) (G_TYPE_CHECK_INSTANCE_CAST((obj), GST_TYPE_K4ADEMUX, GstK4ADemux))
#define GST_K4ADEMUX_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_CAST((klass), GST_TYPE_K4ADEMUX, GstK4ADemuxClass))
#define GST_IS_K4ADEMUX(obj) (G_TYPE_CHECK_INSTANCE_TYPE((obj), GST_TYPE_K4ADEMUX))
#define GST_IS_K4ADEMUX_CLASS(obj) (G_TYPE_CHECK_CLASS_TYPE((klass), GST_TYPE_K4ADEMUX))

typedef struct _GstK4ADemux GstK4ADemux;
typedef struct _GstK4ADemuxClass GstK4ADemuxClass;

struct _GstK4ADemux
{
  GstElement element;

  GstPad *sinkpad;
  GstPad *srcpad_color;
  GstPad *srcpad_depth;
  GstPad *srcpad_body;

  GstCaps *caps_color;
  GstCaps *caps_depth;
  GstCaps *caps_body;

  gint width;
  gint height;
};

struct _GstK4ADemuxClass
{
  GstElementClass base_k4ademux_class;
};

GType gst_k4ademux_get_type(void);
gboolean gst_k4ademux_plugin_init(GstPlugin *plugin);

G_END_DECLS

#endif /* __GST_K4A_DEMUX_H__ */
