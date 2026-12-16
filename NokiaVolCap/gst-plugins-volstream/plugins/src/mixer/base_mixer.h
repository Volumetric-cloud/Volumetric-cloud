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

#ifndef __GST_GL_NOK_MIXER_H__
#define __GST_GL_NOK_MIXER_H__

#include <gst/gst.h>
#include <gst/video/video.h>
#include <gst/gl/gl.h>
#include <gst/gl/gstglfuncs.h>
#include <gst/gl/gstglbasemixer.h>

G_BEGIN_DECLS

typedef struct _GstGLNokMixer GstGLNokMixer;
typedef struct _GstGLNokMixerClass GstGLNokMixerClass;
typedef struct _GstGLNokMixerPrivate GstGLNokMixerPrivate;

#define GST_TYPE_GL_NOK_MIXER_PAD (gst_gl_nok_mixer_pad_get_type())
#define GST_GL_NOK_MIXER_PAD(obj) \
  (G_TYPE_CHECK_INSTANCE_CAST((obj), GST_TYPE_GL_NOK_MIXER_PAD, GstGLNokMixerPad))
#define GST_GL_NOK_MIXER_PAD_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_CAST((klass), GST_TYPE_GL_NOK_MIXER_PAD, GstGLNokMixerPadClass))
#define GST_IS_GL_NOK_MIXER_PAD(obj) (G_TYPE_CHECK_INSTANCE_TYPE((obj), GST_TYPE_GL_NOK_MIXER_PAD))
#define GST_IS_GL_NOK_MIXER_PAD_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_TYPE((klass), GST_TYPE_GL_NOK_MIXER_PAD))
#define GST_GL_NOK_MIXER_PAD_GET_CLASS(obj) \
  (G_TYPE_INSTANCE_GET_CLASS((obj), GST_TYPE_GL_NOK_MIXER_PAD, GstGLNokMixerPadClass))

typedef struct _GstGLNokMixerPad GstGLNokMixerPad;
typedef struct _GstGLNokMixerPadClass GstGLNokMixerPadClass;

#define MIXER_PAD_TYPE_COLOR 1
#define MIXER_PAD_TYPE_DEPTH 2

/* all information needed for one video stream */
struct _GstGLNokMixerPad
{
  GstGLBaseMixerPad parent;

  guint current_texture;
  guint pad_type;
};

struct _GstGLNokMixerPadClass
{
  GstGLBaseMixerPadClass parent_class;
};

GType gst_gl_nok_mixer_pad_get_type(void);

#define GST_TYPE_GL_NOK_MIXER (gst_gl_nok_mixer_get_type())
#define GST_GL_NOK_MIXER(obj) \
  (G_TYPE_CHECK_INSTANCE_CAST((obj), GST_TYPE_GL_NOK_MIXER, GstGLNokMixer))
#define GST_GL_NOK_MIXER_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_CAST((klass), GST_TYPE_GL_NOK_MIXER, GstGLNokMixerClass))
#define GST_IS_GL_NOK_MIXER(obj) (G_TYPE_CHECK_INSTANCE_TYPE((obj), GST_TYPE_GL_NOK_MIXER))
#define GST_IS_GL_NOK_MIXER_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE((klass), GST_TYPE_GL_NOK_MIXER))
#define GST_GL_NOK_MIXER_GET_CLASS(obj) \
  (G_TYPE_INSTANCE_GET_CLASS((obj), GST_TYPE_GL_NOK_MIXER, GstGLNokMixerClass))

typedef gboolean (*GstGLNokMixerSetCaps)(GstGLNokMixer *mixer, GstCaps *outcaps);
typedef void (*GstGLNokMixerReset)(GstGLNokMixer *mixer);
typedef gboolean (*GstGLNokMixerProcessFunc)(GstGLNokMixer *mix, GstBuffer *outbuf);
typedef gboolean (*GstGLNokMixerProcessTextures)(GstGLNokMixer *mix, GstGLMemory *out_tex);

struct _GstGLNokMixer
{
  GstGLBaseMixer vaggregator;

  GstGLFramebuffer *fbo;

  GstCaps *out_caps;

  GstGLNokMixerPrivate *priv;
};

struct _GstGLNokMixerClass
{
  GstGLBaseMixerClass parent_class;

  GstGLNokMixerSetCaps set_caps;
  GstGLNokMixerReset reset;
  GstGLNokMixerProcessFunc process_buffers;
  GstGLNokMixerProcessTextures process_textures;
};

GType gst_gl_nok_mixer_get_type(void);

gboolean gst_gl_nok_mixer_process_textures(GstGLNokMixer *mix, GstBuffer *outbuf);

G_END_DECLS
#endif /* __GST_GL_NOK_MIXER_H__ */
