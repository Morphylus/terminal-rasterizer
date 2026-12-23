#include "geometry.h"
#include "vec.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define START_CAPACITY 8
#define LINE_BUFFER_CAPACITY 32

void OBJ_Deinit(OBJ *obj) {
  if (obj != NULL) {
    free(obj->vertex_normals);
    free(obj->vertex_colors);
    free(obj->face_indices);
    free(obj->vertices);
    free(obj);
  }
}

OBJ *OBJ_from_path(const char *path) {
  Vec3f *vertices = (Vec3f *)malloc(START_CAPACITY * sizeof(Vec3f));
  Vec3i *faces = (Vec3i *)malloc(START_CAPACITY * sizeof(Vec3i));
  Vec3f *vertex_normals = (Vec3f *)malloc(START_CAPACITY * sizeof(Vec3f));
  Vec3f *vertex_colors = (Vec3f *)malloc(START_CAPACITY * sizeof(Vec3f));
  OBJ *obj = (OBJ *)malloc(sizeof(OBJ));

  FILE *fp = fopen(path, "r");
  char line[LINE_BUFFER_CAPACITY];

  float x, y, z;
  uint32_t v0, v1, v2;
  char t;

  size_t n_vertices = 0;
  size_t n_faces = 0;
  size_t n_vertex_normals = 0;
  size_t n_vertex_colors = 0;
  size_t size_v = START_CAPACITY;
  size_t size_f = START_CAPACITY;
  size_t size_vn = START_CAPACITY;
  size_t size_vc = START_CAPACITY;

  if (fp != NULL) {
    while (fgets(line, sizeof(line), fp)) {
      if (line[0] == '\n')
        continue;

      sscanf(line, "%s", &t);

      if (t == 'v') {
        sscanf(line, "%*s %f %f %f %*s", &x, &y, &z);
        if (n_vertices == size_v) {
          vertices = (Vec3f *)realloc(vertices, (size_v *= 2) * sizeof(Vec3f));
        }
        vertices[n_vertices++] = (Vec3f){x, y, z};
      }

      if (t == 'n') {
        sscanf(line, "%*s %f %f %f %*s", &x, &y, &z);
        if (n_vertex_normals == size_vn) {
          vertex_normals =
              (Vec3f *)realloc(vertex_normals, (size_vn *= 2) * sizeof(Vec3f));
        }
        vertex_normals[n_vertex_normals++] = (Vec3f){x, y, z};
      }

      if (t == 'c') {
        sscanf(line, "%*s %f %f %f %*s", &x, &y, &z);
        if (n_vertex_colors == size_vc) {
          vertex_colors =
              (Vec3f *)realloc(vertex_colors, (size_vc *= 2) * sizeof(Vec3f));
        }
        vertex_colors[n_vertex_colors++] = (Vec3f){x, y, z};
      }

      if (t == 'f') {
        sscanf(line, "%*s %i %i %i %*s", &v0, &v1, &v2);
        if (n_faces == size_f) {
          faces = (Vec3i *)realloc(faces, (size_f *= 2) * sizeof(Vec3i));
        }
        faces[n_faces++] = (Vec3i){v0, v1, v2};
      }
    }
  }

  obj->vertices = vertices;
  obj->face_indices = faces;
  obj->vertex_normals = vertex_normals;
  obj->vertex_colors = vertex_colors;
  obj->n_vertices = n_vertices;
  obj->n_faces = n_faces;

  return obj;
}
