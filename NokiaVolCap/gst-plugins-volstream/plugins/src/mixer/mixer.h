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

#ifndef _GST_GL_VSMIXER_H_
#define _GST_GL_VSMIXER_H_

#include "base_mixer.h"
#include "rendering_info.h"

G_BEGIN_DECLS

#define GST_TYPE_GL_VOLMIXER (gst_gl_vsmixer_get_type())
#define GST_GL_VSMIXER(obj) \
  (G_TYPE_CHECK_INSTANCE_CAST((obj), GST_TYPE_GL_VOLMIXER, GstGLVSMixer))
#define GST_IS_GL_VSMIXER(obj) (G_TYPE_CHECK_INSTANCE_TYPE((obj), GST_TYPE_GL_VOLMIXER))
#define GST_GL_VSMIXER_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_CAST((klass), GST_TYPE_GL_VOLMIXER, GstGLVSMixerClass))
#define GST_IS_GL_VSMIXER_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE((klass), GST_TYPE_GL_VOLMIXER))
#define GST_GL_VSMIXER_GET_CLASS(obj) \
  (G_TYPE_INSTANCE_GET_CLASS((obj), GST_TYPE_GL_VOLMIXER, GstGLVSMixerClass))

typedef struct _GstGLVSMixer GstGLVSMixer;
typedef struct _GstGLVSMixerClass GstGLVSMixerClass;

struct _GstGLVSMixer
{
  GstGLNokMixer mixer;

  GstGLShader *shader;
  guint vao;
  // test
  guint vertex_buffer;
  guint vbo_indices;
  gint attr_position_loc;
  gint attr_texture_loc;
  gint attr_texture_type_loc;
  gint attr_texture_index_loc;

  char *vertex_shader_path;
  char *fragment_shader_path;

  GstGLMemory *out_tex;

  RenderInfo renderInfo;
};

struct _GstGLVSMixerClass
{
  GstGLNokMixerClass mixer_class;
};

GType gst_gl_vsmixer_get_type(void);

G_END_DECLS

#endif /* _GST_GL_VSMIXER_H_ */
