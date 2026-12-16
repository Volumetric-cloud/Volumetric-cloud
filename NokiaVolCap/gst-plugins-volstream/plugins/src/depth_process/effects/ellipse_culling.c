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

#include "depth_process.h"
#include "common.h"


void gst_gl_depthprocess_ellipse(GstGLDepthProcess *effects)
{
  GstGLFilter *filter = GST_GL_FILTER(effects);
  GstGLShader *shader = NULL;

  const char *filename;

  if(effects->temporal_cull == FALSE)
  {
    filename = "ellipse.glsl";
  }
  else
  {
    filename = "temporal_ellipse.glsl";
  }

  update_fragment_source(filename, effects);

  if(effects->fragment_source != NULL)
  {
    shader = gst_gl_depthprocess_get_fragment_shader(effects, "ellipse0", effects->fragment_source);

    gst_gl_shader_use(shader);

    gst_gl_shader_set_uniform_1i(shader, "depth_mode", effects->renderInfo.depth_mode);
    gst_gl_shader_set_uniform_1f(shader, "capture_width", (float)effects->renderInfo.capture_width);
    gst_gl_shader_set_uniform_1f(shader, "capture_height",
                                 (float)effects->renderInfo.capture_height);

    gst_gl_shader_set_uniform_3f(shader, "ellipse_origin", effects->renderInfo.ellipse_origin[0],
                                 effects->renderInfo.ellipse_origin[1],
                                 effects->renderInfo.ellipse_origin[2]);
    gst_gl_shader_set_uniform_1f(shader, "ellipse_aspect_ration",
                                 effects->renderInfo.ellipse_aspect_ration);
    gst_gl_shader_set_uniform_1f(shader, "ellipse_radius", effects->renderInfo.ellipse_radius);

    gst_gl_shader_set_uniform_1f(shader, "min_depth",
                                 effects->renderInfo.depth_min[effects->device_index]);
    gst_gl_shader_set_uniform_1f(shader, "max_depth",
                                 effects->renderInfo.depth_max[effects->device_index]);

    gst_gl_shader_set_uniform_1f(shader, "min_depth_color", effects->renderInfo.depth_min[0]);
    gst_gl_shader_set_uniform_1f(shader, "max_depth_color", effects->renderInfo.depth_max[0]);

    // camera intrinsics
    gst_gl_shader_set_uniform_1f(shader, "fx", effects->renderInfo.fx[effects->device_index]);
    gst_gl_shader_set_uniform_1f(shader, "fy", effects->renderInfo.fy[effects->device_index]);
    gst_gl_shader_set_uniform_1f(shader, "cx", effects->renderInfo.cx[effects->device_index]);
    gst_gl_shader_set_uniform_1f(shader, "cy", effects->renderInfo.cy[effects->device_index]);

    // camera extrinsics
    gst_gl_shader_set_uniform_matrix_4fv(shader, "extrinsics", 1, GL_TRUE,
                                         effects->renderInfo.extrinsics[effects->device_index]);

    // format
    gst_gl_shader_set_uniform_1i(shader, "format", effects->format);

    gst_gl_filter_render_to_target_with_shader(filter, effects->intexture, effects->outtexture,
                                               shader);
 }
}
