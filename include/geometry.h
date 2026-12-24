#pragma once

#include "vec.h"
#include <stddef.h>

typedef struct {
  Vec3i *face_indices;
  Vec3i *face_normals_indices;
  Vec3f *vertices;
  Vec3f *vertex_normals;
  Vec3f *vertex_colors;
  size_t n_vertices;
  size_t n_faces;
  size_t n_face_normals;
  size_t n_vn;
  size_t n_vc;
} OBJ;

typedef struct {
  float min_x;
  float max_x;
  float min_y;
  float max_y;
} BBox;

bool contains(const BBox box, Vec3f point);
OBJ *OBJ_from_path(const char *path);
void OBJ_Deinit(OBJ *obj);
