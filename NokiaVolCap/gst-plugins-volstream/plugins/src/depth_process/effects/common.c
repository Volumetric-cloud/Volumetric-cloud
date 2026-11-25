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
#include <string.h>
#include "depth_process.h"

void update_fragment_source(const char *filename, GstGLDepthProcess *effects)
{
  if(effects->fragment_source == NULL)
  {
    char *fragment_source_path = getenv("GLSL_FRAGMENT_SHADER_PATH");
    if(fragment_source_path == NULL)
    {
      printf("Error: Set GLSL_FRAGMENT_SHADER_PATH environment variable to glsl fragment shader code location\n");
      return;
    }

    //printf("Fragment shader source path-> %s \n", fragment_source_path);

    char *filename_with_path = (char *)calloc(1, strlen(fragment_source_path) + strlen(filename) + 2);
    if(filename_with_path)
    {
      strcpy(filename_with_path, fragment_source_path);
      strcat(filename_with_path, "/");
      strcat(filename_with_path, filename);
    }
    else
    {
      printf("Error: Unable to allocate memory\n");
      return;
    }

    FILE *file = fopen(filename_with_path, "r");
    if(!file)
    {
      printf("Error: Unable to open file %s\n", filename_with_path);
      return;
    }

    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);

    char *content = (char *)calloc(1, (size_t)file_size + 1);
    if(!content)
    {
      printf("Error: Memory allocation failed\n");
      return;
    }

    fread(content, file_size, 1, file);

    free(filename_with_path);

    fclose(file);

    effects->fragment_source = content;
  }
}
