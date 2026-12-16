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


void gst_gl_depthprocess_linear_norm(GstGLDepthProcess *effects)
{
  GstGLFilter *filter = GST_GL_FILTER(effects);
  GstGLShader *shader = NULL;

  const char *filename = "linear_norm.glsl";

  update_fragment_source(filename, effects);

  if(effects->fragment_source != NULL)
  {
    shader = gst_gl_depthprocess_get_fragment_shader(effects, "linearnorm0", effects->fragment_source);

    gst_gl_shader_use(shader);

    gst_gl_shader_set_uniform_1f(shader, "capture_width", (float)effects->renderInfo.capture_width);
    gst_gl_shader_set_uniform_1f(shader, "capture_height",
                                 (float)effects->renderInfo.capture_height);

    gst_gl_shader_set_uniform_1f(shader, "min_depth",
                                 effects->renderInfo.depth_min[effects->device_index]);
    gst_gl_shader_set_uniform_1f(shader, "max_depth",
                                 effects->renderInfo.depth_max[effects->device_index]);

    // format
    gst_gl_shader_set_uniform_1i(shader, "format", effects->format);

    gst_gl_filter_render_to_target_with_shader(filter, effects->intexture, effects->outtexture,
                                               shader);
 }
}
