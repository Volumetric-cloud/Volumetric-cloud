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

#include <stdio.h>
#include <stdlib.h>
#include "cJSON.h"
#include "rendering_info.h"

void read_rendering_info_json(RenderInfo *renderInfo)
{
  unsigned int json_size = 0;
  FILE *fptr             = fopen(renderInfo->rendering_info_filepath, "r");

  if(fptr == NULL)
  {
    fprintf(stderr, "Failed to open file %s\n", renderInfo->rendering_info_filepath);
    return;
  }

  /* Get the buffer size */
  fseek(fptr, 0, SEEK_END);
  json_size = ftell(fptr);
  /* Set position of stream to the beginning */
  fseek(fptr, 0, SEEK_SET);
  /* Allocate the buffer (no need to initialize it with calloc) */
  char *json_buffer = malloc((json_size) * sizeof(char));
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
    renderInfo->camera_count = numCameras->valueint;
  }

  ////// depth mode
  const cJSON *depthMode = cJSON_GetObjectItemCaseSensitive(stream_config_json, "depthMode");

  if(cJSON_IsNumber(depthMode))
  {
    // fprintf(stderr, "Depth mode in json %d\n", depthMode->valueint);
    renderInfo->depth_mode = depthMode->valueint;
  }

  ////// camera count
  const cJSON *orgFrameWidth =
    cJSON_GetObjectItemCaseSensitive(stream_config_json, "orgFrameWidth");

  if(cJSON_IsNumber(orgFrameWidth))
  {
    // fprintf(stderr, "Number cameras in json %d\n", numCameras->valueint);
    renderInfo->capture_width = orgFrameWidth->valueint;
  }

  ////// camera count
  const cJSON *orgFrameHeight =
    cJSON_GetObjectItemCaseSensitive(stream_config_json, "orgFrameHeight");

  if(cJSON_IsNumber(orgFrameHeight))
  {
    // fprintf(stderr, "Number cameras in json %d\n", numCameras->valueint);
    renderInfo->capture_height = orgFrameHeight->valueint;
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
      //fprintf(stderr, "Patch %d min %f %f\n", index, min->valuedouble, max->valuedouble);
      renderInfo->depth_min[index] = min->valuedouble;
      renderInfo->depth_max[index] = max->valuedouble;
      index++;
    }
  }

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
            renderInfo->patch_color_tl_x[index] = value->valueint;
          }
          else if(i == 1)
          {
            // fprintf(stderr, "Patch %d lt_y value %d\n", index, value->valueint);
            renderInfo->patch_color_tl_y[index] = value->valueint;
          }
          else if(i == 2)
          {
            // fprintf(stderr, "Patch %d br_x value %d\n", index, value->valueint);
            renderInfo->patch_color_br_x[index] = value->valueint;
          }
          else if(i == 3)
          {
            // fprintf(stderr, "Patch %d br_y value %d\n", index, value->valueint);
            renderInfo->patch_color_br_y[index] = value->valueint;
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
            renderInfo->patch_depth_tl_x[index] = value->valueint;
          }
          else if(i == 1)
          {
            // fprintf(stderr, "Patch depth %d lt_y value %d\n", index, value->valueint);
            renderInfo->patch_depth_tl_y[index] = value->valueint;
          }
          else if(i == 2)
          {
            // fprintf(stderr, "Patch depth %d br_x value %d\n", index, value->valueint);
            renderInfo->patch_color_br_x[index] = value->valueint;
          }
          else if(i == 3)
          {
            // fprintf(stderr, "Patch depth %d br_y value %d\n", index, value->valueint);
            renderInfo->patch_depth_br_y[index] = value->valueint;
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
            //fprintf(stderr, "Clip %d lt_x value %d\n", index, value->valueint);
            renderInfo->clip_tl_x[index] = value->valueint;
          }
          else if(i == 1)
          {
            //fprintf(stderr, "Clip %d lt_y value %d\n", index, value->valueint);
            renderInfo->clip_tl_y[index] = value->valueint;
          }
          else if(i == 2)
          {
            //fprintf(stderr, "Clip %d br_x value %d\n", index, value->valueint);
            renderInfo->clip_br_x[index] = value->valueint;
          }
          else if(i == 3)
          {
            //fprintf(stderr, "Clip %d br_y value %d\n", index, value->valueint);
            renderInfo->clip_br_y[index] = value->valueint;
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
            renderInfo->fx[index] = value->valuedouble;
          }
          else if(i == 1)
          {
            // fprintf(stderr, "Patch %d fy value %f\n", index, value->valuedouble);
            renderInfo->fy[index] = value->valuedouble;
          }
          else if(i == 2)
          {
            // fprintf(stderr, "Patch %d cx value %f\n", index, value->valuedouble);
            renderInfo->cx[index] = value->valuedouble;
          }
          else if(i == 3)
          {
            // fprintf(stderr, "Patch %d cy value %f\n", index, value->valuedouble);
            renderInfo->cy[index] = value->valuedouble;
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
          renderInfo->extrinsics[index][i] = value->valuedouble;
          i++;
        }
      }
    }

    index++;
  }

  ////// ellipse
  const cJSON *ellipse = cJSON_GetObjectItemCaseSensitive(stream_config_json, "ellipse");

  cJSON *values = cJSON_GetObjectItemCaseSensitive(ellipse, "origin");

  if(cJSON_IsArray(values))
  {
    const cJSON *value = NULL;
    int i              = 0;
    cJSON_ArrayForEach(value, values)
    {
      if(cJSON_IsNumber(value))
      {
        //fprintf(stderr, "ellipse origin %d %f\n", i, value->valuedouble);
        renderInfo->ellipse_origin[i] = value->valuedouble;
        i++;
      }
    }
  }

  ////// ellipse radius
  const cJSON *radius =
    cJSON_GetObjectItemCaseSensitive(ellipse, "radius");

  if(cJSON_IsNumber(radius))
  {
    //fprintf(stderr, "ellipse radius %f\n", radius->valuedouble);
    renderInfo->ellipse_radius = radius->valuedouble;
  }

  ////// ellipse aspect_ratio
  const cJSON *aspect_ratio =
    cJSON_GetObjectItemCaseSensitive(ellipse, "aspect_ratio");

  if(cJSON_IsNumber(aspect_ratio))
  {
    //fprintf(stderr, "ellipse aspect ratio %f\n", aspect_ratio->valuedouble);
    renderInfo->ellipse_aspect_ration = aspect_ratio->valuedouble;
  }

  cJSON_Delete(stream_config_json);
  stream_config_json = NULL;
  free(json_buffer);
  json_buffer = NULL;

  return;
}
