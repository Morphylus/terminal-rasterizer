#include "renderer.h"
#include "geometry.h"
#include "vec.h"
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void world_to_camera(Mat4f *mat, const Camera *camera) {
  Mat4f transform;

  look_at(&transform, camera->position, camera->look_at, camera->up);
  mat4f_inv(mat, &transform);
}

Renderer *Renderer_Init(const Camera *camera, const Window *window) {
  Renderer *renderer = (Renderer *)malloc(sizeof(Renderer));
  Mat4f *world_to_camera = (Mat4f *)calloc(1, sizeof(Mat4f));
  Mat4f *projection_matrix = (Mat4f *)calloc(1, sizeof(Mat4f));
  uint32_t *frame_buffer_a =
      (uint32_t *)calloc(window->width * window->height, sizeof(uint32_t));
  uint32_t *frame_buffer_b =
      (uint32_t *)calloc(window->width * window->height, sizeof(uint32_t));
  float *depth_buffer =
      (float *)calloc(window->width * window->height, sizeof(float));

  for (size_t i = 0; i < window->width * window->height; i++) {
    depth_buffer[i] = -FLT_MAX;
  }

  renderer->camera = camera;
  renderer->is_first_draw = true;
  renderer->world_to_camera = world_to_camera;
  renderer->projection_matrix = projection_matrix;
  renderer->main_buffer = frame_buffer_a;
  renderer->alt_buffer = frame_buffer_b;
  renderer->depth_buffer = depth_buffer;
  renderer->window = window;

  return renderer;
}

void Renderer_Deinit(Renderer *renderer) {
  if (renderer != NULL) {
    free(renderer->main_buffer);
    free(renderer->alt_buffer);
    free(renderer->world_to_camera);
    free(renderer->projection_matrix);
    free(renderer->depth_buffer);
    free(renderer);
  }
}

void set_projection_matrix(Mat4f *mat, const Camera *camera,
                           const Window *window) {
  float aspect = (float)window->width / (float)window->height;
  float scale = 1.f / tanf((camera->angle_of_view * 0.5) * (M_PI / 180.f));
  Vec4f *m = (Vec4f *)mat;
  m[0][0] = scale;
  m[1][1] = -scale * aspect;
  m[2][2] = -camera->far_clip_plane /
            (camera->far_clip_plane - camera->near_clip_plane);
  m[2][3] = -(camera->far_clip_plane * camera->near_clip_plane) /
            (camera->far_clip_plane - camera->near_clip_plane);
  m[3][2] = -1.f;
  m[3][3] = 0.f;
};

void look_at(Mat4f *mat, const Vec3f from, const Vec3f target, const Vec3f up) {
  Vec3f forward = normalize(sub(from, target));
  Vec3f right = normalize(cross(up, forward));
  Vec3f upwards = cross(forward, right);

  Vec4f *m = (Vec4f *)mat->m;
  m[0][0] = right.x;
  m[1][0] = right.y;
  m[2][0] = right.z;
  m[3][0] = 0.f;
  m[0][1] = upwards.x;
  m[1][1] = upwards.y;
  m[2][1] = upwards.z;
  m[3][1] = 0.f;
  m[0][2] = forward.x;
  m[1][2] = forward.y;
  m[2][2] = forward.z;
  m[3][2] = 0.f;
  m[0][3] = from.x;
  m[1][3] = from.y;
  m[2][3] = from.z;
  m[3][3] = 1.f;
}

Vec3f get_pixel_coords(const Vec3f *vertex, const Renderer *renderer) {
  const Window *window = renderer->window;

  Vec4f camera_coords;
  Vec4f screen_coords;
  mul_mat_vec4f(&camera_coords, renderer->world_to_camera,
                &(Vec4f){vertex->x, vertex->y, vertex->z, 1.f});

  Vec4f *proj = renderer->projection_matrix->m;
  float w = proj[3][0] * camera_coords[0] + proj[3][1] * camera_coords[1] +
            proj[3][2] * camera_coords[2] + proj[3][3];
  mul_mat_vec4f(&screen_coords, renderer->projection_matrix, &camera_coords);
  screen_coords[0] /= w;
  screen_coords[1] /= w;
  screen_coords[3] /= w;

  Vec3f raster_coords = {.x = ((screen_coords[0] + 1.f) * 0.5 * window->width),
                         .y = ((screen_coords[1] + 1.f) * 0.5 * window->height),
                         .z = -screen_coords[2]};

  return raster_coords;
}

void draw_line(const Vec2i *raster_coords, uint32_t *image_buffer, Vec2i p0,
               Vec2i p1, const Window *window) {
  int x0 = p0.x;
  int x1 = p1.x;
  int y0 = p0.y;
  int y1 = p1.y;
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int err = dx + dy, e2;

  while (1) {
    if (0 <= x0 && x0 < window->width && 0 <= y0 && y0 < window->height) {
      image_buffer[x0 + y0 * window->width] = 0x00ff0000;
    }
    if (x0 == x1 && y0 == y1)
      break;
    e2 = 2 * err;
    if (e2 > dy) {
      err += dy;
      x0 += sx;
    }
    if (e2 < dx) {
      err += dx;
      y0 += sy;
    }
  }
}

float edge_function(const Vec3f v0, const Vec3f v1, const Vec3f p) {
  return (p.x - v0.x) * (v1.y - v0.y) - (p.y - v0.y) * (v1.x - v0.x);
}

Vec3f barycentric_coordinates(const Vec3f v0, const Vec3f v1, const Vec3f v2,
                              const Vec3f p) {
  float area = edge_function(v0, v1, v2);
  float w0 = edge_function(v1, v2, p);
  float w1 = edge_function(v2, v0, p);
  float w2 = edge_function(v0, v1, p);

  return (Vec3f){.x = w0 / area, .y = w1 / area, .z = w2 / area};
}

void draw_wire(const OBJ *obj, const Vec2i *raster_coords, Renderer *renderer) {
  for (int i = 0; i < obj->n_faces; i++) {
    Vec3i face = obj->face_indices[i];
    Vec2i v0 = raster_coords[face.x];
    Vec2i v1 = raster_coords[face.y];
    Vec2i v2 = raster_coords[face.z];

    draw_line(raster_coords, renderer->main_buffer, v0, v1, renderer->window);
    draw_line(raster_coords, renderer->main_buffer, v0, v2, renderer->window);
    draw_line(raster_coords, renderer->main_buffer, v1, v2, renderer->window);
  }
}

Vec3f interpolate_color(const OBJ *obj, const Vec3i face,
                        const Vec3f b_coords) {
  Vec3f c0 = scalar_mul(obj->vertex_colors[face.x], b_coords.x);
  Vec3f c1 = scalar_mul(obj->vertex_colors[face.y], b_coords.y);
  Vec3f c2 = scalar_mul(obj->vertex_colors[face.z], b_coords.z);

  return add(add(c0, c1), c2);
}

Vec3f interpolate_normal(const OBJ *obj, const Vec3i face,
                         const Vec3f b_coords) {
  Vec3f c0 = scalar_mul(obj->vertex_normals[face.x], b_coords.x);
  Vec3f c1 = scalar_mul(obj->vertex_normals[face.y], b_coords.y);
  Vec3f c2 = scalar_mul(obj->vertex_normals[face.z], b_coords.z);

  return add(add(c0, c1), c2);
}

Vec3f interpolate_position(const OBJ *obj, const Vec3i face,
                           const Vec3f b_coords) {
  Vec3f c0 = scalar_mul(obj->vertices[face.x], b_coords.x);
  Vec3f c1 = scalar_mul(obj->vertices[face.y], b_coords.y);
  Vec3f c2 = scalar_mul(obj->vertices[face.z], b_coords.z);

  return add(add(c0, c1), c2);
}

BBox get_face_bbox(const Vec3i face, const Vec3f *raster_coords) {
  Vec3f v0 = raster_coords[face.x];
  Vec3f v1 = raster_coords[face.y];
  Vec3f v2 = raster_coords[face.z];

  float x_min = fminf(v0.x, fminf(v1.x, v2.x));
  float y_min = fminf(v0.y, fminf(v1.y, v2.y));
  float x_max = fmaxf(v0.x, fmaxf(v1.x, v2.x));
  float y_max = fmaxf(v0.y, fmaxf(v1.y, v2.y));

  return (BBox){.min_x = (uint32_t)floor(x_min),
                .max_x = (uint32_t)ceil(x_max),
                .min_y = (uint32_t)floor(y_min),
                .max_y = (uint32_t)ceil(y_max)};
}

void draw_surface(const OBJ *obj, const Vec3f *raster_coords,
                  Renderer *renderer) {
  Vec3f light_pos = {.x = 4.f, .y = 4.f, .z = 4.f};
  Vec3f light_color = {.x = 1, .y = 1, .z = 1};

  float ambient_strength = 0.1f;
  float specular_strength = 0.5f;

  for (int f = 0; f < obj->n_faces; f++) {
    const BBox box = get_face_bbox(obj->face_indices[f], raster_coords);
    const Vec3i face_vertices = obj->face_indices[f];
    const Vec3i face_normals = obj->face_normals_indices[f];

    // Back face culling
    const Vec3f fn = normalize(cross(
        sub(obj->vertices[face_vertices.z], obj->vertices[face_vertices.x]),
        sub(obj->vertices[face_vertices.y], obj->vertices[face_vertices.x])));

    if (dot(sub(obj->vertices[face_vertices.x], renderer->camera->position),
            fn) < 0)
      continue;

    for (int x = box.min_x; x < box.max_x; x++) {
      for (int y = box.min_y; y < box.max_y; y++) {
        Vec3f b_coords = barycentric_coordinates(
            raster_coords[face_vertices.x], raster_coords[face_vertices.y],
            raster_coords[face_vertices.z], (Vec3f){.x = x, .y = y, .z = 0.f});

        if (b_coords.x < 0 || b_coords.y < 0 || b_coords.z < 0)
          continue;

        float depth = raster_coords[face_vertices.x].z * b_coords.x +
                      raster_coords[face_vertices.y].z * b_coords.y +
                      raster_coords[face_vertices.z].z * b_coords.z;

        // Fragment info
        Vec3f frag_pos = interpolate_position(obj, face_vertices, b_coords);
        Vec3f frag_normal =
            normalize(interpolate_normal(obj, face_normals, b_coords));
        Vec3f object_color =
            obj->n_vc == 0 ? (Vec3f){0.8f, 0.8f, 0.8f}
                           : interpolate_color(obj, face_vertices, b_coords);

        // Ambient light
        Vec3f ambient = scalar_mul(light_color, ambient_strength);

        // Diffuse
        Vec3f light_dir = normalize(sub(light_pos, frag_pos));
        float diff = fmaxf(dot(frag_normal, light_dir), 0.f);
        Vec3f diffuse = scalar_mul(light_color, diff);

        // Specular
        Vec3f view_pos = renderer->camera->position;
        Vec3f view_dir = normalize(sub(view_pos, frag_pos));
        Vec3f reflect_dir = reflect(negate(light_dir), frag_normal);
        float spec = powf(fmaxf(dot(view_dir, reflect_dir), 0.f), 32.f);
        Vec3f specular = scalar_mul(light_color, specular_strength * spec);

        // Final color
        Vec3f light = add(add(ambient, diffuse), specular);
        Vec3f color = c_wise_clamp(c_wise_mul(light, object_color), 0.f, 1.f);

        uint32_t frag_color = (uint8_t)(color.x * 255) << 24 |
                              (uint8_t)(color.y * 255) << 16 |
                              (uint8_t)(color.z * 255) << 8;

        size_t index = x + y * renderer->window->width;

        if (renderer->depth_buffer[index] < depth) {
          renderer->main_buffer[index] = frag_color;
          renderer->depth_buffer[index] = depth;
        }
      }
    }
  }
}

void draw_frame_diff(Renderer *renderer) {
  printf("\x1B[?2026h");
  for (size_t i = 0; i < renderer->window->height - 1; i += 2) {
    for (size_t j = 0; j < renderer->window->width; j++) {
      size_t index_upper = j + i * renderer->window->width;
      size_t index_lower = j + (i + 1) * renderer->window->width;

      // Skip drawing if its the same
      if (renderer->main_buffer[index_upper] ==
              renderer->alt_buffer[index_upper] &&
          renderer->main_buffer[index_lower] ==
              renderer->alt_buffer[index_lower] &&
          !renderer->is_first_draw) {
        continue;
      }

      uint32_t rgba_u = renderer->main_buffer[index_upper];
      uint32_t rgba_l = renderer->main_buffer[index_lower];
      uint8_t r_u = rgba_u >> 24;
      uint8_t g_u = rgba_u >> 16 & 0xff;
      uint8_t b_u = rgba_u >> 8 & 0xff;
      uint8_t r_l = rgba_l >> 24;
      uint8_t g_l = rgba_l >> 16 & 0xff;
      uint8_t b_l = rgba_l >> 8 & 0xff;

      printf("\x1B[%i;%iH", (int)i / 2, (int)j);
      printf("\x1B[48;2;%i;%i;%im", r_l, g_l, b_l);
      printf("\x1B[38;2;%i;%i;%im", r_u, g_u, b_u);
      printf("%s", "\u2580");
    }
  }
  printf("\x1B[?2026l");
  uint32_t *tmp_pointer = (uint32_t *)renderer->alt_buffer;
  renderer->alt_buffer = renderer->main_buffer;
  renderer->main_buffer = tmp_pointer;
  renderer->is_first_draw = false;

  // After done drawing buffer we clear the old one immediately
  memset(renderer->main_buffer, 0,
         renderer->window->width * renderer->window->height * sizeof(uint32_t));
  for (size_t i = 0; i < renderer->window->width * renderer->window->height;
       i++) {
    renderer->depth_buffer[i] = -FLT_MAX;
  }
}

void draw_frame_time(const Renderer *renderer, FrameTimeBuffer *ft_buffer,
                     float elapsed) {
  if (ft_buffer->buffer_size < ft_buffer->buffer_capacity) {
    ft_buffer->frame_times[ft_buffer->buffer_size++] = elapsed;
  } else {
    for (int i = ft_buffer->buffer_capacity - 1; i > 0; i--) {
      ft_buffer->frame_times[i] = ft_buffer->frame_times[i - 1];
    }
    ft_buffer->frame_times[0] = elapsed;
  }

  float sum = 0;
  for (int i = 0; i < ft_buffer->buffer_size; i++) {
    sum += ft_buffer->frame_times[i];
  }
  sum /= ft_buffer->buffer_size;

  printf("\x1B[%i;%iH", 0, 0);
  printf("\x1B[48;2;%i;%i;%im", 0, 255, 0);
  printf("\x1B[38;2;%i;%i;%im", 0, 0, 0);
  printf("Current frame time: %.2f us Average frame time: %.2f us", elapsed,
         sum);
  printf("\x1B[48;2;%i;%i;%im", 0, 0, 0);
  printf("\x1B[38;2;%i;%i;%im", 0, 0, 0);
  printf("           ");
}

void draw_obj(Renderer *renderer, OBJ *obj) {
  Vec3f *raster_coords = (Vec3f *)malloc(obj->n_vertices * sizeof(Vec3f));
  set_projection_matrix(renderer->projection_matrix, renderer->camera,
                        renderer->window);
  world_to_camera(renderer->world_to_camera, renderer->camera);

  for (int i = 0; i < obj->n_vertices; i++) {
    raster_coords[i] = get_pixel_coords(&obj->vertices[i], renderer);
  }

  // draw_wire(obj, raster_coords, renderer);
  draw_surface(obj, raster_coords, renderer);
  draw_frame_diff(renderer);

  free(raster_coords);
}
