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

#ifndef __GST_GL_DEPTHPROCESS_H__
#define __GST_GL_DEPTHPROCESS_H__

#include <gst/gl/gstglfilter.h>
#include <gst/gl/gstglfuncs.h>
#include "rendering_info.h"


G_BEGIN_DECLS

#define GST_TYPE_GL_DEPTHPROCESS (gst_gl_depthprocess_get_type())
#define GST_GL_DEPTHPROCESS(obj) (G_TYPE_CHECK_INSTANCE_CAST((obj), GST_TYPE_GL_DEPTHPROCESS, GstGLDepthProcess))
#define GST_IS_GL_DEPTHPROCESS(obj) (G_TYPE_CHECK_INSTANCE_TYPE((obj), GST_TYPE_GL_DEPTHPROCESS))
#define GST_GL_DEPTHPROCESS_CLASS(klass)   (G_TYPE_CHECK_CLASS_CAST((klass), GST_TYPE_GL_DEPTHPROCESS, GstGLDepthProcessClass))
#define GST_IS_GL_DEPTHPROCESS_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE((klass), GST_TYPE_GL_DEPTHPROCESS)) 
#define GST_GL_DEPTHPROCESS_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS((obj), GST_TYPE_GL_DEPTHPROCESS, GstGLDepthProcessClass))


#define USING_OPENGL(context) (gst_gl_context_check_gl_version (context, GST_GL_API_OPENGL, 1, 0))
#define USING_OPENGL3(context) (gst_gl_context_check_gl_version (context, GST_GL_API_OPENGL3, 3, 1))
#define USING_GLES(context) (gst_gl_context_check_gl_version (context, GST_GL_API_GLES, 1, 0))
#define USING_GLES2(context) (gst_gl_context_check_gl_version (context, GST_GL_API_GLES2, 2, 0))
#define USING_GLES3(context) (gst_gl_context_check_gl_version (context, GST_GL_API_GLES2, 3, 0))

typedef struct _GstGLDepthProcess GstGLDepthProcess;
typedef struct _GstGLDepthProcessClass GstGLDepthProcessClass;

typedef struct {
  gint effect;
  guint supported_properties;
  const gchar *filter_name;
  const gchar *filter_longname;
} GstGLDepthProcessFilterDescriptor;

typedef void (* GstGLDepthProcessFunc) (GstGLDepthProcess *depthprocess);

#define NEEDED_TEXTURES 5

enum {
  GST_GL_DEPTHPROCESS_CURVE_HEAT,
  GST_GL_DEPTHPROCESS_CURVE_SEPIA,
  GST_GL_DEPTHPROCESS_CURVE_XPRO,
  GST_GL_DEPTHPROCESS_CURVE_LUMA_XPRO,
  GST_GL_DEPTHPROCESS_CURVE_XRAY,
  GST_GL_DEPTHPROCESS_N_CURVES
};

enum {
  DILATION_TYPE_MIN,
  DILATION_TYPE_MAX,
  DILATION_TYPE_MED
};

struct _GstGLDepthProcess
{
  GstGLFilter filter;

  GstGLDepthProcessFunc effect;
  gint current_effect;

  GstGLMemory *intexture;
  GstGLMemory *midtexture[NEEDED_TEXTURES];
  GstGLMemory *outtexture;

  GLuint curve[GST_GL_DEPTHPROCESS_N_CURVES];

  GHashTable *shaderstable;

  gint device_index;
  guint kernel_size;
  guint threshold_pixel_count;
  gboolean temporal_cull;
  gint dilation_type;

  RenderInfo renderInfo;

  gchar *fragment_source;
  gint width;
  gint height;
  gint format;
};

struct _GstGLDepthProcessClass
{
  GstGLFilterClass filter_class;
  const GstGLDepthProcessFilterDescriptor *filter_descriptor;
};

GType gst_gl_depthprocess_get_type(void);
gboolean gst_depthprocess_register(GstPlugin *, GstRank);
GstGLShader *gst_gl_depthprocess_get_fragment_shader(GstGLDepthProcess *depthprocess,
    const gchar * shader_name, const gchar * shader_source_gles2);

void gst_gl_depthprocess_identity(GstGLDepthProcess *depthprocess);
void gst_gl_depthprocess_ellipse(GstGLDepthProcess *depthprocess);
void gst_gl_depthprocess_erosion(GstGLDepthProcess *depthprocess);
void gst_gl_depthprocess_dilation(GstGLDepthProcess *depthprocess);
void gst_gl_depthprocess_temporal(GstGLDepthProcess *depthprocess);
void gst_gl_depthprocess_hole_filling(GstGLDepthProcess *depthprocess);
void gst_gl_depthprocess_deflate(GstGLDepthProcess *depthprocess);
void gst_gl_depthprocess_inpaint(GstGLDepthProcess *depthprocess);
void gst_gl_depthprocess_linear_norm(GstGLDepthProcess *depthprocess);

G_END_DECLS

#endif /*__GST_GL_DEPTHPROCESS_H__ */
