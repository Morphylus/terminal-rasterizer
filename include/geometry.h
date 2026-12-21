#pragma once

#include "vec.h"
#include <stddef.h>

typedef struct {
  Vec3i *face_indices;
  Vec3f *vertices;
  Vec3f *vertex_normals;
  Vec3f *vertex_colors;
  size_t n_vertices;
  size_t n_faces;
  size_t n_vn;
} OBJ;

OBJ *OBJ_from_path(const char *path);
void OBJ_Deinit(OBJ *obj);
