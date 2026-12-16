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

/* How the camera views are packed in a layout, is explained in this file */
#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "mixer.h"

void set_view_layout(GstGLVSMixer *mosaic, GstGLFuncs *gl)
{
  if(!mosaic->vertex_buffer)
  {
    /* We get the with and height of the first pad and assume all are the same */
    GST_OBJECT_LOCK(mosaic);
    GstGLNokMixerPad *pad = GST_ELEMENT(mosaic)->sinkpads->data;
    guint width, height;
    width  = GST_VIDEO_INFO_WIDTH(&GST_VIDEO_AGGREGATOR_PAD(pad)->info);
    height = GST_VIDEO_INFO_HEIGHT(&GST_VIDEO_AGGREGATOR_PAD(pad)->info);
    GST_OBJECT_UNLOCK(mosaic);

    if(width == 0 || height == 0)
    {
      return FALSE;
    }

    if(mosaic->renderInfo.clip_br_x[0] == 0 || mosaic->renderInfo.clip_br_x[0] > (width - 1))
    {
      mosaic->renderInfo.clip_br_x[0] = width - 1;
    }

    if(mosaic->renderInfo.clip_br_y[0] == 0 || mosaic->renderInfo.clip_br_y[0] > (height - 1))
    {
      mosaic->renderInfo.clip_br_y[0] = height - 1;
    }

    gfloat clip_tl_x_norm = mosaic->renderInfo.clip_tl_x[0] / (width - 1.0);
    gfloat clip_tl_y_norm = mosaic->renderInfo.clip_tl_y[0] / (height - 1.0);
    gfloat clip_br_x_norm = mosaic->renderInfo.clip_br_x[0] / (width - 1.0);
    gfloat clip_br_y_norm = mosaic->renderInfo.clip_br_y[0] / (height - 1.0);

    const float type_depth = 1.0;
    const float type_color = 0.0;
    float texture_idx[]    = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};

    if(gl->GenVertexArrays)
    {
      gl->GenVertexArrays(1, &mosaic->vao);
      gl->BindVertexArray(mosaic->vao);
    }

    gl->GenBuffers(1, &mosaic->vertex_buffer);
    gl->BindBuffer(GL_ARRAY_BUFFER, mosaic->vertex_buffer);
    gl->GenBuffers(1, &mosaic->vbo_indices);
    gl->BindBuffer(GL_ELEMENT_ARRAY_BUFFER, mosaic->vbo_indices);

    switch (mosaic->renderInfo.camera_count)
    {
      case 1:
        /*
        (-1,-1)-----------------(1,-1)
          |                       |
          |        COLOR          |
          |                       |
          |                       |
        (-1,0)------------------(1,0)
          |                       |
          |       DEPTH           |
          |                       |
          |                       |
        (-1,1)------------------(1,1)
        */
        gfloat vertices_1[] = {
        /* DEPTH0 */
        1.0f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[0], 1.0f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[0], -1.0f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[0], -1.0f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[0],
        /* COLOR0 */
        1.0f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[1], 1.0f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[1], -1.0f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[1], -1.0f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[1]};

        const GLushort indices_1[] = {0, 1, 2, 0, 2, 3, 4, 5, 6, 4, 6, 7};

        gl->BufferData(GL_ARRAY_BUFFER, sizeof(vertices_1), vertices_1, GL_STATIC_DRAW);
        gl->BufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(vertices_1), indices_1, GL_STATIC_DRAW);

        break;

      case 2:
        /*
        (-1,-1)-----------------(0,-1)----------------(1,-1)
          |                       |                      |
          |     COLOR1            |      COLOR0          |
          |                       |                      |
          |                       |                      |
        (-1,0)------------------(0,0)-----------------(1,0)
          |                       |                      |
          |    DEPTH1             |     DEPTH0           |
          |                       |                      |
          |                       |                      |
        (-1,1)------------------(0,1)------------------(1,1)
        */
        gfloat vertices_2[] = {
        /* DEPTH0 */
        1.0f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[0], 1.0f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[0], 0.0f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[0], 0.0f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[0],
        /* COLOR0 */
        1.0f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[1], 1.0f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[1], 0.0f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[1], 0.0f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[1],
        /* DEPTH1 */
        0.0f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[2], 0.0f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[2], -1.0f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[2], -1.0f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[2],
        /* COLOR1 */
        0.0f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[3], 0.0f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[3], -1.0f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[3], -1.0f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[3]};

        const GLushort indices_2[] = {0, 1, 2, 0, 2, 3, 4, 5, 6, 4, 6, 7, 8, 9, 10, 8, 10, 11, 12, 13, 14, 12, 14, 15};

        gl->BufferData(GL_ARRAY_BUFFER, sizeof(vertices_2), vertices_2, GL_STATIC_DRAW);
        gl->BufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices_2), indices_2, GL_STATIC_DRAW);

        break;

      case 3:
        /*
        (-1,-1)----------------(-.333,-1)-------------(.333,-1)----------------(1,-1)
          |                       |                      |                    |
          |     COLOR2            |      COLOR1          |     COLOR0         |
          |                       |                      |                    |
          |                       |                      |                    |
        (-1,0)-----------------(-.333,0)--------------(.333,0)---------------(1,0)
          |                       |                      |                    |
          |    DEPTH2             |     DEPTH1           |      DEPTH0        |
          |                       |                      |                    |
          |                       |                      |                    |
        (-1,1)-----------------(-.333,1)--------------(.333,1)----------------(1,1)
        */
        gfloat vertices_3[] = {
        /* DEPTH0 */
        1.0f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[0], 1.0f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[0], 0.333f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[0], 0.333f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[0],
        /* COLOR0 */
        1.0f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[1], 1.0f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[1], 0.333f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[1], 0.333f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[1],
        /* DEPTH1 */
        0.333f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[2], 0.333f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[2], -0.333f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[2], -0.333f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[2],
        /* COLOR1 */
        0.333f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[3], 0.333f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[3], -0.333f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[3], -0.333f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[3],
        /* DEPTH2 */
        -0.333f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[4], -0.333f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[4], -1.0f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[4], -1.0f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[4],
        /* COLOR2 */
        -0.333f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[5], -0.333f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[5], -1.0f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[5], -1.0f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[5]};

        const GLushort indices_3[] = {0,  1,  2,  0,  2,  3,  4,  5,  6,  4,  6,  7,  8,  9,  10, 8,
                                    10, 11, 12, 13, 14, 12, 14, 15, 16, 17, 18, 16, 18, 19, 20, 21,
                                    22, 20, 22, 23};

        gl->BufferData(GL_ARRAY_BUFFER, sizeof(vertices_3), vertices_3, GL_STATIC_DRAW);
        gl->BufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices_3), indices_3, GL_STATIC_DRAW);

        break;

      case 4:
      /*
      (-1,-1)------------------(0,-1)-----------------(1,-1)
        |                       |                      |
        |     COLOR3            |      COLOR2          |
        |                       |                      |
        |                       |                      |
      (-1,-.5)-----------------(0,-.5)----------------(1,-.5)
        |                       |                      |
        |    COLOR1             |      COLOR0          |
        |                       |                      |
        |                       |                      |
      (-1,0)-------------------(0,0)------------------(1,0)
        |                       |                      |
        |    DEPTH3             |     DEPTH2           |
        |                       |                      |
        |                       |                      |
      (-1,.5)------------------(0,.5)-----------------(1,.5)
        |                       |                      |
        |    DEPTH1             |     DEPTH0           |
        |                       |                      |
        |                       |                      |
      (-1,1)-------------------(0,1)------------------(1,1)
      */
        gfloat vertices_4[] = {
        /* DEPTH0 */
        1.0f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[0], 1.0f, 0.5f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[0], 0.0f, 0.5f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[0], 0.0f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[0],
        /* COLOR0 */
        1.0f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[1], 1.0f, -0.5f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[1], 0.0f, -0.5f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[1], 0.0f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[1],
        /* DEPTH1 */
        0.0f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[2], 0.0f, 0.5f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[2], -1.0f, 0.5f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[2], -1.0f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[2],
        /* COLOR1 */
        0.0f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[3], 0.0f, -0.5f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[3], -1.0f, -0.5f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[3], -1.0f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[3],
        /* DEPTH2 */
        1.0f, 0.5f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[4], 1.0f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[4], 0.0f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[4], 0.0f, 0.5f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[4],
        /* COLOR2 */
        1.0f, -0.5f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[5], 1.0f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[5], 0.0f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[5], 0.0f, -0.5f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[5],
        /* DEPTH3 */
        0.0f, 0.5f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[6], 0.0f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[6], -1.0f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[6], -1.0f, 0.5f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[6],
        /* COLOR3 */
        0.0f, -0.5f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[7], 0.0f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[7], -1.0f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[7], -1.0f, -0.5f, 0.0f,
        clip_tl_x_norm, clip_br_y_norm, type_color, texture_idx[7]};

        const GLushort indices_4[] = {0,  1,  2,  0,  2,  3,  4,  5,  6,  4,  6,  7,  8,  9,  10, 8,
                                    10, 11, 12, 13, 14, 12, 14, 15, 16, 17, 18, 16, 18, 19, 20, 21,
                                    22, 20, 22, 23, 24, 25, 26, 24, 26, 27, 28, 29, 30, 28, 30, 31};

        gl->BufferData(GL_ARRAY_BUFFER, sizeof(vertices_4), vertices_4, GL_STATIC_DRAW);
        gl->BufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices_4), indices_4, GL_STATIC_DRAW);

        break;

      case 5:
        /*
        (-1,-1)----------------(-.6,-1)-----------------(-.2,-1)-----------------(.2,-1)------------------(.6,-1)------------------(1,-1)
          |                       |                      |                       |                       |                       |
          |    COLOR4             |      COLOR3          |      COLOR2           |       COLOR1          |      COLOR0           |
          |                       |                      |                       |                       |                       |
          |                       |                      |                       |                       |                       |
        (-1,0)-----------------(-.6,0)-----------------(-.2,0)-----------------(.2,0)------------------(.6,0)-------------------(1,0)
          |                       |                      |                       |                       |                       |
          |    DEPTH4             |     DEPTH3           |      DEPTH2           |       DEPTH1          |     DEPTH0            |
          |                       |                      |                       |                       |                       |
          |                       |                      |                       |                       |                       |
        (-1,1)-----------------(-.6,1)-----------------(-.2,1)------------------(.2,1)-----------------(.6,1)-------------------(1,1)
        */
        gfloat vertices_5[] = {
        /* DEPTH0 */
        1.0f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[0], 1.0f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[0], 0.6f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[0], 0.6f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[0],
        /* COLOR0 */
        1.0f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[1], 1.0f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[1], 0.6, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[1], 0.6f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[1],
        /* DEPTH1 */
        0.6f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[2], 0.6f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[2], 0.2f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[2], 0.2f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[2],
        /* COLOR1 */
        0.6f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[3], 0.6f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[3], 0.2f, -1.0f, -1.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[3], 0.2f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[3],
        /* DEPTH2 */
        0.2f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[4], 0.2f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[4], -0.2f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[4], -0.2f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[4],
        /* COLOR2 */
        0.2f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[5], 0.2f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[5], -0.2f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[5], -0.2f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[5],
        /* DEPTH3 */
        -0.2f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[6], -0.2f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[6], -0.6f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[6], -0.6f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[6],
        /* COLOR3 */
        -0.2f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[7], -0.2f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[7], -0.6f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[7], - 0.6f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_br_y_norm, type_color, texture_idx[7],
        /* DEPTH4 */
        -0.6f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[8], -0.6f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[8], -1.0f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[8], -1.0f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[8],
        /* COLOR4 */
        -0.6f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[9], -0.6f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[9], -1.0f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[9], -1.0f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[9]};

        const GLushort indices_5[] = {0,  1,  2,  0,  2,  3,
                                      4,  5,  6,  4,  6,  7,
                                      8,  9,  10, 8, 10, 11,
                                      12, 13, 14, 12, 14, 15,
                                      16, 17, 18, 16, 18, 19,
                                      20, 21, 22, 20, 22, 23,
                                      24, 25, 26, 24, 26, 27,
                                      28, 29, 30, 28, 30, 31,
                                      32, 33, 34, 32, 34, 35,
                                      36, 37, 38, 36, 38, 39
                                     };

        gl->BufferData(GL_ARRAY_BUFFER, sizeof(vertices_5), vertices_5, GL_STATIC_DRAW);
        gl->BufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices_5), indices_5, GL_STATIC_DRAW);

        break;

      case 6:
     /*
      (-1,-1)----------------(-.33,-1)---------------(.33,-1)-----------------(1,-1)
        |                       |                      |                       |
        |     COLOR5            |     COLOR4           |       COLOR3          |
        |                       |                      |                       |
        |                       |                      |                       |
      (-1,-.5)---------------(-.33,-.5)--------------(.33,-.5)----------------(1,-.5)
        |                       |                      |                       |
        |    COLOR2             |     COLOR1           |       COLOR0          |
        |                       |                      |                       |
        |                       |                      |                       |
      (-1,0)-----------------(-.33,0)----------------(.33,0)------------------(1,0)
        |                       |                      |                       |
        |    DEPTH5             |     DEPTH4           |      DEPTH3           |
        |                       |                      |                       |
        |                       |                      |                       |
      (-1,.5)----------------(-.33,.5)---------------(.33,.5)-----------------(1,.5)
        |                       |                      |                       |
        |    DEPTH2             |     DEPTH1           |      DEPTH0           |
        |                       |                      |                       |
        |                       |                      |                       |
      (-1,1)-----------------(-.33,1)----------------(.33,1)------------------(1,1)
      */

        gfloat vertices_6[] = {
        /* DEPTH0 */
        1.0f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[0], 1.0f, 0.5f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[0], 0.33f, 0.5f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[0], 0.33f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[0],
        /* COLOR0 */
        1.0f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[1], 1.0f, -0.5f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[1], 0.33, -0.5f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[1], 0.33f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[1],
        /* DEPTH1 */
        0.33f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[2], 0.33f, 0.5f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[2], -0.33f, 0.5f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[2], -0.33f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[2],
        /* COLOR1 */
        0.33f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[3], 0.33f, -0.5f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[3], -0.33f, -0.5f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[3], -0.33f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[3],
        /* DEPTH2 */
        -0.33f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[4], -0.33f, 0.5f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[4], -1.0f, 0.5f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[4], -1.0f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[4],
        /* COLOR2 */
        -0.33f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[5], -0.33f, -0.5f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[5], -1.0f, -0.5f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[5], -1.0f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[5],
        /* DEPTH3 */
        1.0f, 0.5f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[6], 1.0f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[6], 0.33f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[6], 0.33f, 0.5f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[6],
        /* COLOR3 */
        1.0f, -0.5f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[7], 1.0f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[7], 0.33f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[7], 0.33f, -0.5f, 0.0f,
        clip_tl_x_norm, clip_br_y_norm, type_color, texture_idx[7],
        /* DEPTH4 */
        0.33f, 0.5f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[8], 0.33f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[8], -0.33f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[8], -0.33f, 0.5f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[8],
        /* COLOR4 */
        0.33f, -0.5f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[9], 0.33f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[9], -0.33f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[9], -0.33f, -0.5f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[9],
        /* DEPTH5 */
        -0.33f, 0.5f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[10], -0.33f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[10], -1.0f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[10], -1.0f, 0.5f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[10],
        /* COLOR5 */
        -0.33f, -0.5f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[11], -0.33f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[11], -1.0f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[11], -1.0f, -0.5f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[11]};

        const GLushort indices_6[] = {0,  1,  2,  0,  2,  3,
                                      4,  5,  6,  4,  6,  7,
                                      8,  9,  10, 8, 10, 11,
                                      12, 13, 14, 12, 14, 15,
                                      16, 17, 18, 16, 18, 19,
                                      20, 21, 22, 20, 22, 23,
                                      24, 25, 26, 24, 26, 27,
                                      28, 29, 30, 28, 30, 31,
                                      32, 33, 34, 32, 34, 35,
                                      36, 37, 38, 36, 38, 39,
                                      40, 41, 42, 40, 42, 43,
                                      44, 45, 46, 44, 46, 47
                                      };

        gl->BufferData(GL_ARRAY_BUFFER, sizeof(vertices_6), vertices_6, GL_STATIC_DRAW);
        gl->BufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices_6), indices_6, GL_STATIC_DRAW);

        break;

      case 7:
      /*
      (-1,-1)------------(-.7142,-1)------------(-.4285,-1)-------------(-.1428,-1)--------------(.1428,-1)--------------(.4285,-1)--------------(.7142,-1)------------------(1,-1)
        |                       |                      |                       |                       |                       |                       |                       |
        |     COLOR6            |      COLOR5          |      COLOR4           |       COLOR3          |       COLOR2          |       COLOR1          |        COLOR0         |
        |                       |                      |                       |                       |                       |                       |                       |
        |                       |                      |                       |                       |                       |                       |                       |
      (-1,0)-------------(-.7142,0)-------------(-.4285,0)--------------(-.1428,0)---------------(.1428,0)---------------(.4285,0)---------------(.7142,0)-------------------(1,0)
        |                       |                      |                       |                       |                       |                       |                       |
        |     DEPTH6            |      DEPTH5          |      DEPTH4           |       DEPTH3          |       DEPTH2          |       DEPTH1          |        DEPTH0         |
        |                       |                      |                       |                       |                       |                       |                       |
        |                       |                      |                       |                       |                       |                       |                       |
      (-1,1)-------------(-.7142,1)-------------(-.4285,1)--------------(-.1428,1)---------------(.1428,1)---------------(.4285,1)---------------(.7142,1)--------------------(1,1)
      */

        gfloat vertices_7[] = {
        /* DEPTH0 */
        1.0f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[0], 1.0f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[0], 0.7142f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[0], 0.7142f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[0],
        /* COLOR0 */
        1.0f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[1], 1.0f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[1], 0.7142, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[1], 0.7142f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[1],
        /* DEPTH1 */
        0.7142f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[2], 0.7142f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[2], 0.4285f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[2], 0.4285f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[2],
        /* COLOR1 */
        0.7142f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[3], 0.7142f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[3], 0.4285f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[3], 0.4285f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[3],
        /* DEPTH2 */
        0.4285f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[4], 0.4285f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[4], 0.1428f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[4], 0.1428f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[4],
        /* COLOR2 */
        0.4285f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[5], 0.4285f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[5], 0.1428f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[5], 0.1428f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[5],
        /* DEPTH3 */
        0.1428f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[6], 0.1428f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[6], -0.1428f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[6], -0.1428f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[6],
        /* COLOR3 */
        0.1428f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[7], 0.1428f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[7], -0.1428f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[7], -0.1428f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_br_y_norm, type_color, texture_idx[7],
        /* DEPTH4 */
        -0.1428f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[8], -0.1428f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[8], -0.4285f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[8], -0.4285f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[8],
        /* COLOR4 */
        -0.1428f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[9], -0.1428f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[9], -0.4285f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[9], -0.4285f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[9],
        /* DEPTH5 */
        -0.4285f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[10], -0.4285f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[10], -0.7142f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[10], -0.7142f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[10],
        /* COLOR5 */
        -0.4285f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[11], -0.4285f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[11], -0.7142f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[11], -0.7142f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[11],
        /* DEPTH6 */
        -0.7142f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[12], -0.7142f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[12], -1.0f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[12], -1.0f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[12],
        /* COLOR6 */
        -0.7142f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[13], -0.7142f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[13], -1.0f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[13], -1.0f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[13]};

        const GLushort indices_7[] = {0,  1,  2,  0,  2,  3,
                                      4,  5,  6,  4,  6,  7,
                                      8,  9,  10, 8, 10, 11,
                                      12, 13, 14, 12, 14, 15,
                                      16, 17, 18, 16, 18, 19,
                                      20, 21, 22, 20, 22, 23,
                                      24, 25, 26, 24, 26, 27,
                                      28, 29, 30, 28, 30, 31,
                                      32, 33, 34, 32, 34, 35,
                                      36, 37, 38, 36, 38, 39,
                                      40, 41, 42, 40, 42, 43,
                                      44, 45, 46, 44, 46, 47,
                                      48, 49, 50, 48, 50, 51,
                                      52, 53, 54, 52, 54, 55
                                    };

        gl->BufferData(GL_ARRAY_BUFFER, sizeof(vertices_7), vertices_7, GL_STATIC_DRAW);
        gl->BufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices_7), indices_7, GL_STATIC_DRAW);

        break;

      case 8:
      /*
      (-1,-1)----------------(-.5,-1)-----------------(0,-1)-----------------(.5,-1)------------------(1,-1)
        |                       |                      |                       |                       |
        |     COLOR7            |      COLOR6          |      COLOR3           |       COLOR2          |
        |                       |                      |                       |                       |
        |                       |                      |                       |                       |
      (-1,-.5)----------------(-5,-.5)----------------(0,-.5)----------------(.5,-.5)-----------------(1,-.5)
        |                       |                      |                       |                       |
        |    COLOR5             |      COLOR4          |      COLOR1           |       COLOR0          |
        |                       |                      |                       |                       |
        |                       |                      |                       |                       |
      (-1,0)------------------(-5,0)------------------(0,0)------------------(.5,0)-------------------(1,0)
        |                       |                      |                       |                       |
        |    DEPTH7             |     DEPTH6           |      DEPTH3           |       DEPTH2          |
        |                       |                      |                       |                       |
        |                       |                      |                       |                       |
      (-1,.5)----------------(-.5,.5)-----------------(0,.5)-----------------(.5,.5)------------------(1,.5)
        |                       |                      |                       |                       |
        |    DEPTH5             |     DEPTH4           |      DEPTH1           |       DEPTH0          |
        |                       |                      |                       |                       |
        |                       |                      |                       |                       |
      (-1,1)-----------------(-.5,1)------------------(0,1)------------------(.5,1)-------------------(1,1)
      */

        gfloat vertices_8[] = {
        /* DEPTH0 */
        1.0f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[0], 1.0f, 0.5f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[0], 0.5f, 0.5f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[0], 0.5f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[0],
        /* COLOR0 */
        1.0f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[1], 1.0f, -0.5f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[1], 0.5, -0.5f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[1], 0.5f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[1],
        /* DEPTH1 */
        0.5f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[2], 0.5f, 0.5f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[2], 0.0f, 0.5f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[2], 0.0f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[2],
        /* COLOR1 */
        0.5f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[3], 0.5f, -0.5f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[3], 0.0f, -0.5f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[3], 0.0f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[3],
        /* DEPTH2 */
        1.0f, 0.5f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[4], 1.0f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[4], 0.5f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[4], 0.5f, 0.5f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[4],
        /* COLOR2 */
        1.0f, -0.5f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[5], 1.0f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[5], 0.5f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[5], 0.5f, -0.5f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[5],
        /* DEPTH3 */
        0.5f, 0.5f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[6], 0.5f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[6], 0.0f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[6], 0.0f, 0.5f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[6],
        /* COLOR3 */
        0.5f, -0.5f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[7], 0.5f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[7], 0.0f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[7], 0.0f, -0.5f, 0.0f,
        clip_tl_x_norm, clip_br_y_norm, type_color, texture_idx[7],

        /* DEPTH4 */
        0.0f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[8], 0.0f, 0.5f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[8], -0.5f, 0.5f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[8], -0.5f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[8],
        /* COLOR4 */
        0.0f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[9], 0.0f, -0.5f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[9], -0.5f, -0.5f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[9], -0.5f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[9],
        /* DEPTH5 */
        -0.5f, 1.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[10], -0.5f, 0.5f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[10], -1.0f, 0.5f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[10], -1.0f, 1.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[10],
        /* COLOR5 */
        -0.5f, 0.0f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[11], -0.5f, -0.5f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[11], -1.0f, -0.5f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[11], -1.0f, 0.0f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[11],
        /* DEPTH6 */
        0.0f, 0.5f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[12], 0.0f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[12], -0.5f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[12], -0.5f, 0.5f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[12],
        /* COLOR6 */
        0.0f, -0.5f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[13], 0.0f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[13], -0.5f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[13], -0.5f, -0.5f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_color, texture_idx[13],
        /* DEPTH7 */
        -0.5f, 0.5f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_depth, texture_idx[14], -0.5f, 0.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_depth, texture_idx[14], -1.0f, 0.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_depth, texture_idx[14], -1.0f, 0.5f, 0.0f, clip_tl_x_norm,
        clip_br_y_norm, type_depth, texture_idx[14],
        /* COLOR7 */
        -0.5f, -0.5f, 0.0f, clip_br_x_norm, clip_br_y_norm, type_color, texture_idx[15], -0.5f, -1.0f,
        0.0f, clip_br_x_norm, clip_tl_y_norm, type_color, texture_idx[15], -1.0f, -1.0f, 0.0f,
        clip_tl_x_norm, clip_tl_y_norm, type_color, texture_idx[15], -1.0f, -0.5f, 0.0f,
        clip_tl_x_norm, clip_br_y_norm, type_color, texture_idx[15]
        };

        const GLushort indices_8[] = {0,  1,  2,  0,  2,  3,
                                      4,  5,  6,  4,  6,  7,
                                      8,  9,  10, 8, 10, 11,
                                      12, 13, 14, 12, 14, 15,
                                      16, 17, 18, 16, 18, 19,
                                      20, 21, 22, 20, 22, 23,
                                      24, 25, 26, 24, 26, 27,
                                      28, 29, 30, 28, 30, 31,
                                      32, 33, 34, 32, 34, 35,
                                      36, 37, 38, 36, 38, 39,
                                      40, 41, 42, 40, 42, 43,
                                      44, 45, 46, 44, 46, 47,
                                      48, 49, 50, 48, 50, 51,
                                      52, 53, 54, 52, 54, 55,
                                      56, 57, 58, 56, 58, 59,
                                      60, 61, 62, 60, 62, 63
                                    };

        gl->BufferData(GL_ARRAY_BUFFER, sizeof(vertices_8), vertices_8, GL_STATIC_DRAW);
        gl->BufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices_8), indices_8, GL_STATIC_DRAW);

        break;

      default:
        printf("Error: %d cameras are not supported!", mosaic->renderInfo.camera_count);
        break;
    }
  }
}
