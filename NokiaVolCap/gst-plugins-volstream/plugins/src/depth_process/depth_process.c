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

/**
 * SECTION:element-gldepthprocess.
 * @title: gldepthprocess.
 *
 * GL Shading Language depthprocess.
 *
 * ## Examples
 * |[
 * gst-launch-1.0 videotestsrc ! glupload ! depth-process effect=1 ! glimagesink
 * ]|
 * FBO (Frame Buffer Object) and GLSL (OpenGL Shading Language) are required.
 *
 */

#include <stdio.h>

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "depth_process.h"

#define GST_CAT_DEFAULT gst_gl_depthprocess_debug
GST_DEBUG_CATEGORY_STATIC (GST_CAT_DEFAULT);

enum
{
  PROP_0 = 0x0,
  PROP_RENDERING_INFO,
  PROP_FILTER_EFFECT = 0x1 << 1,
  PROP_EROSION = 0x1 << 2,
  PROP_DILATION_MAX = 0x1 << 3,
  PROP_DILATION_MIN = 0x1 << 4,
  PROP_TEMPORAL = 0x1 << 5,
  PROP_DILATION_MEDIAN = 0x1 << 6,
  PROP_HOLE_FILLING = 0x1 << 7,
  PROP_DEFLATE = 0x1 << 8,
  PROP_INPAINT = 0x1 << 9,
  /* more effects can accomodate here */
  PROP_DEVICE_INDEX=99,
  PROP_MORPH_KERNEL_SIZE=100,
  PROP_TEMPORAL_ELLIPSE_CULLING=101,
  PROP_HOLE_FILLING_THRESHOLD_PIXEL_COUNT=102,
};

#define DEBUG_INIT \
  GST_DEBUG_CATEGORY_INIT (gst_gl_depthprocess_debug, "vsdepthprocess", 0, "vsdepthprocess element");

#define gst_gl_depthprocess_parent_class parent_class
G_DEFINE_TYPE_WITH_CODE (GstGLDepthProcess, gst_gl_depthprocess, GST_TYPE_GL_FILTER,
    DEBUG_INIT);


#define SINK_FORMATS "{GRAY16_LE, BGRA, BGR10A2_LE, ARGB64}"

#define SINK_CAPS \
    "video/x-raw(" GST_CAPS_FEATURE_MEMORY_GL_MEMORY "), "              \
    "format = (string) " SINK_FORMATS ", "              \
    "width = " GST_VIDEO_SIZE_RANGE ", "                                \
    "height = " GST_VIDEO_SIZE_RANGE ", "                               \
    "framerate = " GST_VIDEO_FPS_RANGE ", "                             \
    "texture-target = (string) { 2D, rectangle, external-oes } "        \
    " ; "                                                               \
    "video/x-raw(" GST_CAPS_FEATURE_MEMORY_GL_MEMORY ","                \
    GST_CAPS_FEATURE_META_GST_VIDEO_OVERLAY_COMPOSITION "), "           \
    "format = (string) " SINK_FORMATS ", "              \
    "width = " GST_VIDEO_SIZE_RANGE ", "                                \
    "height = " GST_VIDEO_SIZE_RANGE ", "                               \
    "framerate = " GST_VIDEO_FPS_RANGE ", "                             \
    "texture-target = (string) { 2D, rectangle, external-oes }"


#define SRC_FORMATS "{GRAY16_LE, BGRA, BGR10A2_LE, ARGB64}"

#define SRC_CAPS \
    "video/x-raw(" GST_CAPS_FEATURE_MEMORY_GL_MEMORY "), "              \
    "format = (string) " SRC_FORMATS ", "              \
    "width = " GST_VIDEO_SIZE_RANGE ", "                                \
    "height = " GST_VIDEO_SIZE_RANGE ", "                               \
    "framerate = " GST_VIDEO_FPS_RANGE ", "                             \
    "texture-target = (string) { 2D, rectangle, external-oes } "        \
    " ; "                                                               \
    "video/x-raw(" GST_CAPS_FEATURE_MEMORY_GL_MEMORY ","                \
    GST_CAPS_FEATURE_META_GST_VIDEO_OVERLAY_COMPOSITION "), "           \
    "format = (string) " SRC_FORMATS ", "              \
    "width = " GST_VIDEO_SIZE_RANGE ", "                                \
    "height = " GST_VIDEO_SIZE_RANGE ", "                               \
    "framerate = " GST_VIDEO_FPS_RANGE ", "                             \
    "texture-target = (string) { 2D, rectangle, external-oes }"


static GstStaticPadTemplate sink_template = GST_STATIC_PAD_TEMPLATE(
  "sink", GST_PAD_SINK, GST_PAD_ALWAYS, GST_STATIC_CAPS(SINK_CAPS));

static GstStaticPadTemplate src_template = GST_STATIC_PAD_TEMPLATE(
  "src", GST_PAD_SRC, GST_PAD_ALWAYS, GST_STATIC_CAPS(SRC_CAPS));

static void gst_gl_depthprocess_set_property (GObject * object, guint prop_id,
    const GValue * value, GParamSpec * pspec);
static void gst_gl_depthprocess_get_property (GObject * object, guint prop_id,
    GValue * value, GParamSpec * pspec);

static gboolean gst_gl_depthprocess_init_resources (GstBaseTransform * trans);
static gboolean gst_gl_depthprocess_reset_resources (GstBaseTransform * trans);

static gboolean gst_gl_depthprocess_on_init_gl_context (GstGLFilter * filter);

static void gst_gl_depthprocess_ghash_func_clean (gpointer key, gpointer value,
    gpointer data);

static gboolean gst_gl_depthprocess_filter_texture (GstGLFilter * filter,
    GstGLMemory * in_tex, GstGLMemory * out_tex);
static gboolean gst_gl_depthprocess_filters_is_property_supported (const
    GstGLDepthProcessFilterDescriptor *, gint property);

static void update_width_height(GstGLFilter *filter, GstGLDepthProcess *depthprocess);


/* dont' forget to edit the following when a new effect is added */
/* ALWAYS ADD A NEW EFFECT IN THE END OF ENUM, ALSO UPDATE PIPELINES.PY */
typedef enum
{
  GST_GL_EFFECT_IDENTITY,
  GST_GL_EFFECT_ELLIPSE_CULLING,
  GST_GL_EFFECT_EROSION,
  GST_GL_EFFECT_DILATION_MAX,
  GST_GL_EFFECT_DILATION_MIN,
  GST_GL_EFFECT_DILATION_MEDIAN,
  GST_GL_EFFECT_TEMPORAL,
  GST_GL_EFFECT_HOLE_FILLING,
  GST_GL_EFFECT_DEFLATE,
  GST_GL_EFFECT_INPAINT,
  GST_GL_EFFECT_LINEAR_NORM
} GstGLDepthProcessEffect;

static const GEnumValue *
gst_gl_depthprocess_get_depthprocess (void)
{
  static const GEnumValue effect_types[] = {
    {GST_GL_EFFECT_IDENTITY, "Do nothing Effect", "identity"},
    {GST_GL_EFFECT_ELLIPSE_CULLING, "Ellipse Culling Effect", "ellipse"},
    {GST_GL_EFFECT_EROSION, "Erosion filtering", "erosion"},
    {GST_GL_EFFECT_DILATION_MAX, "Dilation max filtering", "dilationmax"},
    {GST_GL_EFFECT_DILATION_MIN, "Dilation min filtering", "dilationmin"},
    {GST_GL_EFFECT_DILATION_MEDIAN, "Dilation median filtering", "dilationmedian"},
    {GST_GL_EFFECT_TEMPORAL, "Temporal filtering", "temporal"},
    {GST_GL_EFFECT_HOLE_FILLING, "Hole filling filtering", "holefill"},
    {GST_GL_EFFECT_DEFLATE, "Deflate filtering", "deflate"},
    {GST_GL_EFFECT_INPAINT, "Navier-Stokes inpainting", "inpaint"},
    {GST_GL_EFFECT_LINEAR_NORM, "Linear Normalization Effect", "linearnorm"},
    {0, NULL, NULL}
  };
  return effect_types;
}

#define GST_TYPE_GL_DEPTHPROCESS_EFFECT (gst_gl_depthprocess_effect_get_type ())
static GType gst_gl_depthprocess_effect_get_type(void)
{
  static GType gl_depthprocess_type = 0;
  if (!gl_depthprocess_type) {
    gl_depthprocess_type =
        g_enum_register_static ("GstGLDepthProcessEffect",
        gst_gl_depthprocess_get_depthprocess ());
  }
  return gl_depthprocess_type;
}

static void
gst_gl_depthprocess_set_effect (GstGLDepthProcess * depthprocess, gint effect_type)
{
  GstGLBaseFilterClass *filter_class = GST_GL_BASE_FILTER_GET_CLASS (depthprocess);

  switch (effect_type) {
    case GST_GL_EFFECT_IDENTITY:
      depthprocess->effect = (GstGLDepthProcessFunc) gst_gl_depthprocess_identity;
      filter_class->supported_gl_api =
          GST_GL_API_GLES2 | GST_GL_API_OPENGL | GST_GL_API_OPENGL3;
      depthprocess->current_effect = effect_type;
      break;

    case GST_GL_EFFECT_ELLIPSE_CULLING:
      depthprocess->effect           = (GstGLDepthProcessFunc)gst_gl_depthprocess_ellipse;
      filter_class->supported_gl_api = GST_GL_API_GLES2 | GST_GL_API_OPENGL | GST_GL_API_OPENGL3;
      depthprocess->current_effect   = effect_type;
      break;

    case GST_GL_EFFECT_EROSION:
      depthprocess->effect           = (GstGLDepthProcessFunc)gst_gl_depthprocess_erosion;
      filter_class->supported_gl_api = GST_GL_API_GLES2 | GST_GL_API_OPENGL | GST_GL_API_OPENGL3;
      depthprocess->current_effect   = effect_type;
      break;

    case GST_GL_EFFECT_DILATION_MAX:
      depthprocess->effect           = (GstGLDepthProcessFunc)gst_gl_depthprocess_dilation;
      filter_class->supported_gl_api = GST_GL_API_GLES2 | GST_GL_API_OPENGL | GST_GL_API_OPENGL3;
      depthprocess->current_effect   = effect_type;
      depthprocess->dilation_type = DILATION_TYPE_MAX;
      break;

    case GST_GL_EFFECT_DILATION_MIN:
      depthprocess->effect           = (GstGLDepthProcessFunc)gst_gl_depthprocess_dilation;
      filter_class->supported_gl_api = GST_GL_API_GLES2 | GST_GL_API_OPENGL | GST_GL_API_OPENGL3;
      depthprocess->current_effect   = effect_type;
      depthprocess->dilation_type  = DILATION_TYPE_MIN;
      break;

    case GST_GL_EFFECT_DILATION_MEDIAN:
      depthprocess->effect           = (GstGLDepthProcessFunc)gst_gl_depthprocess_dilation;
      filter_class->supported_gl_api = GST_GL_API_GLES2 | GST_GL_API_OPENGL | GST_GL_API_OPENGL3;
      depthprocess->current_effect   = effect_type;
      depthprocess->dilation_type  = DILATION_TYPE_MED;
      break;

    case GST_GL_EFFECT_TEMPORAL:
      depthprocess->effect           = (GstGLDepthProcessFunc)gst_gl_depthprocess_temporal;
      filter_class->supported_gl_api = GST_GL_API_GLES2 | GST_GL_API_OPENGL | GST_GL_API_OPENGL3;
      depthprocess->current_effect   = effect_type;
      break;

    case GST_GL_EFFECT_HOLE_FILLING:
      depthprocess->effect           = (GstGLDepthProcessFunc)gst_gl_depthprocess_hole_filling;
      filter_class->supported_gl_api = GST_GL_API_GLES2 | GST_GL_API_OPENGL | GST_GL_API_OPENGL3;
      depthprocess->current_effect   = effect_type;
      break;

    case GST_GL_EFFECT_DEFLATE:
      depthprocess->effect           = (GstGLDepthProcessFunc)gst_gl_depthprocess_deflate;
      filter_class->supported_gl_api = GST_GL_API_GLES2 | GST_GL_API_OPENGL | GST_GL_API_OPENGL3;
      depthprocess->current_effect   = effect_type;
      break;
    
    case GST_GL_EFFECT_INPAINT:
      depthprocess->effect           = (GstGLDepthProcessFunc)gst_gl_depthprocess_inpaint;
      filter_class->supported_gl_api = GST_GL_API_GLES2 | GST_GL_API_OPENGL | GST_GL_API_OPENGL3;
      depthprocess->current_effect   = effect_type;
      break;
    case GST_GL_EFFECT_LINEAR_NORM:
      depthprocess->effect           = (GstGLDepthProcessFunc)gst_gl_depthprocess_linear_norm;
      filter_class->supported_gl_api = GST_GL_API_GLES2 | GST_GL_API_OPENGL | GST_GL_API_OPENGL3;
      depthprocess->current_effect   = effect_type;
      break;

    default:
      g_assert_not_reached ();
  }

  depthprocess->current_effect = effect_type;
}

/* init resources that need a gl context */
static gboolean
gst_gl_depthprocess_gl_start (GstGLBaseFilter * base_filter)
{
  GstGLDepthProcess *depthprocess = GST_GL_DEPTHPROCESS (base_filter);
  GstGLFilter *filter = GST_GL_FILTER (base_filter);
  GstGLContext *context = base_filter->context;
  GstGLBaseMemoryAllocator *base_alloc;
  GstGLAllocationParams *params;
  gint i;

  if (!GST_GL_BASE_FILTER_CLASS (parent_class)->gl_start (base_filter))
    return FALSE;

  base_alloc = (GstGLBaseMemoryAllocator *)
      gst_allocator_find (GST_GL_MEMORY_ALLOCATOR_NAME);
  params =
      (GstGLAllocationParams *) gst_gl_video_allocation_params_new (context,
      NULL, &filter->out_info, 0, NULL, GST_GL_TEXTURE_TARGET_2D, GST_GL_RGBA);

  for (i = 0; i < NEEDED_TEXTURES; i++) {
    if (depthprocess->midtexture[i])
      gst_memory_unref (GST_MEMORY_CAST (depthprocess->midtexture[i]));

    depthprocess->midtexture[i] =
        (GstGLMemory *) gst_gl_base_memory_alloc (base_alloc, params);
  }

  gst_object_unref (base_alloc);
  gst_gl_allocation_params_free (params);

  return TRUE;
}

/* free resources that need a gl context */
static void
gst_gl_depthprocess_gl_stop (GstGLBaseFilter * base_filter)
{
  GstGLDepthProcess *depthprocess = GST_GL_DEPTHPROCESS (base_filter);
  const GstGLFuncs *gl = base_filter->context->gl_vtable;
  gint i = 0;

  for (i = 0; i < NEEDED_TEXTURES; i++) {
    gst_memory_unref (GST_MEMORY_CAST (depthprocess->midtexture[i]));
  }

  for (i = 0; i < GST_GL_DEPTHPROCESS_N_CURVES; i++) {
    gl->DeleteTextures (1, &depthprocess->curve[i]);
    depthprocess->curve[i] = 0;
  }

  GST_GL_BASE_FILTER_CLASS (parent_class)->gl_stop (base_filter);
}

static void
gst_gl_depthprocess_class_init (GstGLDepthProcessClass * klass)
{
  GstElementClass *element_class = GST_ELEMENT_CLASS (klass);

  GST_BASE_TRANSFORM_CLASS (klass)->start = gst_gl_depthprocess_init_resources;
  GST_BASE_TRANSFORM_CLASS (klass)->stop = gst_gl_depthprocess_reset_resources;

  GST_GL_BASE_FILTER_CLASS (klass)->gl_start = gst_gl_depthprocess_gl_start;
  GST_GL_BASE_FILTER_CLASS (klass)->gl_stop = gst_gl_depthprocess_gl_stop;

  GST_GL_FILTER_CLASS (klass)->filter_texture = gst_gl_depthprocess_filter_texture;
  GST_GL_FILTER_CLASS (klass)->init_fbo = gst_gl_depthprocess_on_init_gl_context;

  klass->filter_descriptor = NULL;

  gst_element_class_set_metadata (element_class,
      "Depth processing element", "Filter/Effect/Video",
      "GL Shading Language Depth Processing",
      "Sudarshan Bisht <sudarshan.bisht@nokia.com>");

  GST_GL_BASE_FILTER_CLASS (klass)->supported_gl_api =
      GST_GL_API_OPENGL | GST_GL_API_OPENGL3;

  gst_type_mark_as_plugin_api(GST_TYPE_GL_DEPTHPROCESS, 0);

  gst_element_class_add_static_pad_template(element_class, &sink_template);
  gst_element_class_add_static_pad_template(element_class, &src_template);
}

static void
gst_gl_depthprocess_filter_class_init (GstGLDepthProcessClass * klass,
    const GstGLDepthProcessFilterDescriptor * filter_descriptor)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  GstElementClass *element_class = GST_ELEMENT_CLASS (klass);

  klass->filter_descriptor = filter_descriptor;

  gobject_class->set_property = gst_gl_depthprocess_set_property;
  gobject_class->get_property = gst_gl_depthprocess_get_property;

  /* if filterDescriptor is null it's a generic gldepthprocess */
  if (!filter_descriptor) {
    g_object_class_install_property (
        gobject_class, PROP_FILTER_EFFECT,
        g_param_spec_enum ("effect", "Effect","Select which effect apply to GL video texture",
          GST_TYPE_GL_DEPTHPROCESS_EFFECT, GST_GL_EFFECT_IDENTITY, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

      g_object_class_install_property(
      gobject_class, PROP_RENDERING_INFO,
      g_param_spec_string("rendering-info-filepath", "File path to json file","Contains all information describing the patches", ".",
          (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

      g_object_class_install_property(
        gobject_class, PROP_DEVICE_INDEX,
        g_param_spec_int("device-index", "Device Index", "Index of a device.", 0, 7, 0,
          (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

      g_object_class_install_property(
        gobject_class, PROP_MORPH_KERNEL_SIZE,
        g_param_spec_int("kernel-size", "Kernel size", "Size of the dilation/erosion/hole-filling/deflate effect window.", 3, 7, 5,
          (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

      g_object_class_install_property(
        gobject_class, PROP_TEMPORAL_ELLIPSE_CULLING,
        g_param_spec_boolean("cull-tempo", "temporal filter switch", "Apply temporal filter within ellipse culling shader.", FALSE,
          (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));

      g_object_class_install_property(
        gobject_class, PROP_HOLE_FILLING_THRESHOLD_PIXEL_COUNT,
        g_param_spec_int("threshold-pixel", "Threshold pixel count", "Applied on holefill filter. Sets the threshold value for the number of valid pixels in the neighborhood.", 1, 24, 1,
          (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_STATIC_STRINGS)));
  } else {
    gchar *description = g_strdup_printf ("GL Shading Language Depth Processing - %s",
        filter_descriptor->filter_longname);

    gst_element_class_set_metadata (element_class,
        filter_descriptor->filter_longname, "Filter/Effect/Video",
        description, "Sudarshan Bisht <sudarshan.bisht@nokia.com>");

    g_free (description);
  }
}

static void
gst_gl_depthprocess_init (GstGLDepthProcess * depthprocess)
{
  depthprocess->effect = gst_gl_depthprocess_identity;
  depthprocess->device_index = 0;
  depthprocess->fragment_source = NULL;
  depthprocess->threshold_pixel_count = 1;
  depthprocess->kernel_size           = 5;
  depthprocess->width = 0;
  depthprocess->height = 0;
}

static void
gst_gl_depthprocess_filter_init (GstGLDepthProcess * depthprocess)
{
  gst_gl_depthprocess_set_effect (depthprocess,
      GST_GL_DEPTHPROCESS_GET_CLASS (depthprocess)->filter_descriptor->effect);
}

static void
gst_gl_depthprocess_ghash_func_clean (gpointer key, gpointer value, gpointer data)
{
  GstGLShader *shader = (GstGLShader *) value;

  gst_object_unref (shader);

  value = NULL;
}

static gboolean
gst_gl_depthprocess_reset_resources (GstBaseTransform * trans)
{
  GstGLDepthProcess *depthprocess = GST_GL_DEPTHPROCESS (trans);

  /* release shaders in the gl thread */
  g_hash_table_foreach (depthprocess->shaderstable, gst_gl_depthprocess_ghash_func_clean,
      depthprocess);

  /* clean the htable without calling values destructors
   * because shaders have been released in the glthread
   * through the foreach func */
  g_hash_table_unref (depthprocess->shaderstable);
  depthprocess->shaderstable = NULL;

  depthprocess->fragment_source = NULL;
  free(depthprocess->fragment_source);

  return GST_BASE_TRANSFORM_CLASS (parent_class)->stop (trans);
}

static void
gst_gl_depthprocess_set_property (GObject * object, guint prop_id,
    const GValue * value, GParamSpec * pspec)
{
  GstGLDepthProcess *depthprocess = GST_GL_DEPTHPROCESS (object);

  switch (prop_id) {
  case PROP_RENDERING_INFO:
    if(!g_value_get_string(value))
    {
      printf("Provide valid rending info json file\n");
      break;
    }
    if(depthprocess->renderInfo.rendering_info_filepath != NULL)
    {
      g_free(depthprocess->renderInfo.rendering_info_filepath);
      depthprocess->renderInfo.rendering_info_filepath = NULL;
    }
    depthprocess->renderInfo.rendering_info_filepath = g_value_dup_string(value);
    read_rendering_info_json(&depthprocess->renderInfo);
    break;

  case PROP_FILTER_EFFECT:
      gst_gl_depthprocess_set_effect (depthprocess, g_value_get_enum (value));
      break;

  case PROP_DEVICE_INDEX:
      depthprocess->device_index = g_value_get_int(value);
      break;

  case PROP_MORPH_KERNEL_SIZE:
      depthprocess->kernel_size = g_value_get_int(value);
      break;

  case PROP_TEMPORAL_ELLIPSE_CULLING:
      depthprocess->temporal_cull = g_value_get_boolean(value);
      break;

   case PROP_HOLE_FILLING_THRESHOLD_PIXEL_COUNT:
     depthprocess->threshold_pixel_count = g_value_get_int(value);
     break;

  default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
  }
}

static void
gst_gl_depthprocess_get_property (GObject * object, guint prop_id,
    GValue * value, GParamSpec * pspec)
{
  GstGLDepthProcess *depthprocess = GST_GL_DEPTHPROCESS (object);

  switch (prop_id) {
    case PROP_RENDERING_INFO:
      g_value_set_string(value, depthprocess->renderInfo.rendering_info_filepath);
      break;

    case PROP_FILTER_EFFECT:
      g_value_set_enum (value, depthprocess->current_effect);
      break;

    case PROP_DEVICE_INDEX:
      g_value_set_int(value, depthprocess->device_index);
      break;

    case PROP_MORPH_KERNEL_SIZE:
      g_value_set_int(value, depthprocess->kernel_size);
      break;

    case PROP_TEMPORAL_ELLIPSE_CULLING:
      g_value_set_boolean(value, depthprocess->temporal_cull);
      break;

   case PROP_HOLE_FILLING_THRESHOLD_PIXEL_COUNT:
     g_value_set_int(value, depthprocess->threshold_pixel_count);
     break;

   default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
  }
}

static gboolean
gst_gl_depthprocess_init_resources (GstBaseTransform * trans)
{
  GstGLDepthProcess *depthprocess = GST_GL_DEPTHPROCESS (trans);
  gint i;

  depthprocess->shaderstable = g_hash_table_new (g_str_hash, g_str_equal);

  for (i = 0; i < NEEDED_TEXTURES; i++) {
    depthprocess->midtexture[i] = 0;
  }
  for (i = 0; i < GST_GL_DEPTHPROCESS_N_CURVES; i++) {
    depthprocess->curve[i] = 0;
  }

  return GST_BASE_TRANSFORM_CLASS (parent_class)->start (trans);
}

static gboolean
gst_gl_depthprocess_on_init_gl_context (GstGLFilter * filter)
{
  GstGLDepthProcess *depthprocess = GST_GL_DEPTHPROCESS (filter);

  update_width_height(filter, depthprocess);

  return TRUE;
}

static gboolean
gst_gl_depthprocess_filter_texture (GstGLFilter * filter, GstGLMemory * in_tex,
    GstGLMemory * out_tex)
{
  GstGLDepthProcess *depthprocess = GST_GL_DEPTHPROCESS (filter);

  depthprocess->intexture = in_tex;
  depthprocess->outtexture = out_tex;

  depthprocess->effect (depthprocess);

  return TRUE;
}

GstGLShader *
gst_gl_depthprocess_get_fragment_shader (GstGLDepthProcess * depthprocess,
    const gchar * shader_name, const gchar * shader_source_gles2)
{
  GstGLShader *shader = NULL;
  GstGLFilter *filter = GST_GL_FILTER (depthprocess);
  GstGLContext *context = GST_GL_BASE_FILTER (filter)->context;

  shader = g_hash_table_lookup (depthprocess->shaderstable, shader_name);

  if (!shader) {
    GError *error = NULL;
    const gchar *frag_strs[2];

    frag_strs[0] =
        gst_gl_shader_string_get_highest_precision (context, GST_GLSL_VERSION_330, GST_GLSL_PROFILE_CORE);
    frag_strs[1] = shader_source_gles2;

    GstGLSLStage *vertex_shader = gst_glsl_stage_new_with_string (context,
      GL_VERTEX_SHADER, GST_GLSL_VERSION_330, GST_GLSL_PROFILE_CORE, gst_gl_shader_string_vertex_default);

    GstGLSLStage *fragment_shader = gst_glsl_stage_new_with_strings (context, GL_FRAGMENT_SHADER, GST_GLSL_VERSION_330, GST_GLSL_PROFILE_CORE, 2, frag_strs);

    if (!(shader = gst_gl_shader_new_link_with_stages (context, &error, vertex_shader, fragment_shader, NULL))) {
      printf("Failed to initialize %s shader with error\n  %s", shader_name, error->message);
    }

    filter->draw_attr_position_loc =
        gst_gl_shader_get_attribute_location (shader, "a_position");
    filter->draw_attr_texture_loc =
        gst_gl_shader_get_attribute_location (shader, "a_texcoord");
  }

  g_hash_table_insert (depthprocess->shaderstable, (gchar *) shader_name, shader);

  return shader;
}

static inline gboolean
gst_gl_depthprocess_filters_is_property_supported (const GstGLDepthProcessFilterDescriptor
    * descriptor, gint property)
{
  /* generic filter (NULL descriptor) supports all properties */
  return !descriptor || (descriptor->supported_properties & property);
}

static const GstGLDepthProcessFilterDescriptor *
gst_gl_depthprocess_filters_descriptors (void)
{
  static GstGLDepthProcessFilterDescriptor *descriptors = NULL;
  if (!descriptors) {
    const GEnumValue *e;
    const GEnumValue *effect = gst_gl_depthprocess_get_depthprocess ();

    guint n_filters = 0, i;

    for (e = effect; NULL != e->value_nick; ++e, ++n_filters) {
    }

    descriptors = g_new0 (GstGLDepthProcessFilterDescriptor, n_filters + 1);
    for (i = 0; i < n_filters; ++i, ++effect) {
      descriptors[i].effect = effect->value;
      descriptors[i].filter_name = effect->value_nick;
      descriptors[i].filter_longname = effect->value_name;
    }
  }
  return descriptors;
}

gboolean gst_depthprocess_register (GstPlugin *plugin, GstRank rank)
{
  static gsize registered = 0;

  if (g_once_init_enter (&registered)) {
    GTypeInfo info = {
      sizeof (GstGLDepthProcessClass),
      NULL,
      NULL,
      (GClassInitFunc) gst_gl_depthprocess_filter_class_init,
      NULL,
      NULL,
      sizeof (GstGLDepthProcess),
      0,
      NULL
    };
    GType generic_type =
        g_type_register_static (GST_TYPE_GL_DEPTHPROCESS, "GstGLDepthProcessGeneric",
        &info, 0);

    if (gst_element_register (plugin, "depth-process", rank, generic_type)) {
      const GstGLDepthProcessFilterDescriptor *filters;
      for (filters = gst_gl_depthprocess_filters_descriptors ();
          NULL != filters->filter_name; ++filters) {
        gchar *name = g_strdup_printf ("depth-process-%s", filters->filter_name);
        GTypeInfo info = {
          sizeof (GstGLDepthProcessClass),
          NULL,
          NULL,
          (GClassInitFunc) gst_gl_depthprocess_filter_class_init,
          NULL,
          filters,
          sizeof (GstGLDepthProcess),
          0,
          (GInstanceInitFunc) gst_gl_depthprocess_filter_init
        };
        GType type =
            g_type_register_static (GST_TYPE_GL_DEPTHPROCESS, name, &info, 0);
        if (!gst_element_register (plugin, name, rank, type)) {
          GST_WARNING ("Could not register %s", name);
        }
        g_free (name);
      }
    }
    g_once_init_leave (&registered, generic_type);
  }
  return registered;
}

static void update_width_height(GstGLFilter *filter, GstGLDepthProcess *depthprocess)
{
    depthprocess->width = GST_VIDEO_INFO_WIDTH(&filter->in_info);
    depthprocess->height = GST_VIDEO_INFO_HEIGHT(&filter->in_info);
    depthprocess->format = GST_VIDEO_INFO_FORMAT(&filter->in_info);
}