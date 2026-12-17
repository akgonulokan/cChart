#ifndef GL_RENDERER_H
#define GL_RENDERER_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdbool.h>
#include <stdint.h>

#define RGBA(r, g, b, a) \
    (((uint32_t)(r) << 24) | ((uint32_t)(g) << 16) | ((uint32_t)(b) << 8) | (uint32_t)(a))

typedef struct {
    float x0, y0, x1, y1;
    float u0, v0, u1, v1;
    float advance;
} GlyphMetric;

typedef struct {
    HDC   hdc;
    HGLRC hglrc;
    int   width;
    int   height;

    uint32_t shader_prog;
    uint32_t vao;
    uint32_t vbo;
    uint32_t atlas_tex;
    int32_t  u_screen_size;

    GlyphMetric glyphs[96];
    float       font_line_height;

    const char *gpu_renderer;
    const char *gl_version;

    uint32_t frame_draw_calls;
    uint32_t frame_vertices;
    uint32_t last_draw_calls;
    uint32_t last_vertices;
} GLRenderer;

bool  gl_renderer_init(GLRenderer *r, HWND hwnd, int font_px_height);
void  gl_renderer_shutdown(GLRenderer *r, HWND hwnd);
void  gl_renderer_resize(GLRenderer *r, int width, int height);

void  gl_begin_frame(GLRenderer *r, uint32_t clear_rgba);
void  gl_flush(GLRenderer *r);
void  gl_end_frame(GLRenderer *r);
void  gl_swap_buffers(GLRenderer *r);

void  gl_draw_rect(GLRenderer *r, float x, float y, float w, float h, uint32_t rgba);
void  gl_draw_rect_outline(GLRenderer *r, float x, float y, float w, float h, float thickness, uint32_t rgba);
void  gl_draw_line(GLRenderer *r, float x0, float y0, float x1, float y1, float thickness, uint32_t rgba);
float gl_measure_text(const GLRenderer *r, const char *text);
void  gl_draw_text(GLRenderer *r, float x, float y, const char *text, uint32_t rgba);

#endif
