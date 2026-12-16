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

#ifndef _GST_RENDER_CALLBACK_H_
#define _GST_RENDER_CALLBACK_H_

#include <math.h>
#include <cglm/cglm.h>
#include "subprojects/gstreamer/subprojects/gst-plugins-base/gst-libs/gst/gl/gstglsl_private.h"
#include "mixer.h"
#include "rendering_info.h"
#include "view_layout.h"

/* vertex source */
static const gchar *mixer_v_src = "#version 330 core                         \n"
                                  "uniform mat4 u_matrix;                    \n"
                                  "layout (location = 0) in vec4 a_position; \n"
                                  "layout (location = 1) in vec2 a_texCoord; \n"
                                  "layout (location = 2) in float a_texType; \n"
                                  "layout (location = 3) in float a_texIndex;\n"
                                  "out vec2 v_texCoord;                      \n"
                                  "out float f_texType;                      \n"
                                  "out float f_texIndex;                     \n"
                                  "void main()                               \n"
                                  "{                                         \n"
                                  "   gl_Position = u_matrix * a_position;   \n"
                                  "   v_texCoord = a_texCoord;               \n"
                                  "   f_texType = a_texType;                 \n"
                                  "   f_texIndex = a_texIndex;               \n"
                                  "}                                         \n";

/* fragment source */
static const gchar *mixer_f_src =
  "#version 330 core                                                               \n"
  "uniform sampler2D s_texture_0;                                                  \n"
  "uniform sampler2D s_texture_1;                                                  \n"
  "uniform sampler2D s_texture_2;                                                  \n"
  "uniform sampler2D s_texture_3;                                                  \n"
  "uniform sampler2D s_texture_4;                                                  \n"
  "uniform sampler2D s_texture_5;                                                  \n"
  "uniform sampler2D s_texture_6;                                                  \n"
  "uniform sampler2D s_texture_7;                                                  \n"
  "uniform sampler2D s_texture_8;                                                  \n"
  "uniform sampler2D s_texture_9;                                                  \n"
  "uniform sampler2D s_texture_10;                                                 \n"
  "uniform sampler2D s_texture_11;                                                 \n"
  "uniform sampler2D s_texture_12;                                                 \n"
  "uniform sampler2D s_texture_13;                                                 \n"
  "uniform sampler2D s_texture_14;                                                 \n"
  "uniform sampler2D s_texture_15;                                                 \n"
  "in vec2 v_texCoord;                                                             \n"
  "in float f_texType;                                                             \n"
  "in float f_texIndex;                                                            \n"
  "out vec4 FragColor;                                                             \n"
  "vec4 get_data(){                                                                \n"
  "   vec4 d;                                                                      \n"
  "   if( f_texIndex ==  0.0f ){                                                   \n"
  "     d = texture( s_texture_0, v_texCoord );                                    \n"
  "   } else if ( f_texIndex ==  1.0f ){                                           \n"
  "     d = texture( s_texture_1, v_texCoord );                                    \n"
  "   } else if ( f_texIndex ==  2.0f ){                                           \n"
  "     d = texture( s_texture_2, v_texCoord );                                    \n"
  "   } else if ( f_texIndex ==  3.0f ){                                           \n"
  "     d = texture( s_texture_3, v_texCoord );                                    \n"
  "   } else if ( f_texIndex ==  4.0f ){                                           \n"
  "     d = texture( s_texture_4, v_texCoord );                                    \n"
  "   } else if ( f_texIndex ==  5.0f ){                                           \n"
  "     d = texture( s_texture_5, v_texCoord );                                    \n"
  "   } else if ( f_texIndex ==  6.0f ){                                           \n"
  "     d = texture( s_texture_6, v_texCoord );                                    \n"
  "   } else if ( f_texIndex ==  7.0f ){                                           \n"
  "     d = texture( s_texture_7, v_texCoord );                                    \n"
  "   } else if( f_texIndex ==  8.0f ){                                            \n"
  "     d = texture( s_texture_8, v_texCoord );                                    \n"
  "   } else if ( f_texIndex ==  9.0f ){                                           \n"
  "     d = texture( s_texture_9, v_texCoord );                                    \n"
  "   } else if ( f_texIndex ==  10.0f ){                                          \n"
  "     d = texture( s_texture_10, v_texCoord );                                   \n"
  "   } else if ( f_texIndex ==  11.0f ){                                          \n"
  "     d = texture( s_texture_11, v_texCoord );                                   \n"
  "   } else if ( f_texIndex ==  12.0f ){                                          \n"
  "     d = texture( s_texture_12, v_texCoord );                                   \n"
  "   } else if ( f_texIndex ==  13.0f ){                                          \n"
  "     d = texture( s_texture_13, v_texCoord );                                   \n"
  "   } else if ( f_texIndex ==  14.0f ){                                          \n"
  "     d = texture( s_texture_14, v_texCoord );                                   \n"
  "   } else if ( f_texIndex ==  15.0f ){                                          \n"
  "     d = texture( s_texture_15, v_texCoord );                                   \n"
  "   }                                                                            \n"
  "  return (d);                                                                   \n"
  "}                                                                               \n"
  "void main()                                                                     \n"
  "{                                                                               \n"
  "    FragColor = get_data();                                                     \n"
  "}                                                                               \n";

static void _bind_buffer(GstGLVSMixer *mosaic)
{
  GstGLContext *context = GST_GL_BASE_MIXER(mosaic)->context;
  const GstGLFuncs *gl  = context->gl_vtable;

  gl->BindBuffer(GL_ELEMENT_ARRAY_BUFFER, mosaic->vbo_indices);
  gl->BindBuffer(GL_ARRAY_BUFFER, mosaic->vertex_buffer);

  /* Load the vertex position */
  gl->VertexAttribPointer(mosaic->attr_position_loc, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(GLfloat),
                          (void *)0);

  /* Load the texture coordinate */
  gl->VertexAttribPointer(mosaic->attr_texture_loc, 2, GL_FLOAT, GL_FALSE, 7 * sizeof(GLfloat),
                          (void *)(3 * sizeof(GLfloat)));

  /* Load the texture type */
  gl->VertexAttribPointer(mosaic->attr_texture_type_loc, 1, GL_FLOAT, GL_FALSE, 7 * sizeof(GLfloat),
                          (void *)(5 * sizeof(GLfloat)));

  /* Load the texture index */
  gl->VertexAttribPointer(mosaic->attr_texture_index_loc, 1, GL_FLOAT, GL_FALSE,
                          7 * sizeof(GLfloat), (void *)(6 * sizeof(GLfloat)));

  gl->EnableVertexAttribArray(mosaic->attr_position_loc);
  gl->EnableVertexAttribArray(mosaic->attr_texture_loc);
  gl->EnableVertexAttribArray(mosaic->attr_texture_type_loc);
  gl->EnableVertexAttribArray(mosaic->attr_texture_index_loc);
}

static void _unbind_buffer(GstGLVSMixer *mosaic)
{
  GstGLContext *context = GST_GL_BASE_MIXER(mosaic)->context;
  const GstGLFuncs *gl  = context->gl_vtable;

  gl->BindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
  gl->BindBuffer(GL_ARRAY_BUFFER, 0);

  gl->DisableVertexAttribArray(mosaic->attr_position_loc);
  gl->DisableVertexAttribArray(mosaic->attr_texture_loc);
  gl->DisableVertexAttribArray(mosaic->attr_texture_type_loc);
  gl->DisableVertexAttribArray(mosaic->attr_texture_index_loc);
}

static gboolean gst_gl_vsmixer_render_callback(gpointer stuff)
{
  GstGLVSMixer *mosaic = GST_GL_VSMIXER(stuff);
  GstGLNokMixer *mixer  = GST_GL_NOK_MIXER(mosaic);
  GstGLFuncs *gl        = GST_GL_BASE_MIXER(mixer)->context->gl_vtable;
  GList *walk;

  if(mosaic->shader == NULL) return FALSE;

  const GLfloat matrix[] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
                            0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};

  guint count = 0;

  gst_gl_context_clear_shader(GST_GL_BASE_MIXER(mixer)->context);
  gl->BindTexture(GL_TEXTURE_2D, 0);

  gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
  gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

  gl->Enable(GL_DEPTH_TEST);

  gl->ClearColor(0.0, 0.0, 0.0, 0.0);
  gl->Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  gst_gl_shader_use(mosaic->shader);

  if(mosaic->attr_position_loc == -1)
  {
    mosaic->attr_position_loc = gst_gl_shader_get_attribute_location(mosaic->shader, "a_position");
  }
  if(mosaic->attr_texture_loc == -1)
  {
    mosaic->attr_texture_loc = gst_gl_shader_get_attribute_location(mosaic->shader, "a_texCoord");
  }
  if(mosaic->attr_texture_type_loc == -1)
  {
    mosaic->attr_texture_type_loc =
      gst_gl_shader_get_attribute_location(mosaic->shader, "a_texType");
  }
  if(mosaic->attr_texture_index_loc == -1)
  {
    mosaic->attr_texture_index_loc =
      gst_gl_shader_get_attribute_location(mosaic->shader, "a_texIndex");
  }

  gst_gl_shader_set_uniform_1i(mosaic->shader, "s_texture_0", 0);
  gst_gl_shader_set_uniform_1i(mosaic->shader, "s_texture_1", 1);
  gst_gl_shader_set_uniform_1i(mosaic->shader, "s_texture_2", 2);
  gst_gl_shader_set_uniform_1i(mosaic->shader, "s_texture_3", 3);
  gst_gl_shader_set_uniform_1i(mosaic->shader, "s_texture_4", 4);
  gst_gl_shader_set_uniform_1i(mosaic->shader, "s_texture_5", 5);
  gst_gl_shader_set_uniform_1i(mosaic->shader, "s_texture_6", 6);
  gst_gl_shader_set_uniform_1i(mosaic->shader, "s_texture_7", 7);
  gst_gl_shader_set_uniform_1i(mosaic->shader, "s_texture_8", 8);
  gst_gl_shader_set_uniform_1i(mosaic->shader, "s_texture_9", 9);
  gst_gl_shader_set_uniform_1i(mosaic->shader, "s_texture_10", 10);
  gst_gl_shader_set_uniform_1i(mosaic->shader, "s_texture_11", 11);
  gst_gl_shader_set_uniform_1i(mosaic->shader, "s_texture_12", 12);
  gst_gl_shader_set_uniform_1i(mosaic->shader, "s_texture_13", 13);
  gst_gl_shader_set_uniform_1i(mosaic->shader, "s_texture_14", 14);
  gst_gl_shader_set_uniform_1i(mosaic->shader, "s_texture_15", 15);
  gst_gl_shader_set_uniform_matrix_4fv(mosaic->shader, "u_matrix", 1, GL_FALSE, matrix);

  set_view_layout(mosaic, gl);

  if(gl->GenVertexArrays)
    gl->BindVertexArray(mosaic->vao);

  _bind_buffer(mosaic);

  GST_OBJECT_LOCK(mosaic);
  walk = GST_ELEMENT(mosaic)->sinkpads;

  int count_limit = mosaic->renderInfo.camera_count * 2;

  while(walk)
  {
    GstGLNokMixerPad *pad = walk->data;
    guint in_tex;
    guint width, height;

    in_tex = pad->current_texture;

    width  = GST_VIDEO_INFO_WIDTH(&GST_VIDEO_AGGREGATOR_PAD(pad)->info);
    height = GST_VIDEO_INFO_HEIGHT(&GST_VIDEO_AGGREGATOR_PAD(pad)->info);

    if(count >= count_limit)
    {
      GST_FIXME_OBJECT(mosaic, "Skipping 5 th pad (and all subsequent pads)");
      break;
    }

    if(!in_tex || width <= 0 || height <= 0)
    {
      GST_DEBUG("skipping texture:%u pad:%p width:%u height %u", in_tex, pad, width, height);
      count++;
      walk = g_list_next(walk);
      continue;
    }

    GST_TRACE("processing texture:%u dimensions:%ux%u", in_tex, width, height);

    if(count == 0)
      gl->ActiveTexture(GL_TEXTURE0);
    else if(count == 1)
      gl->ActiveTexture(GL_TEXTURE1);
    else if(count == 2)
      gl->ActiveTexture(GL_TEXTURE2);
    else if(count == 3)
      gl->ActiveTexture(GL_TEXTURE3);
    else if(count == 4)
      gl->ActiveTexture(GL_TEXTURE4);
    else if(count == 5)
      gl->ActiveTexture(GL_TEXTURE5);
    else if(count == 6)
      gl->ActiveTexture(GL_TEXTURE6);
    else if(count == 7)
      gl->ActiveTexture(GL_TEXTURE7);
    else if(count == 8)
      gl->ActiveTexture(GL_TEXTURE8);
    else if(count == 9)
      gl->ActiveTexture(GL_TEXTURE9);
    else if(count == 10)
      gl->ActiveTexture(GL_TEXTURE10);
    else if(count == 11)
      gl->ActiveTexture(GL_TEXTURE11);
    else if(count == 12)
      gl->ActiveTexture(GL_TEXTURE12);
    else if(count == 13)
      gl->ActiveTexture(GL_TEXTURE13);
    else if(count == 14)
      gl->ActiveTexture(GL_TEXTURE14);
    else if(count == 15)
      gl->ActiveTexture(GL_TEXTURE15);

    gl->BindTexture(GL_TEXTURE_2D, in_tex);

    gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

    ++count;

    walk = g_list_next(walk);
  }

  gl->DrawElements(GL_TRIANGLES, 6 * mosaic->renderInfo.camera_count * 2, GL_UNSIGNED_SHORT, 0);

  GST_OBJECT_UNLOCK(mosaic);

  if(gl->GenVertexArrays) gl->BindVertexArray(0);
  else
    _unbind_buffer(mosaic);

  gl->BindTexture(GL_TEXTURE_2D, 0);

  gl->Disable(GL_DEPTH_TEST);

  gst_gl_context_clear_shader(GST_GL_BASE_MIXER(mixer)->context);

  return TRUE;
}

#endif