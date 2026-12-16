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

#ifndef _GST_GL_VS_RENDERER_H_
#define _GST_GL_VS_RENDERER_H_

#include <gst/gl/gstglfilter.h>
#include <gst/gl/gstglfuncs.h>

#include <cglm/cglm.h>

G_BEGIN_DECLS

#define GST_TYPE_GL_RENDERER (gst_gl_vs_renderer_get_type())
#define GST_GL_VS_RENDERER(obj) \
  (G_TYPE_CHECK_INSTANCE_CAST((obj), GST_TYPE_GL_RENDERER, GstGLVSRenderer))
#define GST_IS_GL_VS_RENDERER(obj) (G_TYPE_CHECK_INSTANCE_TYPE((obj), GST_TYPE_GL_RENDERER))
#define GST_GL_VS_RENDERER_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_CAST((klass), GST_TYPE_GL_RENDERER, GstGLVSRendererClass))
#define GST_IS_GL_VS_RENDERER_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_TYPE((klass), GST_TYPE_GL_RENDERER))
#define GST_GL_VS_RENDERER_GET_CLASS(obj) \
  (G_TYPE_INSTANCE_GET_CLASS((obj), GST_TYPE_GL_RENDERER, GstGLVSRendererClass))

typedef struct _GstGLVSRenderer GstGLVSRenderer;
typedef struct _GstGLVSRendererClass GstGLVSRendererClass;

struct _GstGLVSRenderer
{
  GstGLFilter filter;

  GstGLShader *shader;
  GstGLMemory *in_tex;

  gchar *rendering_info_filepath;
  gchar *vertex_shader_path;
  gchar *fragment_shader_path;

  /* background color */
  gfloat red;
  gfloat green;
  gfloat blue;

  /* perspective */
  gdouble fovy;
  gdouble aspect;
  gdouble znear;
  gdouble zfar;

  gdouble point_size;

  GLfloat depth_min[4];
  GLfloat depth_max[4];

  guint patch_color_tl_x[4];
  guint patch_color_tl_y[4];
  guint patch_color_br_x[4];
  guint patch_color_br_y[4];

  guint patch_depth_tl_x[4];
  guint patch_depth_tl_y[4];
  guint patch_depth_br_x[4];
  guint patch_depth_br_y[4];

  guint clip_tl_x[4];
  guint clip_tl_y[4];
  guint clip_br_x[4];
  guint clip_br_y[4];

  GLfloat fx[4];
  GLfloat fy[4];
  GLfloat cx[4];
  GLfloat cy[4];

  GLfloat extrinsics[4][16];

  // the frame of only color attribute
  guint color_width;
  guint color_height;
  // the frame of depth + color attribute
  guint frame_width;
  guint frame_height;
  guint pixel_count;
  guint camera_count;
  guint depth_mode;

  GLfloat *vertex_index_data;

  GLuint vao;
  GLuint vbo_indices;
  GLuint vertex_buffer;
  GLint attr_pixel_idx;
  GLint attr_pixel_patch_idx;

  gchar *fragment_src_f;
  gchar *vertex_src_f;

  gboolean orbital_navigation;
  gboolean mouse_button_pressed;
  gboolean first_mouse_movement;
  gdouble mouse_last_x;
  gdouble mouse_last_y;
  gdouble yaw;
  gdouble pitch;

  vec3 eye;
  vec3 front;
  vec3 up;
  gdouble distance;

  gint64 last_event_timestamp;
};

struct _GstGLVSRendererClass
{
  GstGLFilterClass filter_class;
};

GType gst_gl_vs_renderer_get_type(void);

G_END_DECLS

#endif /* _GST_GLFILTERCUBE_H_ */
