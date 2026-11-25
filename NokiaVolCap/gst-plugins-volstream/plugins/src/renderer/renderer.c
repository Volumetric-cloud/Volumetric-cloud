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
#include "config.h"
#endif

#include <stdio.h>
#include <stdlib.h>

#include <gst/gl/gstglapi.h>

#include "cJSON.h"
#include "renderer.h"
#include "subprojects/gstreamer/subprojects/gst-plugins-base/gst-libs/gst/gl/gstglsl_private.h"
#include "gstreamer-1.0/gst/gl/gl.h"

#define GST_CAT_DEFAULT gst_gl_vs_renderer_debug
GST_DEBUG_CATEGORY_STATIC(GST_CAT_DEFAULT);

/* vertex source */
static const gchar *cube_v_src =
  "#version 330 core                                            \n"
  "#define PATCHES 4                                            \n"
  "layout (location = 0) in float a_pixel_idx;                  \n"
  "layout (location = 1) in float a_pixel_patch_idx;            \n"
  "uniform sampler2D s_texture;                                 \n"
  "uniform mat4 u_view;                                         \n"
  "uniform mat4 u_projection;                                   \n"
  "uniform float point_size;                                    \n"
  "uniform float depth_min[PATCHES];                            \n"
  "uniform float depth_max[PATCHES];                            \n"
  "uniform float fx[PATCHES];                                   \n"
  "uniform float fy[PATCHES];                                   \n"
  "uniform float cx[PATCHES];                                   \n"
  "uniform float cy[PATCHES];                                   \n"
  "uniform int depth_mode;                                      \n"
  "uniform int frame_width;                                     \n"
  "uniform int frame_height;                                    \n"
  "uniform mat4 extrinsics[PATCHES];                            \n"
  "uniform int patch_color_2d_pos_x[PATCHES];                         \n"
  "uniform int patch_color_2d_pos_y[PATCHES];                         \n"
  "uniform int patch_color_2d_size_x[PATCHES];                        \n"
  "uniform int patch_color_2d_size_y[PATCHES];                        \n"
  "uniform int clip_pos_x[PATCHES];                         \n"
  "uniform int clip_pos_y[PATCHES];                         \n"
  "uniform int clip_size_x[PATCHES];                        \n"
  "uniform int clip_size_y[PATCHES];                        \n"
  "vec2 get_texture_position(){                                         \n"
  "   vec2 pixel;                                                       \n"
  "   pixel.x = mod(a_pixel_idx, frame_width);                          \n"
  "   pixel.y = floor(a_pixel_idx/frame_width);                       \n"
  "   return (pixel);                                                   \n"
  "}                                                                    \n"
  "vec2 get_texture_position_n(){                                       \n"
  "   vec2 pixel = get_texture_position();                              \n"
  "   vec2 pixel_n;                                                     \n"
  "   pixel_n.x = pixel.x / (frame_width - 1.0f);                       \n"
  "   pixel_n.y = pixel.y / (frame_height - 1.0f);                      \n"
  "   return (pixel_n);                                                 \n"
  "}                                                                    \n"
  "vec2 get_patch_position(){                                           \n"
  "   int idx = int(a_pixel_patch_idx);                                 \n"
  "   vec2 pixel = get_texture_position();                              \n"
  "   vec2 p;                                                       \n"
  "   p.x = pixel.x - patch_color_2d_pos_x[idx];                    \n"
  "   p.y = pixel.y - patch_color_2d_pos_y[idx];                    \n"
  "   return (p);                                                   \n"
  "}                                                                    \n"
  "vec2 get_patch_position_n(){                                         \n"
  "   int idx = int(a_pixel_patch_idx);                                 \n"
  "   vec2 p = get_patch_position();                                \n"
  "   vec2 patch_n;                                                     \n"
  "   patch_n.x = p.x / (patch_color_2d_size_x[idx] - 1.0f);        \n"
  "   patch_n.y = p.y / (patch_color_2d_size_y[idx] - 1.0f);        \n"
  "   return (patch_n);                                                 \n"
  "}                                                                    \n"
  "vec2 get_org_position(){                                             \n"
  "   int idx = int(a_pixel_patch_idx);                                 \n"
  "   vec2 patch_n = get_patch_position_n();                            \n"
  "   vec2 org;                                                         \n"
  "   org.x = patch_n.x * clip_size_x[idx] + clip_pos_x[idx];           \n"
  "   org.y = patch_n.y * clip_size_y[idx] + clip_pos_y[idx];           \n"
  "   return (org);                                                     \n"
  "}                                                                    \n"
  "vec4 get_texture_color(){                                            \n"
  "   vec2 pos = get_texture_position_n();                              \n"
  "   vec4 color = texture(s_texture, pos);                             \n"
  "   return (color);                                                   \n"
  "}                                                                    \n"
  "vec4 get_texture_depth(){                                            \n"
  "   vec2 pos = get_texture_position_n();                              \n"
  "   vec4 depth = texture(s_texture, vec2(pos.x, pos.y + 0.5f));       \n"
  "   return (depth);                                                   \n"
  "}                                                                    \n"
    "float get_depth_linear() {                                         \n"
  "   int idx = int(a_pixel_patch_idx);                                 \n"
  "   vec4 depth = get_texture_depth();                                 \n"
  "   float range = depth_max[idx] - depth_min[idx];                    \n"
  "   float z = depth.g*range + depth_min[idx];                         \n"
  "   if ( depth.g > 0.9f  || depth.g < 0.01f ){                        \n"
  "     z = -1.0f;                                                      \n"
  "   }                                                                 \n"
  "   return (z);                                                       \n"
  "}                                                                    \n"
  "float get_depth_inverse() {                                          \n"
  "   int idx = int(a_pixel_patch_idx);                                 \n"
  "   vec4 depth = get_texture_depth();                                 \n"
  "   float inv_disp_min = 1.0f/depth_max[idx];                         \n"
  "   float inv_disp_max = 1.0f/depth_min[idx];                         \n"
  "   float lerp = inv_disp_min + (inv_disp_max - inv_disp_min)*depth.g;  \n"
  "   float z = max(0.0f, 1.0f / max(1.0e-3, lerp));                      \n"
  "   if ( depth.g > 0.9f  || depth.g < 0.01f ){                          \n"
  "     z = -1.0f;                                                        \n"
  "   }                                                                   \n"
  "   return (z);                                                         \n"
  "}                                                                      \n"
  "float get_depth_colorized() {                                          \n"
  "   int idx = int(a_pixel_patch_idx);                                   \n"
  "   vec4 depth_n = get_texture_depth();                                 \n"
  "   if ( depth_n.x > 0.9f  && depth_n.y > 0.9f && depth_n.z > 0.9f ){ \n"
  "     return -1.0f;                                                     \n"
  "   }                                                                   \n"
  "   vec4 depth = depth_n*255.0;                                         \n"
  "   float hue_value = 0.0f;                                             \n"
  "   if((depth.b + depth.g + depth.r) < 255.0f)                          \n"
  "   {                                                                   \n"
  "     hue_value = 0.0f;                                                 \n"
  "   }                                                                   \n"
  "   else if((depth.r >= depth.g) && (depth.r >= depth.b))               \n"
  "   {                                                                   \n"
  "     if(depth.g >= depth.b)                                            \n"
  "     {                                                                 \n"
  "       hue_value = depth.g - depth.b;                                  \n"
  "     }                                                                 \n"
  "     else                                                              \n"
  "     {                                                                 \n"
  "       hue_value = (depth.g - depth.b) + 1529.0f;                      \n"
  "     }                                                                 \n"
  "   }                                                                   \n"
  "   else if((depth.g >= depth.r) && (depth.g >= depth.b))                   \n"
  "   {                                                                   \n"
  "     hue_value = depth.b - depth.r + 510.0f;                           \n"
  "   }                                                                   \n"
  "   else if((depth.b >= depth.g) && (depth.b >= depth.r))                   \n"
  "   {                                                                   \n"
  "     hue_value = depth.r - depth.g + 1020.0f;                             \n"
  "   }                                                                   \n"
  "   float z = (depth_min[idx]+(depth_max[idx]-depth_min[idx])*hue_value/1529.0f);\n"
  "   return (z);                                                         \n"
  "}                                                                      \n"
  "out vec4 TexColor;                                           \n"
  "void main()                                                  \n"
  "{                                                            \n"
  "   int patch_idx = int(a_pixel_patch_idx);                   \n"
  "   vec2 org_patch_pixel = get_org_position();                \n"
  "   vec3 geometry;                                            \n"
  "   if (depth_mode == 1){                                                      \n"
  "       geometry.z = get_depth_inverse();                                      \n"
  "   } else if (depth_mode == 2){                                               \n"
  "       geometry.z = get_depth_colorized();                                    \n"
  "   } else if (depth_mode == 3){                                               \n"
  "       geometry.z = get_depth_linear();                                       \n"
  "   }                                                                          \n"
  "   geometry.x = (geometry.z/fx[patch_idx])*(org_patch_pixel.x + 0.5f - cx[patch_idx]);   \n"
  "   geometry.y = (geometry.z/fy[patch_idx])*(org_patch_pixel.y + 0.5f - cy[patch_idx]);   \n"
  "   if ( geometry.z == -1.0f ){                                                            \n"
  "       TexColor = vec4(0.0f, 0.0f, 0.0f, 0.0f);                                          \n"
  "       gl_Position = vec4(10000.0f, 10000.0f, 10000.0f, 1.0f);                           \n"
  "   } else {                                                                              \n"
  "       TexColor = get_texture_color();                                                   \n"
  "       gl_Position = u_projection * u_view * extrinsics[patch_idx] * vec4(geometry, 1.0f);  \n"
  "       gl_PointSize = point_size;                                                        \n"
  "   }                                                                                     \n"
  "}                                                                                        \n";

/* fragment source */
static const gchar *cube_f_src = "#version 330 core                                   \n"
                                 "in vec4 TexColor;                                   \n"
                                 "out vec4 FragColor;                                 \n"
                                 "void main()                                         \n"
                                 "{                                                   \n"
                                 "  FragColor = TexColor;                             \n"
                                 "}\n";

enum
{
  PROP_0,
  PROP_RED,
  PROP_GREEN,
  PROP_BLUE,
  PROP_FOVY,
  PROP_ASPECT,
  PROP_ZNEAR,
  PROP_ZFAR,
  PROP_VS,
  PROP_FS,
  PROP_RENDERING_INFO,
  PROP_POINT_SIZE,
};

#define DEBUG_INIT \
  GST_DEBUG_CATEGORY_INIT(gst_gl_vs_renderer_debug, "glvsrenderer", 0, "glvsrenderer element");
#define gst_gl_vs_renderer_parent_class parent_class
G_DEFINE_TYPE_WITH_CODE(GstGLVSRenderer, gst_gl_vs_renderer, GST_TYPE_GL_FILTER, DEBUG_INIT);

static void gst_gl_vs_renderer_set_property(GObject *object, guint prop_id, const GValue *value,
                                             GParamSpec *pspec);
static void gst_gl_vs_renderer_get_property(GObject *object, guint prop_id, GValue *value,
                                             GParamSpec *pspec);

static gboolean gst_gl_vs_renderer_set_caps(GstGLFilter *filter, GstCaps *incaps,
                                             GstCaps *outcaps);
static gboolean gst_gl_vs_renderer_gl_start(GstGLBaseFilter *filter);
static void gst_gl_vs_renderer_gl_stop(GstGLBaseFilter *filter);
static gboolean _callback(gpointer stuff);
static gboolean gst_gl_vs_renderer_filter_texture(GstGLFilter *filter, GstGLMemory *in_tex,
                                                   GstGLMemory *out_tex);

static void read_rendering_info_json(GstGLVSRenderer *vsrenderer);

static gboolean gst_gl_vs_renderer_src_event(GstBaseTransform *trans, GstEvent *event);

static void gst_gl_vs_renderer_class_init(GstGLVSRendererClass *klass)
{
  GObjectClass *gobject_class;
  GstElementClass *element_class;

  gobject_class = (GObjectClass *)klass;
  element_class = GST_ELEMENT_CLASS(klass);

  gst_gl_filter_add_rgba_pad_templates(GST_GL_FILTER_CLASS(klass));

  gobject_class->set_property = gst_gl_vs_renderer_set_property;
  gobject_class->get_property = gst_gl_vs_renderer_get_property;

  GST_GL_BASE_FILTER_CLASS(klass)->gl_start = gst_gl_vs_renderer_gl_start;
  GST_GL_BASE_FILTER_CLASS(klass)->gl_stop  = gst_gl_vs_renderer_gl_stop;

  GST_GL_FILTER_CLASS(klass)->set_caps       = gst_gl_vs_renderer_set_caps;
  GST_GL_FILTER_CLASS(klass)->filter_texture = gst_gl_vs_renderer_filter_texture;

  g_object_class_install_property(gobject_class, PROP_RED,
                                  g_param_spec_float("red", "Red", "Background red color", 0.0f,
                                                     1.0f, 0.0f,
                                                     G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  g_object_class_install_property(gobject_class, PROP_GREEN,
                                  g_param_spec_float("green", "Green", "Background green color",
                                                     0.0f, 1.0f, 0.0f,
                                                     G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  g_object_class_install_property(gobject_class, PROP_BLUE,
                                  g_param_spec_float("blue", "Blue", "Background blue color", 0.0f,
                                                     1.0f, 0.0f,
                                                     G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  g_object_class_install_property(
    gobject_class, PROP_FOVY,
    g_param_spec_double("fovy", "Fovy", "Field of view angle in degrees", 0.0, 180.0, 90.0,
                        G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  g_object_class_install_property(
    gobject_class, PROP_ASPECT,
    g_param_spec_double("aspect", "Aspect", "Field of view in the x direction", 0.0, 100, 0.0,
                        G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  g_object_class_install_property(
    gobject_class, PROP_ZNEAR,
    g_param_spec_double("znear", "Znear",
                        "Specifies the distance from the viewer to the near clipping plane", 0.0,
                        100.0, 0.01, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  g_object_class_install_property(
    gobject_class, PROP_ZFAR,
    g_param_spec_double("zfar", "Zfar",
                        "Specifies the distance from the viewer to the far clipping plane", 0.0,
                        1000.0, 100.0, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  g_object_class_install_property(
    gobject_class, PROP_VS,
    g_param_spec_string("vs-path", "Vertex shader path", "Vertex shader path", ".",
                        (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_FS,
    g_param_spec_string("fs-path", "Fragment shader path", "Fragment shader path", ".",
                        (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_RENDERING_INFO,
    g_param_spec_string("rendering-info-filepath", "File path to json file",
                        "Contains all information describing the patches", ".",
                        (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

  g_object_class_install_property(
    gobject_class, PROP_POINT_SIZE,
    g_param_spec_double("point-size", "point size", "Specifies the size of the rendered point", 0.5,
                        10.0, 1.0, G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS));

  gst_element_class_set_metadata(element_class, "VolStream MIV renderer", "Filter/Effect/Video",
                                 "VolStream MIV renderer", "Lukasz Kondrad <lukasz.kondrad@nokia.com>");

  GST_GL_BASE_FILTER_CLASS(klass)->supported_gl_api =
    GST_GL_API_OPENGL | GST_GL_API_GLES2 | GST_GL_API_OPENGL3;

  GST_BASE_TRANSFORM_CLASS(klass)->src_event = GST_DEBUG_FUNCPTR(gst_gl_vs_renderer_src_event);
}

static void gst_gl_vs_renderer_init(GstGLVSRenderer *filter)
{
  filter->color_width       = 0;
  filter->color_height      = 0;
  filter->frame_width       = 0;
  filter->frame_height      = 0;
  filter->shader            = NULL;
  filter->fovy              = 120;
  filter->aspect            = 0;
  filter->znear             = 0.001;
  filter->zfar              = 10000;
  filter->vertex_src_f      = NULL;
  filter->fragment_src_f    = NULL;
  filter->vertex_index_data = NULL;
}

static void gst_gl_vs_renderer_set_property(GObject *object, guint prop_id, const GValue *value,
                                             GParamSpec *pspec)
{
  GstGLVSRenderer *filter = GST_GL_VS_RENDERER(object);

  switch(prop_id)
  {
  case PROP_RED:
    filter->red = g_value_get_float(value);
    break;
  case PROP_GREEN:
    filter->green = g_value_get_float(value);
    break;
  case PROP_BLUE:
    filter->blue = g_value_get_float(value);
    break;
  case PROP_FOVY:
    filter->fovy = g_value_get_double(value);
    break;
  case PROP_ASPECT:
    filter->aspect = g_value_get_double(value);
    break;
  case PROP_ZNEAR:
    filter->znear = g_value_get_double(value);
    break;
  case PROP_ZFAR:
    filter->zfar = g_value_get_double(value);
    break;
  case PROP_VS:
    if(!g_value_get_string(value))
    {
      GST_WARNING("Vertex shader property cannot be NULL");
      break;
    }
    if(filter->vertex_shader_path != NULL)
    {
      g_free(filter->vertex_shader_path);
      filter->vertex_shader_path = NULL;
    }
    filter->vertex_shader_path = g_value_dup_string(value);
    break;
  case PROP_FS:
    if(!g_value_get_string(value))
    {
      GST_WARNING("Fragment shader property cannot be NULL");
      break;
    }
    if(filter->fragment_shader_path != NULL)
    {
      g_free(filter->fragment_shader_path);
      filter->fragment_shader_path = NULL;
    }
    filter->fragment_shader_path = g_value_dup_string(value);
    break;
  case PROP_RENDERING_INFO:
    if(!g_value_get_string(value))
    {
      GST_WARNING("data-path property cannot be NULL");
      break;
    }
    if(filter->rendering_info_filepath != NULL)
    {
      g_free(filter->rendering_info_filepath);
      filter->rendering_info_filepath = NULL;
    }
    filter->rendering_info_filepath = g_value_dup_string(value);
    break;
  case PROP_POINT_SIZE:
    filter->point_size = g_value_get_double(value);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
    break;
  }
}

static void gst_gl_vs_renderer_get_property(GObject *object, guint prop_id, GValue *value,
                                             GParamSpec *pspec)
{
  GstGLVSRenderer *filter = GST_GL_VS_RENDERER(object);

  switch(prop_id)
  {
  case PROP_RED:
    g_value_set_float(value, filter->red);
    break;
  case PROP_GREEN:
    g_value_set_float(value, filter->green);
    break;
  case PROP_BLUE:
    g_value_set_float(value, filter->blue);
    break;
  case PROP_FOVY:
    g_value_set_double(value, filter->fovy);
    break;
  case PROP_ASPECT:
    g_value_set_double(value, filter->aspect);
    break;
  case PROP_ZNEAR:
    g_value_set_double(value, filter->znear);
    break;
  case PROP_ZFAR:
    g_value_set_double(value, filter->zfar);
    break;
  case PROP_VS:
    g_value_set_string(value, filter->vertex_shader_path);
    break;
  case PROP_FS:
    g_value_set_string(value, filter->fragment_shader_path);
    break;
  case PROP_RENDERING_INFO:
    g_value_set_string(value, filter->rendering_info_filepath);
    break;
  case PROP_POINT_SIZE:
    g_value_set_double(value, filter->point_size);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
    break;
  }
}

static gboolean gst_gl_vs_renderer_set_caps(GstGLFilter *filter, GstCaps *incaps, GstCaps *outcaps)
{
  GstGLVSRenderer *vsrenderer = GST_GL_VS_RENDERER(filter);

  vsrenderer->frame_width  = GST_VIDEO_INFO_WIDTH(&filter->in_info);
  vsrenderer->frame_height = GST_VIDEO_INFO_HEIGHT(&filter->in_info);

  GstVideoColorimetry colorimetry = GST_VIDEO_INFO_COLORIMETRY(&filter->in_info);
  fprintf(stderr, "Debug:Matrix %d Primaries %d Range %d Transfer %d\n", colorimetry.matrix,
          colorimetry.primaries, colorimetry.range, colorimetry.transfer);
  fflush(stderr);

  vsrenderer->color_width  = vsrenderer->frame_width;
  vsrenderer->color_height = vsrenderer->frame_height / 2;

  vsrenderer->pixel_count = vsrenderer->color_width * vsrenderer->color_height;

  printf("Debug: Frame in %d by %d \n", vsrenderer->frame_width, vsrenderer->frame_height);
  printf("Debug: color in %d by %d \n", vsrenderer->color_width, vsrenderer->color_height);
  fflush(stderr);

  if(vsrenderer->aspect == 0)
    vsrenderer->aspect = (gdouble)GST_VIDEO_INFO_WIDTH(&filter->out_info) /
                          (gdouble)GST_VIDEO_INFO_HEIGHT(&filter->out_info);

  return TRUE;
}

static void gst_gl_vs_renderer_gl_stop(GstGLBaseFilter *base_filter)
{
  GstGLVSRenderer *vsrenderer = GST_GL_VS_RENDERER(base_filter);
  const GstGLFuncs *gl          = base_filter->context->gl_vtable;

  if(vsrenderer->vao)
  {
    gl->DeleteVertexArrays(1, &vsrenderer->vao);
    vsrenderer->vao = 0;
  }

  if(vsrenderer->vertex_buffer)
  {
    gl->DeleteBuffers(1, &vsrenderer->vertex_buffer);
    vsrenderer->vertex_buffer = 0;
  }

  if(vsrenderer->vbo_indices)
  {
    gl->DeleteBuffers(1, &vsrenderer->vbo_indices);
    vsrenderer->vbo_indices = 0;
  }

  if(vsrenderer->shader)
  {
    gst_object_unref(vsrenderer->shader);
    vsrenderer->shader = NULL;
  }

  GST_GL_BASE_FILTER_CLASS(parent_class)->gl_stop(base_filter);
}

static gboolean gst_gl_vs_renderer_gl_start(GstGLBaseFilter *filter)
{
  GstGLVSRenderer *vsrenderer = GST_GL_VS_RENDERER(filter);
  GstGLContext *context         = GST_GL_BASE_FILTER(filter)->context;
  gboolean ret;

  vsrenderer->eye[0] = 0.0;
  vsrenderer->eye[1] = 0.0;
  vsrenderer->eye[2] = 5.0;

  vsrenderer->front[0] = 0.0;
  vsrenderer->front[1] = 0.0;
  vsrenderer->front[2] = -1.0;

  vsrenderer->up[0] = 0.0;
  vsrenderer->up[1] = 1.0;
  vsrenderer->up[2] = 0.0;

  // for orbital navigation
  vsrenderer->distance = 5.0;

  vsrenderer->first_mouse_movement = true;
  vsrenderer->mouse_last_x         = 0;
  vsrenderer->mouse_last_y         = 0;
  vsrenderer->last_event_timestamp = 0;
  vsrenderer->orbital_navigation   = false;

  // Yaw is the bearing of the forward vector's shadow in the xy plane.
  gdouble yaw = atan2(vsrenderer->front[2], vsrenderer->front[0]);
  // Pitch is the altitude of the forward vector off the xy plane, toward the down direction.
  gdouble pitch = -asin(vsrenderer->front[1]);
  // Convert radians to degrees.
  vsrenderer->yaw   = yaw * 180 / 3.14f;
  vsrenderer->pitch = pitch * 180 / 3.14f;

  ret = gst_gl_context_check_gl_version(context, GST_GL_API_OPENGL3, 3, 2);
  if(ret)
  {
    // printf("supports GST_GL_API_OPENGL3 3.2\n");
    fflush(stderr);
  }
  else
  {
    fprintf(stderr, "doesn't support GST_GL_API_OPENGL3 3.2\n");
    fflush(stderr);
    return FALSE;
  }

  /* blocking call, wait the opengl thread has compiled the shader */
  ret = gst_gl_context_gen_shader(context, cube_v_src, cube_f_src, &vsrenderer->shader);

  if(ret)
  {
    fprintf(stderr, "SHADER SUCCESS\n");
    fflush(stderr);
  }
  else
  {
    fprintf(stderr, "SHADER FAIL\n");
    fflush(stderr);
    return FALSE;
  }

  read_rendering_info_json(vsrenderer);

  vsrenderer->vertex_index_data = malloc(2 * vsrenderer->pixel_count * sizeof(GLfloat));

  // printf("vsrenderer->pixel_count %d\n", vsrenderer->pixel_count);
  for(int i = 0; i < vsrenderer->pixel_count; i++)
  {
    vsrenderer->vertex_index_data[2 * i] = (GLfloat)i;
    guint pixel_x                         = i % vsrenderer->color_width;
    guint pixel_y                         = (guint)floor((double)(i / vsrenderer->color_width));
    guint patch_idx                       = 0;

    if((pixel_x >= vsrenderer->patch_color_tl_x[0]) &&
       (pixel_x < vsrenderer->patch_color_br_x[0]) &&
       (pixel_y >= vsrenderer->patch_color_tl_y[0]) &&
       (pixel_y < vsrenderer->patch_color_br_y[0]))
    {
      patch_idx = 0;
      // printf("%d Patch idx %d pixel_x %d, pixel_y %d\n", i, patch_idx, pixel_x, pixel_y);
      // fflush(stderr);
    }
    else if((pixel_x >= vsrenderer->patch_color_tl_x[1]) &&
            (pixel_x < vsrenderer->patch_color_br_x[1]) &&
            (pixel_y >= vsrenderer->patch_color_tl_y[1]) &&
            (pixel_y < vsrenderer->patch_color_br_y[1]))
    {
      patch_idx = 1;
      // printf("%d Patch idx %d pixel_x %d, pixel_y %d\n", i, patch_idx, pixel_x, pixel_y);
      // fflush(stderr);
    }
    else if((pixel_x >= vsrenderer->patch_color_tl_x[2]) &&
            (pixel_x < vsrenderer->patch_color_br_x[2]) &&
            (pixel_y >= vsrenderer->patch_color_tl_y[2]) &&
            (pixel_y < vsrenderer->patch_color_br_y[2]))
    {
      patch_idx = 2;
      // printf("%d Patch idx %d pixel_x %d, pixel_y %d\n", i, patch_idx, pixel_x, pixel_y);
      // fflush(stderr);
    }
    else if((pixel_x >= vsrenderer->patch_color_tl_x[3]) &&
            (pixel_x < vsrenderer->patch_color_br_x[3]) &&
            (pixel_y >= vsrenderer->patch_color_tl_y[3]) &&
            (pixel_y < vsrenderer->patch_color_br_y[3]))
    {
      patch_idx = 3;
      // printf("%d Patch idx %d pixel_x %d, pixel_y %d\n", i, patch_idx, pixel_x, pixel_y);
      // fflush(stderr);
    }
    vsrenderer->vertex_index_data[2 * i + 1] = (GLfloat)patch_idx;
  }

  return ret;
}

static gboolean gst_gl_vs_renderer_filter_texture(GstGLFilter *filter, GstGLMemory *in_tex,
                                                   GstGLMemory *out_tex)
{
  GstGLVSRenderer *vsrenderer = GST_GL_VS_RENDERER(filter);

  vsrenderer->in_tex = in_tex;

  return gst_gl_framebuffer_draw_to_texture(filter->fbo, out_tex, _callback, vsrenderer);
}

static void _bind_buffer(GstGLVSRenderer *vsrenderer)
{
  const GstGLFuncs *gl = GST_GL_BASE_FILTER(vsrenderer)->context->gl_vtable;

  gl->BindBuffer(GL_ELEMENT_ARRAY_BUFFER, vsrenderer->vbo_indices);
  gl->BindBuffer(GL_ARRAY_BUFFER, vsrenderer->vertex_buffer);

  vsrenderer->attr_pixel_idx =
    gst_gl_shader_get_attribute_location(vsrenderer->shader, "a_pixel_idx");
  vsrenderer->attr_pixel_patch_idx =
    gst_gl_shader_get_attribute_location(vsrenderer->shader, "a_pixel_patch_idx");

  /* Load the vertex position */
  gl->VertexAttribPointer(vsrenderer->attr_pixel_idx, 1, GL_FLOAT, GL_FALSE, 2 * sizeof(GL_FLOAT),
                          (void *)0);
  gl->VertexAttribPointer(vsrenderer->attr_pixel_patch_idx, 1, GL_FLOAT, GL_FALSE,
                          2 * sizeof(GLfloat), (void *)(sizeof(GLfloat)));

  gl->EnableVertexAttribArray(vsrenderer->attr_pixel_idx);
  gl->EnableVertexAttribArray(vsrenderer->attr_pixel_patch_idx);
}

static void _unbind_buffer(GstGLVSRenderer *vsrenderer)
{
  const GstGLFuncs *gl = GST_GL_BASE_FILTER(vsrenderer)->context->gl_vtable;
  gl->BindBuffer(GL_ARRAY_BUFFER, 0);

  gl->DisableVertexAttribArray(vsrenderer->attr_pixel_idx);
  gl->DisableVertexAttribArray(vsrenderer->attr_pixel_patch_idx);
}

static void quaternion_from_euler_angles(gdouble yaw, gdouble pitch, versor quaternion)
{
  /*
      Math review:
      Quaternion from axis-angle:
          qx = ax * sin(angle / 2)
          qy = ay * sin(angle / 2)
          qz = az * sin(angle / 2)
          qw = cos(angle / 2)
      cross(a, b) = |a|*|b|*sin(angle)*(normal vector to a, b)
      dot(a, b) = |a|*|b|*cos(angle)
  */

  gdouble pitch_r = glm_rad(pitch);
  gdouble yaw_r   = glm_rad(yaw);

  // Signs and offsets are tuning to fix up the coordinate system
  yaw_r += 3.1415926535f;
  // Half angle for quaternion formula
  yaw_r *= 0.5f;
  pitch_r *= 0.5f;

  vec3 p_f;
  vec3 p_t;
  vec3 c;
  p_f[0] = cos(yaw_r);
  p_f[1] = 0.0;
  p_f[2] = -1 * sin(yaw_r);

  p_t[0] = 0.0;
  p_t[1] = -1.0 * cosf(pitch_r);
  p_t[2] = -1.0 * sinf(pitch_r);

  glm_vec3_cross(p_f, p_t, c);

  float w = glm_vec3_dot(p_f, p_t);

  glm_quat_init(quaternion, c[0], c[1], c[2], w);
  return;
}

static gboolean _callback(gpointer stuff)
{
  GstGLFilter *filter           = GST_GL_FILTER(stuff);
  GstGLVSRenderer *vsrenderer = GST_GL_VS_RENDERER(filter);
  GstGLFuncs *gl                = GST_GL_BASE_FILTER(filter)->context->gl_vtable;

  mat4 view       = GLM_MAT4_IDENTITY_INIT;
  mat4 projection = GLM_MAT4_IDENTITY_INIT;

  glm_perspective(vsrenderer->fovy, vsrenderer->aspect, vsrenderer->znear, vsrenderer->zfar,
                  projection);
  if(vsrenderer->orbital_navigation == true)
  {

    vec3 pivot;
    pivot[0] = 0;
    pivot[1] = 0;
    pivot[2] = -1 * vsrenderer->distance;

    versor quaternion_rotation;
    quaternion_from_euler_angles(-1 * vsrenderer->yaw, vsrenderer->pitch + 180,
                                 quaternion_rotation);

    glm_translate(view, pivot);
    glm_quat_rotate(view, quaternion_rotation, view);
  }
  else
  {
    glm_look(vsrenderer->eye, vsrenderer->front, vsrenderer->up, view);
  }

  GST_OBJECT_LOCK(vsrenderer);
  gl->Enable(GL_DEPTH_TEST);

  gl->ClearColor(vsrenderer->red, vsrenderer->green, vsrenderer->blue, 0.0);
  gl->Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  gst_gl_shader_use(vsrenderer->shader);

  gl->ActiveTexture(GL_TEXTURE0);
  gl->BindTexture(GL_TEXTURE_2D, vsrenderer->in_tex->tex_id);
  gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  // int w, h;
  // int miplevel = 0;
  // gl->GetTexLevelParameteriv(GL_TEXTURE_2D, miplevel, GL_TEXTURE_WIDTH, &w);
  // gl->GetTexLevelParameteriv(GL_TEXTURE_2D, miplevel, GL_TEXTURE_HEIGHT, &h);

  // printf("DEBUG: TEXTURE SIZE %d %d\n", w, h);
  // fflush(stderr);

  gst_gl_shader_set_uniform_1i(vsrenderer->shader, "s_texture", 0);
  gst_gl_shader_set_uniform_1f(vsrenderer->shader, "point_size", vsrenderer->point_size);
  gst_gl_shader_set_uniform_matrix_4fv(vsrenderer->shader, "u_view", 1, GL_FALSE, view[0]);
  gst_gl_shader_set_uniform_matrix_4fv(vsrenderer->shader, "u_projection", 1, GL_FALSE,
                                       projection[0]);
  gst_gl_shader_set_uniform_1i(vsrenderer->shader, "depth_mode", vsrenderer->depth_mode);
  gst_gl_shader_set_uniform_1i(vsrenderer->shader, "frame_width", vsrenderer->frame_width);
  gst_gl_shader_set_uniform_1i(vsrenderer->shader, "frame_height", vsrenderer->frame_height);

  for(int i = 0; i < vsrenderer->camera_count; i++)
  {
    char s_depth_min[64];
    char s_depth_max[64];
    char s_fx[64];
    char s_fy[64];
    char s_cx[64];
    char s_cy[64];
    char s_extrinsics[64];
    char s_patch_color_2d_pos_x[64];
    char s_patch_color_2d_pos_y[64];
    char s_patch_color_2d_size_x[64];
    char s_patch_color_2d_size_y[64];
    char s_clip_pos_x[64];
    char s_clip_pos_y[64];
    char s_clip_size_x[64];
    char s_clip_size_y[64];
    sprintf(s_depth_min, "depth_min[%d]", i);
    sprintf(s_depth_max, "depth_max[%d]", i);
    sprintf(s_fx, "fx[%d]", i);
    sprintf(s_fy, "fy[%d]", i);
    sprintf(s_cx, "cx[%d]", i);
    sprintf(s_cy, "cy[%d]", i);
    sprintf(s_extrinsics, "extrinsics[%d]", i);
    sprintf(s_patch_color_2d_pos_x, "patch_color_2d_pos_x[%d]", i);
    sprintf(s_patch_color_2d_pos_y, "patch_color_2d_pos_y[%d]", i);
    sprintf(s_patch_color_2d_size_x, "patch_color_2d_size_x[%d]", i);
    sprintf(s_patch_color_2d_size_y, "patch_color_2d_size_y[%d]", i);
    sprintf(s_clip_pos_x, "clip_pos_x[%d]", i);
    sprintf(s_clip_pos_y, "clip_pos_y[%d]", i);
    sprintf(s_clip_size_x, "clip_size_x[%d]", i);
    sprintf(s_clip_size_y, "clip_size_y[%d]", i);
    gst_gl_shader_set_uniform_1f(vsrenderer->shader, s_depth_min, vsrenderer->depth_min[i]);
    gst_gl_shader_set_uniform_1f(vsrenderer->shader, s_depth_max, vsrenderer->depth_max[i]);
    gst_gl_shader_set_uniform_1f(vsrenderer->shader, s_fx, vsrenderer->fx[i]);
    gst_gl_shader_set_uniform_1f(vsrenderer->shader, s_fy, vsrenderer->fy[i]);
    gst_gl_shader_set_uniform_1f(vsrenderer->shader, s_cx, vsrenderer->cx[i]);
    gst_gl_shader_set_uniform_1f(vsrenderer->shader, s_cy, vsrenderer->cy[i]);
    gst_gl_shader_set_uniform_matrix_4fv(vsrenderer->shader, s_extrinsics, 1, GL_TRUE,
                                         vsrenderer->extrinsics[i]);
    gst_gl_shader_set_uniform_1i(vsrenderer->shader, s_patch_color_2d_pos_x,
                                 vsrenderer->patch_color_tl_x[i]);
    gst_gl_shader_set_uniform_1i(vsrenderer->shader, s_patch_color_2d_pos_y,
                                 vsrenderer->patch_color_tl_y[i]);
    gst_gl_shader_set_uniform_1i(
      vsrenderer->shader, s_patch_color_2d_size_x,
      (vsrenderer->patch_color_br_x[i] - vsrenderer->patch_color_tl_x[i]));
    gst_gl_shader_set_uniform_1i(
      vsrenderer->shader, s_patch_color_2d_size_y,
      (vsrenderer->patch_color_br_y[i] - vsrenderer->patch_color_tl_y[i]));

    gst_gl_shader_set_uniform_1i(vsrenderer->shader, s_clip_pos_x, vsrenderer->clip_tl_x[i]);
    gst_gl_shader_set_uniform_1i(vsrenderer->shader, s_clip_pos_y, vsrenderer->clip_tl_y[i]);
    gst_gl_shader_set_uniform_1i(vsrenderer->shader, s_clip_size_x,
                                 (vsrenderer->clip_br_x[i] - vsrenderer->clip_tl_x[i]));
    gst_gl_shader_set_uniform_1i(vsrenderer->shader, s_clip_size_y,
                                 (vsrenderer->clip_br_y[i] - vsrenderer->clip_tl_y[i]));
    //fprintf(stderr, "pos %d %d\n", vsrenderer->clip_tl_x[i], vsrenderer->clip_tl_y[i]);
    //fprintf(stderr, "size %d %d\n", vsrenderer->clip_br_x[i] - vsrenderer->clip_tl_x[i], vsrenderer->clip_br_y[i] - vsrenderer->clip_tl_y[i]);
    //fflush(stderr);
  }

  if(!vsrenderer->vertex_buffer)
  {
    if(gl->GenVertexArrays)
    {
      gl->GenVertexArrays(1, &vsrenderer->vao);
      gl->BindVertexArray(vsrenderer->vao);
    }

    gl->GenBuffers(1, &vsrenderer->vertex_buffer);
    gl->BindBuffer(GL_ARRAY_BUFFER, vsrenderer->vertex_buffer);
    gl->BufferData(GL_ARRAY_BUFFER, 2 * vsrenderer->pixel_count * sizeof(GLfloat),
                   vsrenderer->vertex_index_data, GL_STATIC_DRAW);

    if(gl->GenVertexArrays)
    {
      _bind_buffer(vsrenderer);
      gl->BindVertexArray(0);
    }

    gl->BindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    gl->BindBuffer(GL_ARRAY_BUFFER, 0);
  }

  if(gl->GenVertexArrays) gl->BindVertexArray(vsrenderer->vao);
  _bind_buffer(vsrenderer);

  gl->Enable(GL_VERTEX_PROGRAM_POINT_SIZE);

  // fprintf(stderr, "vsrenderer->pixel_count %d \n", vsrenderer->pixel_count);
  // fflush(stderr);
  gl->DrawArrays(GL_POINTS, 0, vsrenderer->pixel_count);

  GST_OBJECT_UNLOCK(vsrenderer);

  if(gl->GenVertexArrays) gl->BindVertexArray(0);
  else
    _unbind_buffer(vsrenderer);

  gl->Disable(GL_DEPTH_TEST);

  return TRUE;
}

static void read_rendering_info_json(GstGLVSRenderer *vsrenderer)
{
  unsigned int json_size = 0;
  FILE *fptr             = fopen(vsrenderer->rendering_info_filepath, "r");

  if(fptr == NULL)
  {
    fprintf(stderr, "DEBUG Fail to open file %s", vsrenderer->rendering_info_filepath);
    return;
  }

  /* Get the buffer size */
  fseek(fptr, 0, SEEK_END);
  json_size = ftell(fptr);
  /* Set position of stream to the beginning */
  fseek(fptr, 0, SEEK_SET);
  /* Allocate the buffer (no need to initialize it with calloc) */
  gchar *json_buffer = malloc((json_size) * sizeof(gchar));
  /* Read the file into the buffer */
  size_t read = fread(json_buffer, 1, json_size, fptr);
  if (read == 0)
    return;

  fclose(fptr);
  fptr = NULL;

  cJSON *stream_config_json = cJSON_ParseWithLength(json_buffer, json_size);
  if(stream_config_json == NULL)
  {
    const char *error_ptr = cJSON_GetErrorPtr();
    if(error_ptr != NULL)
    {
      fprintf(stderr, "Error before: %s\n", error_ptr);
    }
  }

  ////// camera count
  const cJSON *numCameras = cJSON_GetObjectItemCaseSensitive(stream_config_json, "numCameras");

  if(cJSON_IsNumber(numCameras))
  {
    // fprintf(stderr, "Number cameras in json %d\n", numCameras->valueint);
    vsrenderer->camera_count = numCameras->valueint;
  }

  ////// depth mode
  const cJSON *depthMode = cJSON_GetObjectItemCaseSensitive(stream_config_json, "depthMode");

  if(cJSON_IsNumber(depthMode))
  {
    // fprintf(stderr, "Number cameras in json %d\n", depthMode->valueint);
    vsrenderer->depth_mode = depthMode->valueint;
  }

  ///// depth range of patches
  const cJSON *depthRanges = cJSON_GetObjectItemCaseSensitive(stream_config_json, "depthRanges");
  const cJSON *depthRange  = NULL;
  int index                = 0;
  cJSON_ArrayForEach(depthRange, depthRanges)
  {
    cJSON *min = cJSON_GetObjectItemCaseSensitive(depthRange, "min");
    cJSON *max = cJSON_GetObjectItemCaseSensitive(depthRange, "max");

    if(cJSON_IsNumber(min) && cJSON_IsNumber(max))
    {
      // fprintf(stderr, "Patch %d min %f %f\n", index, min->valuedouble, max->valuedouble);
      vsrenderer->depth_min[index] = min->valuedouble;
      vsrenderer->depth_max[index] = max->valuedouble;
      index++;
    }
  }

  ////// serial numbers of patches
  //// NOT USED
  // const cJSON* cameraIds = cJSON_GetObjectItemCaseSensitive(stream_config_json, "cameraIds");
  // const cJSON* cameraId = NULL;
  // index = 0;
  // gchar camera_serial_numbers[4][1024];
  // cJSON_ArrayForEach(cameraId, cameraIds)
  // {
  //     cJSON* id = cJSON_GetObjectItemCaseSensitive(cameraId, "id");

  //     if (cJSON_IsString(id) && (id->valuestring != NULL))
  //     {
  //         fprintf(stderr, "Patch %d serial number \"%s\"\n", index, id->valuestring);
  //         sprintf(camera_serial_numbers[index], id->valuestring);
  //         index++;
  //     }
  // }

  ////// colorRects
  const cJSON *colorRects = cJSON_GetObjectItemCaseSensitive(stream_config_json, "colorRects");
  const cJSON *colorRect  = NULL;
  index                   = 0;
  cJSON_ArrayForEach(colorRect, colorRects)
  {
    cJSON *ltrb = cJSON_GetObjectItemCaseSensitive(colorRect, "ltrb");

    if(cJSON_IsArray(ltrb))
    {
      const cJSON *value = NULL;
      int i              = 0;
      cJSON_ArrayForEach(value, ltrb)
      {
        if(cJSON_IsNumber(value))
        {
          if(i == 0)
          {
            // fprintf(stderr, "Patch %d lt_x value %d\n", index, value->valueint);
            vsrenderer->patch_color_tl_x[index] = value->valueint;
          }
          else if(i == 1)
          {
            // fprintf(stderr, "Patch %d lt_y value %d\n", index, value->valueint);
            vsrenderer->patch_color_tl_y[index] = value->valueint;
          }
          else if(i == 2)
          {
            // fprintf(stderr, "Patch %d br_x value %d\n", index, value->valueint);
            vsrenderer->patch_color_br_x[index] = value->valueint;
          }
          else if(i == 3)
          {
            // fprintf(stderr, "Patch %d br_y value %d\n", index, value->valueint);
            vsrenderer->patch_color_br_y[index] = value->valueint;
          }
          i++;
        }
      }
    }

    index++;
  }

  ////// depthRects
  const cJSON *depthRects = cJSON_GetObjectItemCaseSensitive(stream_config_json, "depthRects");
  const cJSON *depthRect  = NULL;
  index                   = 0;
  cJSON_ArrayForEach(depthRect, depthRects)
  {
    cJSON *ltrb = cJSON_GetObjectItemCaseSensitive(depthRect, "ltrb");

    if(cJSON_IsArray(ltrb))
    {
      const cJSON *value = NULL;
      int i              = 0;
      cJSON_ArrayForEach(value, ltrb)
      {
        if(cJSON_IsNumber(value))
        {
          if(i == 0)
          {
            // fprintf(stderr, "Patch depth %d lt_x value %d\n", index, value->valueint);
            vsrenderer->patch_depth_tl_x[index] = value->valueint;
          }
          else if(i == 1)
          {
            // fprintf(stderr, "Patch depth %d lt_y value %d\n", index, value->valueint);
            vsrenderer->patch_depth_tl_y[index] = value->valueint;
          }
          else if(i == 2)
          {
            // fprintf(stderr, "Patch depth %d br_x value %d\n", index, value->valueint);
            vsrenderer->patch_color_br_x[index] = value->valueint;
          }
          else if(i == 3)
          {
            // fprintf(stderr, "Patch depth %d br_y value %d\n", index, value->valueint);
            vsrenderer->patch_depth_br_y[index] = value->valueint;
          }
          i++;
        }
      }
    }

    index++;
  }

  ////// clipRects
  const cJSON *clipRects = cJSON_GetObjectItemCaseSensitive(stream_config_json, "clipRects");
  const cJSON *clipRect  = NULL;
  index                  = 0;
  cJSON_ArrayForEach(clipRect, clipRects)
  {
    cJSON *ltrb = cJSON_GetObjectItemCaseSensitive(clipRect, "ltrb");

    if(cJSON_IsArray(ltrb))
    {
      const cJSON *value = NULL;
      int i              = 0;
      cJSON_ArrayForEach(value, ltrb)
      {
        if(cJSON_IsNumber(value))
        {
          if(i == 0)
          {
            // fprintf(stderr, "Clip %d lt_x value %d\n", index, value->valueint);
            vsrenderer->clip_tl_x[index] = value->valueint;
          }
          else if(i == 1)
          {
            // fprintf(stderr, "Clip %d lt_y value %d\n", index, value->valueint);
            vsrenderer->clip_tl_y[index] = value->valueint;
          }
          else if(i == 2)
          {
            // fprintf(stderr, "Clip %d br_x value %d\n", index, value->valueint);
            vsrenderer->clip_br_x[index] = value->valueint;
          }
          else if(i == 3)
          {
            // fprintf(stderr, "Clip %d br_y value %d\n", index, value->valueint);
            vsrenderer->clip_br_y[index] = value->valueint;
          }
          i++;
        }
      }
    }

    index++;
  }

  ////// intrinsics
  const cJSON *intrinsics = cJSON_GetObjectItemCaseSensitive(stream_config_json, "intrinsics");
  const cJSON *intrinsic  = NULL;
  index                   = 0;
  cJSON_ArrayForEach(intrinsic, intrinsics)
  {
    cJSON *values = cJSON_GetObjectItemCaseSensitive(intrinsic, "val");

    if(cJSON_IsArray(values))
    {
      const cJSON *value = NULL;
      int i              = 0;
      cJSON_ArrayForEach(value, values)
      {
        if(cJSON_IsNumber(value))
        {
          if(i == 0)
          {
            // fprintf(stderr, "Patch %d fx value %f\n", index, value->valuedouble);
            vsrenderer->fx[index] = value->valuedouble;
          }
          else if(i == 1)
          {
            // fprintf(stderr, "Patch %d fy value %f\n", index, value->valuedouble);
            vsrenderer->fy[index] = value->valuedouble;
          }
          else if(i == 2)
          {
            // fprintf(stderr, "Patch %d cx value %f\n", index, value->valuedouble);
            vsrenderer->cx[index] = value->valuedouble;
          }
          else if(i == 3)
          {
            // fprintf(stderr, "Patch %d cy value %f\n", index, value->valuedouble);
            vsrenderer->cy[index] = value->valuedouble;
          }
          i++;
        }
      }
    }

    index++;
  }

  ////// extrinsics
  const cJSON *extrinsics = cJSON_GetObjectItemCaseSensitive(stream_config_json, "extrinsics");
  const cJSON *extrinsic  = NULL;
  index                   = 0;
  cJSON_ArrayForEach(extrinsic, extrinsics)
  {
    cJSON *values = cJSON_GetObjectItemCaseSensitive(extrinsic, "val");

    if(cJSON_IsArray(values))
    {
      const cJSON *value = NULL;
      int i              = 0;
      cJSON_ArrayForEach(value, values)
      {
        if(cJSON_IsNumber(value))
        {
          // fprintf(stderr, "Patch %d extrinsic %d value is %f\n", index, i, value->valuedouble);
          vsrenderer->extrinsics[index][i] = value->valuedouble;
          i++;
        }
      }
    }

    index++;
  }

  cJSON_Delete(stream_config_json);
  stream_config_json = NULL;
  free(json_buffer);
  json_buffer = NULL;

  return;
}

static void update_camera_vectors(GstGLVSRenderer *vsrenderer)
{
  gdouble pitch_r = glm_rad(vsrenderer->pitch);
  gdouble yaw_r   = glm_rad(vsrenderer->yaw);
  vec3 direction;

  if(vsrenderer->up[1] == 1)
  {
    direction[0] = cos(yaw_r) * cos(pitch_r);
    direction[1] = sin(pitch_r);
    direction[2] = sin(yaw_r) * cos(pitch_r);
  }
  else
  {
    direction[0] = cos(yaw_r) * cos(pitch_r);
    direction[1] = sin(pitch_r);
    direction[2] = sin(yaw_r) * cos(pitch_r);
  }
  glm_vec3_normalize(direction);
  glm_vec3_copy(direction, vsrenderer->front);
}

static gboolean gst_gl_vs_renderer_src_event(GstBaseTransform *trans, GstEvent *event)
{

  GstGLVSRenderer *vsrenderer = GST_GL_VS_RENDERER(trans);
  GstNavigationEventType type;

  gdouble xpos;
  gdouble ypos;
  gdouble x, y, sx, sy;

  switch(GST_EVENT_TYPE(event))
  {
  case GST_EVENT_NAVIGATION:
  {
    // gint fps_n, fps_d;

    // fps_n = 30;
    // fps_d = 1;

    // guint64 timestamp = GST_EVENT_TIMESTAMP(event);
    // printf(" event %d \n", timestamp);
    // guint64 delta_timestamp = 1;
    // vsrenderer->last_event_timestamp = timestamp;

    type = gst_navigation_event_get_type(event);
    switch(type)
    {
    case GST_NAVIGATION_EVENT_MOUSE_MOVE:
    {
      gst_navigation_event_parse_mouse_move_event(event, &xpos, &ypos);
      if(vsrenderer->mouse_button_pressed == TRUE)
      {
        // fprintf (stderr, "received mouse-move event at %f,%f\n", xpos, ypos);

        if(vsrenderer->first_mouse_movement)
        {
          vsrenderer->mouse_last_x         = xpos;
          vsrenderer->mouse_last_y         = ypos;
          vsrenderer->first_mouse_movement = false;
        }

        gdouble xoffset = xpos - vsrenderer->mouse_last_x;
        gdouble yoffset =
          ypos - vsrenderer->mouse_last_y; // reversed since y-coordinates range from bottom to top
        vsrenderer->mouse_last_x = xpos;
        vsrenderer->mouse_last_y = ypos;

        const gdouble sensitivity = 0.5f;
        xoffset *= sensitivity;
        yoffset *= sensitivity;

        vsrenderer->yaw += xoffset;
        vsrenderer->pitch += yoffset;

        if(vsrenderer->pitch > 89.0f) vsrenderer->pitch = 89.0f;
        if(vsrenderer->pitch < -89.0f) vsrenderer->pitch = -89.0f;

        update_camera_vectors(vsrenderer);
      }
      break;
    }
    case GST_NAVIGATION_EVENT_MOUSE_BUTTON_PRESS:
    {

      vsrenderer->mouse_button_pressed = TRUE;
      break;
    }
    case GST_NAVIGATION_EVENT_MOUSE_BUTTON_RELEASE:
    {
      vsrenderer->mouse_button_pressed = FALSE;
      vsrenderer->first_mouse_movement = TRUE;
      break;
    }
    case GST_NAVIGATION_EVENT_MOUSE_SCROLL:
    {
      gst_navigation_event_parse_mouse_scroll_event(event, &x, &y, &sx, &sy);
      // fprintf (stderr, "received mouse-scroll event at %f,%f with axes %f,%f\n", x,
      //    y, sx, sy);
      break;
    }
    case GST_NAVIGATION_EVENT_KEY_PRESS:
    case GST_NAVIGATION_EVENT_KEY_RELEASE:
    {
      const char *name;

      gst_navigation_event_parse_key_event(event, &name);

      double speed = 0.1;
      // printf("speed %f delta_timestamp %d \n", speed, delta_timestamp);

      if(!strcmp(name, "W"))
      {
        if(vsrenderer->orbital_navigation)
        {
          vsrenderer->distance -= speed;
        }
        else
        {
          vec3 temp1;
          vec3 temp2;
          glm_vec3_scale(vsrenderer->front, speed, temp1);
          glm_vec3_add(vsrenderer->eye, temp1, temp2);
          glm_vec3_copy(temp2, vsrenderer->eye);
        }
      }
      else if(!strcmp(name, "S"))
      {
        if(vsrenderer->orbital_navigation)
        {
          vsrenderer->distance += speed;
        }
        else
        {
          vec3 temp1;
          vec3 temp2;
          glm_vec3_scale(vsrenderer->front, speed, temp1);
          glm_vec3_sub(vsrenderer->eye, temp1, temp2);
          glm_vec3_copy(temp2, vsrenderer->eye);
        }
      }
      else if(!strcmp(name, "A"))
      {
        vec3 temp1;
        vec3 temp2;
        glm_vec3_crossn(vsrenderer->front, vsrenderer->up, temp1);
        glm_vec3_scale(temp1, speed, temp2);
        glm_vec3_sub(vsrenderer->eye, temp2, temp1);
        glm_vec3_copy(temp1, vsrenderer->eye);
      }
      else if(!strcmp(name, "D"))
      {
        vec3 temp1;
        vec3 temp2;
        glm_vec3_crossn(vsrenderer->front, vsrenderer->up, temp1);
        glm_vec3_scale(temp1, speed, temp2);
        glm_vec3_add(vsrenderer->eye, temp2, temp1);
        glm_vec3_copy(temp1, vsrenderer->eye);
      }
      else if(!strcmp(name, "O"))
      {
        vsrenderer->point_size += 0.5;
        if(vsrenderer->point_size > 10) vsrenderer->point_size = 10;
      }
      else if(!strcmp(name, "P"))
      {
        vsrenderer->point_size -= 0.5;
        if(vsrenderer->point_size < 0.5) vsrenderer->point_size = 0.5;
      }
      else if(!strcmp(name, "1"))
      {
        vsrenderer->eye[0] = 0.0;
        vsrenderer->eye[1] = -0.5;
        vsrenderer->eye[2] = 5.0;

        vsrenderer->front[0] = 0.0;
        vsrenderer->front[1] = 0.0;
        vsrenderer->front[2] = -1.0;
      }
      else if(!strcmp(name, "2"))
      {
        vsrenderer->eye[0] = 0.0;
        vsrenderer->eye[1] = -0.5;
        vsrenderer->eye[2] = -5.0;

        vsrenderer->front[0] = 0.0;
        vsrenderer->front[1] = 0.0;
        vsrenderer->front[2] = 1.0;
      }
      else if(!strcmp(name, "3"))
      {
        vsrenderer->eye[0] = 5.0;
        vsrenderer->eye[1] = -0.5;
        vsrenderer->eye[2] = 0.0;

        vsrenderer->front[0] = -1.0;
        vsrenderer->front[1] = 0.0;
        vsrenderer->front[2] = 0.0;
      }
      else if(!strcmp(name, "4"))
      {
        vsrenderer->eye[0] = -5.0;
        vsrenderer->eye[1] = -0.5;
        vsrenderer->eye[2] = 0.0;

        vsrenderer->front[0] = 1.0;
        vsrenderer->front[1] = 0.0;
        vsrenderer->front[2] = 0.0;
      }
      else if(!strcmp(name, "5"))
      {
        vsrenderer->eye[0] = 0.0;
        vsrenderer->eye[1] = -7.0;
        vsrenderer->eye[2] = 0.0;

        vsrenderer->front[0] = 0.0;
        vsrenderer->front[1] = 0.0;
        vsrenderer->front[2] = 1.0;
        vsrenderer->yaw      = 0;
        vsrenderer->pitch    = 89;
      }
      else if(!strcmp(name, "6"))
      {
        vsrenderer->eye[0] = 0.0;
        vsrenderer->eye[1] = 7.0;
        vsrenderer->eye[2] = 0.0;

        vsrenderer->front[0] = 0.0;
        vsrenderer->front[1] = 0.0;
        vsrenderer->front[2] = 1.0;
        vsrenderer->yaw      = 0;
        vsrenderer->pitch    = -89;
      }
      else if(!strcmp(name, "N"))
      {
        vsrenderer->orbital_navigation = true;
        // fprintf(stderr,"orbital navigation %d\n", vsrenderer->orbital_navigation);
        // fprintf(stderr, "%d %d\n", vsrenderer->yaw, vsrenderer->pitch);
      }
      else if(!strcmp(name, "M"))
      {
        vsrenderer->orbital_navigation = false;
      }

      if(!strcmp(name, "1") || !strcmp(name, "2") || !strcmp(name, "3") || !strcmp(name, "4"))
      {
        gdouble yaw   = atan2(vsrenderer->front[2], vsrenderer->front[0]);
        gdouble pitch = -asin(vsrenderer->front[1]);
        // Convert radians to degrees.
        vsrenderer->yaw   = yaw * 180 / 3.14f;
        vsrenderer->pitch = pitch * 180 / 3.14f;
        update_camera_vectors(vsrenderer);
      }
      if(!strcmp(name, "5") || !strcmp(name, "6"))
      {
        update_camera_vectors(vsrenderer);
      }

      break;
    }

    default:
    {
      GST_WARNING("received unknown event");
      break;
    }
    }

    break;
  }
  default:
    break;
  }
  return GST_BASE_TRANSFORM_CLASS(parent_class)->src_event(trans, event);
}
