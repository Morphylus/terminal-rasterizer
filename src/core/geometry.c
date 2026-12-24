#include "geometry.h"
#include "vec.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define START_CAPACITY 8
#define LINE_BUFFER_CAPACITY 128

bool contains(const BBox box, const Vec3f point) {
  return box.min_x <= point.x && box.max_x >= point.x && box.min_y <= point.y &&
         box.max_y >= point.y;
}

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
  Vec3i *face_normal_indices = (Vec3i *)malloc(START_CAPACITY * sizeof(Vec3i));
  Vec3f *vertex_normals = (Vec3f *)malloc(START_CAPACITY * sizeof(Vec3f));
  Vec3f *vertex_colors = (Vec3f *)malloc(START_CAPACITY * sizeof(Vec3f));
  OBJ *obj = (OBJ *)malloc(sizeof(OBJ));

  FILE *fp = fopen(path, "r");
  char line[LINE_BUFFER_CAPACITY];

  float x, y, z;
  uint32_t v0, v1, v2, fn0, fn1, fn2;
  char t;

  size_t n_vertices = 0;
  size_t n_faces = 0;
  size_t n_vertex_normals = 0;
  size_t n_vertex_colors = 0;
  size_t n_face_normals = 0;
  size_t size_v = START_CAPACITY;
  size_t size_f = START_CAPACITY;
  size_t size_fn = START_CAPACITY;
  size_t size_vn = START_CAPACITY;
  size_t size_vc = START_CAPACITY;

  if (fp != NULL) {
    while (fgets(line, sizeof(line), fp)) {
      if (line[0] == '\n' || line[0] == '#')
        continue;

      if (sscanf(line, "v %f %f %f %*s", &x, &y, &z) == 3) {
        if (n_vertices == size_v) {
          vertices = (Vec3f *)realloc(vertices, (size_v *= 2) * sizeof(Vec3f));
        }
        vertices[n_vertices++] = (Vec3f){x, y, z};
      }

      if (sscanf(line, "vn %f %f %f %*s", &x, &y, &z) == 3) {
        if (n_vertex_normals == size_vn) {
          vertex_normals =
              (Vec3f *)realloc(vertex_normals, (size_vn *= 2) * sizeof(Vec3f));
        }
        vertex_normals[n_vertex_normals++] = (Vec3f){x, y, z};
      }

      if (sscanf(line, "c %f %f %f %*s", &x, &y, &z) == 3) {
        if (n_vertex_colors == size_vc) {
          vertex_colors =
              (Vec3f *)realloc(vertex_colors, (size_vc *= 2) * sizeof(Vec3f));
        }
        vertex_colors[n_vertex_colors++] = (Vec3f){x, y, z};
      }

      if (sscanf(line, "f %i//%i %i//%i %i//%i %*s", &v0, &fn0, &v1, &fn1, &v2,
                 &fn2) == 6) {
        if (n_faces == size_f) {
          faces = (Vec3i *)realloc(faces, (size_f *= 2) * sizeof(Vec3i));
        }
        faces[n_faces++] = (Vec3i){v0 - 1, v1 - 1, v2 - 1};

        if (n_face_normals == size_fn) {
          face_normal_indices = (Vec3i *)realloc(
              face_normal_indices, (size_fn *= 2) * sizeof(Vec3i));
        }
        face_normal_indices[n_face_normals++] =
            (Vec3i){fn0 - 1, fn1 - 1, fn2 - 1};
      }
    }
  }

  obj->vertices = vertices;
  obj->face_indices = faces;
  obj->vertex_normals = vertex_normals;
  obj->vertex_colors = vertex_colors;
  obj->n_vertices = n_vertices;
  obj->face_normals_indices = face_normal_indices;
  obj->n_faces = n_faces;
  obj->n_vn = n_vertex_normals;
  obj->n_vc = n_vertex_colors;
  obj->n_face_normals = n_face_normals;

  return obj;
}
