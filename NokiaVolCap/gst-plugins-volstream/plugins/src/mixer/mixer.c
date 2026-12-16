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
#include "cJSON.h"
#include "mixer.h"
#include "render_callback.h"
#include "subprojects/gstreamer/subprojects/gst-plugins-base/gst-libs/gst/gl/gstglsl_private.h"

#define GST_CAT_DEFAULT gst_gl_vsmixer_debug
GST_DEBUG_CATEGORY_STATIC(GST_CAT_DEFAULT);

enum
{
  PROP_0,
  PROP_RENDERING_INFO
};

/* GObject methods */
static void gst_gl_vsmixer_set_property(GObject *object, guint prop_id, const GValue *value,
                                         GParamSpec *pspec);
static void gst_gl_vsmixer_get_property(GObject *object, guint prop_id, GValue *value,
                                         GParamSpec *pspec);

static void gst_gl_vsmixer_child_proxy_init(gpointer g_iface, gpointer iface_data);

#define DEBUG_INIT GST_DEBUG_CATEGORY_INIT(gst_gl_vsmixer_debug, "mixer", 0, "mixer");

G_DEFINE_TYPE_WITH_CODE(GstGLVSMixer, gst_gl_vsmixer, GST_TYPE_GL_NOK_MIXER,
                        G_IMPLEMENT_INTERFACE(GST_TYPE_CHILD_PROXY,
                                              gst_gl_vsmixer_child_proxy_init);
                        DEBUG_INIT);

static GstPad *gst_gl_vsmixer_request_new_pad(GstElement *element, GstPadTemplate *temp,
                                               const gchar *req_name, const GstCaps *caps);
static void gst_gl_vsmixer_release_pad(GstElement *element, GstPad *pad);

static void gst_gl_vsmixer_reset(GstGLNokMixer *mixer);
static gboolean gst_gl_vsmixer_set_caps(GstGLNokMixer *mixer, GstCaps *outcaps);

static gboolean gst_gl_vsmixer_process_textures(GstGLNokMixer *mixer, GstGLMemory *out_tex);
static gboolean gst_gl_vsmixer_callback(gpointer stuff);

static void gst_gl_vsmixer_class_init(GstGLVSMixerClass *klass)
{
  GstElementClass *element_class;
  GObjectClass *gobject_class;

  element_class = GST_ELEMENT_CLASS(klass);
  gobject_class = (GObjectClass *)klass;

  element_class->request_new_pad = GST_DEBUG_FUNCPTR(gst_gl_vsmixer_request_new_pad);
  element_class->release_pad     = GST_DEBUG_FUNCPTR(gst_gl_vsmixer_release_pad);

  gst_element_class_set_metadata(element_class, "VolStream Mixer", "Filter/Effect/Video",
                                 "VolStream Mixer",
                                 "Lukasz Kondrad <lukasz.kondrad@nokia.com>");

  GST_GL_NOK_MIXER_CLASS(klass)->set_caps         = gst_gl_vsmixer_set_caps;
  GST_GL_NOK_MIXER_CLASS(klass)->reset            = gst_gl_vsmixer_reset;
  GST_GL_NOK_MIXER_CLASS(klass)->process_textures = gst_gl_vsmixer_process_textures;

  gobject_class->set_property = gst_gl_vsmixer_set_property;
  gobject_class->get_property = gst_gl_vsmixer_get_property;

  g_object_class_install_property(
    gobject_class, PROP_RENDERING_INFO,
    g_param_spec_string("rendering-info-filepath", "File path to json file",
                        "Contains all information describing the patches", ".",
                        (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));
}

static void gst_gl_vsmixer_set_property(GObject *object, guint prop_id, const GValue *value,
                                         GParamSpec *pspec)
{
  GstGLVSMixer *vsmixer = GST_GL_VSMIXER(object);

  GST_OBJECT_LOCK(vsmixer);

  switch(prop_id)
  {
  case PROP_RENDERING_INFO:
    if(!g_value_get_string(value))
    {
      GST_WARNING("data-path property cannot be NULL");
      break;
    }
    if(vsmixer->renderInfo.rendering_info_filepath != NULL)
    {
      g_free(vsmixer->renderInfo.rendering_info_filepath);
      vsmixer->renderInfo.rendering_info_filepath = NULL;
    }
    vsmixer->renderInfo.rendering_info_filepath = g_value_dup_string(value);
    read_rendering_info_json(&vsmixer->renderInfo);

    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
    break;
  }

  GST_OBJECT_UNLOCK(vsmixer);
}

static void gst_gl_vsmixer_get_property(GObject *object, guint prop_id, GValue *value,
                                         GParamSpec *pspec)
{
  GstGLVSMixer *vsmixer = GST_GL_VSMIXER(object);

  GST_OBJECT_LOCK(vsmixer);
  switch(prop_id)
  {
  case PROP_RENDERING_INFO:
    g_value_set_string(value, vsmixer->renderInfo.rendering_info_filepath);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
    break;
  }
  GST_OBJECT_UNLOCK(vsmixer);
}

static void gst_gl_vsmixer_init(GstGLVSMixer *mosaic)
{
  mosaic->shader = NULL;

  mosaic->attr_position_loc      = -1;
  mosaic->attr_texture_loc       = -1;
  mosaic->attr_texture_type_loc  = -1;
  mosaic->attr_texture_index_loc = -1;
}

static GstPad *gst_gl_vsmixer_request_new_pad(GstElement *element, GstPadTemplate *templ,
                                               const gchar *req_name, const GstCaps *caps)
{
  GstPad *newpad;

  newpad = (GstPad *)GST_ELEMENT_CLASS(gst_gl_vsmixer_parent_class)
             ->request_new_pad(element, templ, req_name, caps);

  if(newpad == NULL) goto could_not_create;

  gst_child_proxy_child_added(GST_CHILD_PROXY(element), G_OBJECT(newpad), GST_OBJECT_NAME(newpad));

  return newpad;

could_not_create:
{
  GST_DEBUG_OBJECT(element, "could not create/add pad");
  return NULL;
}
}

static void gst_gl_vsmixer_release_pad(GstElement *element, GstPad *pad)
{
  GstGLVSMixer *gl_mosaic = GST_GL_VSMIXER(element);

  GST_DEBUG_OBJECT(gl_mosaic, "release pad %s:%s", GST_DEBUG_PAD_NAME(pad));

  gst_child_proxy_child_removed(GST_CHILD_PROXY(gl_mosaic), G_OBJECT(pad), GST_OBJECT_NAME(pad));

  GST_ELEMENT_CLASS(gst_gl_vsmixer_parent_class)->release_pad(element, pad);
}

static void gst_gl_vsmixer_reset(GstGLNokMixer *mixer)
{
  GstGLVSMixer *mosaic = GST_GL_VSMIXER(mixer);

  if(mosaic->shader) gst_object_unref(mosaic->shader);
  mosaic->shader = NULL;

  mosaic->attr_position_loc      = -1;
  mosaic->attr_texture_loc       = -1;
  mosaic->attr_texture_type_loc  = -1;
  mosaic->attr_texture_index_loc = -1;
}

static gboolean gst_gl_vsmixer_set_caps(GstGLNokMixer *mixer, GstCaps *outcaps)
{
  GstGLVSMixer *mosaic = GST_GL_VSMIXER(mixer);
  g_clear_object(&mosaic->shader);
  return TRUE;
}

static void _vsmixer_render(GstGLContext *context, GstGLVSMixer *vsmixer)
{
  GstGLNokMixer *mixer = GST_GL_NOK_MIXER(vsmixer);

  if(vsmixer->shader == NULL)
  {
    gboolean res = gst_gl_context_gen_shader(GST_GL_BASE_MIXER(mixer)->context, mixer_v_src,
                                             mixer_f_src, &vsmixer->shader);
    if(res)
    {
      printf("SHADER SUCCESS\n");
      fflush(stderr);
    }
    else
    {
      printf("SHADER FAIL\n");
      fflush(stderr);
    }
  }

  gst_gl_framebuffer_draw_to_texture(mixer->fbo, vsmixer->out_tex, gst_gl_vsmixer_callback,
                                     vsmixer);
}

static gboolean gst_gl_vsmixer_process_textures(GstGLNokMixer *mix, GstGLMemory *out_tex)
{
  GstGLVSMixer *vsmixer = GST_GL_VSMIXER(mix);
  GstGLContext *context   = GST_GL_BASE_MIXER(mix)->context;

  vsmixer->out_tex = out_tex;

  gst_gl_context_thread_add(context, (GstGLContextThreadFunc)_vsmixer_render, vsmixer);

  return TRUE;
}

/* opengl scene, params: input texture (not the output mixer->texture) */
static gboolean gst_gl_vsmixer_callback(gpointer stuff)
{
  return gst_gl_vsmixer_render_callback(stuff);
}

/* GstChildProxy implementation */
static GObject *gst_gl_vsmixer_child_proxy_get_child_by_index(GstChildProxy *child_proxy,
                                                               guint index)
{
  GstGLVSMixer *gl_mosaic = GST_GL_VSMIXER(child_proxy);
  GObject *obj             = NULL;

  GST_OBJECT_LOCK(gl_mosaic);
  obj = g_list_nth_data(GST_ELEMENT_CAST(gl_mosaic)->sinkpads, index);
  if(obj) gst_object_ref(obj);
  GST_OBJECT_UNLOCK(gl_mosaic);

  return obj;
}

static guint gst_gl_vsmixer_child_proxy_get_children_count(GstChildProxy *child_proxy)
{
  guint count              = 0;
  GstGLVSMixer *gl_mosaic = GST_GL_VSMIXER(child_proxy);

  GST_OBJECT_LOCK(gl_mosaic);
  count = GST_ELEMENT_CAST(gl_mosaic)->numsinkpads;
  GST_OBJECT_UNLOCK(gl_mosaic);
  GST_INFO_OBJECT(gl_mosaic, "Children Count: %d", count);

  return count;
}

static void gst_gl_vsmixer_child_proxy_init(gpointer g_iface, gpointer iface_data)
{
  GstChildProxyInterface *iface = g_iface;

  iface->get_child_by_index = gst_gl_vsmixer_child_proxy_get_child_by_index;
  iface->get_children_count = gst_gl_vsmixer_child_proxy_get_children_count;
}
