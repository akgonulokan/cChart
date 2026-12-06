#include "gl_renderer.h"

#include <wingdi.h>
#include <GL/gl.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WGL_DRAW_TO_WINDOW_ARB           0x2001
#define WGL_SUPPORT_OPENGL_ARB           0x2010
#define WGL_DOUBLE_BUFFER_ARB            0x2011
#define WGL_PIXEL_TYPE_ARB               0x2013
#define WGL_COLOR_BITS_ARB               0x2014
#define WGL_ALPHA_BITS_ARB               0x201B
#define WGL_TYPE_RGBA_ARB                0x202B
#define WGL_SAMPLE_BUFFERS_ARB           0x2041
#define WGL_SAMPLES_ARB                  0x2042

#define WGL_CONTEXT_MAJOR_VERSION_ARB    0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB    0x2092
#define WGL_CONTEXT_PROFILE_MASK_ARB     0x9126
#define WGL_CONTEXT_CORE_PROFILE_BIT_ARB 0x00000001

#define GL_MULTISAMPLE                   0x809D
#define GL_CLAMP_TO_EDGE                 0x812F
#define GL_TEXTURE0                      0x84C0
#define GL_ARRAY_BUFFER                  0x8892
#define GL_DYNAMIC_DRAW                  0x88E8
#define GL_FRAGMENT_SHADER               0x8B30
#define GL_VERTEX_SHADER                 0x8B31
#define GL_COMPILE_STATUS                0x8B81
#define GL_LINK_STATUS                   0x8B82

typedef ptrdiff_t GLsizeiptr;
typedef ptrdiff_t GLintptr;
typedef char      GLchar;

typedef BOOL  (WINAPI *PFNWGLCHOOSEPIXELFORMATARBPROC)(HDC, const int *, const FLOAT *, UINT, int *, UINT *);
typedef HGLRC (WINAPI *PFNWGLCREATECONTEXTATTRIBSARBPROC)(HDC, HGLRC, const int *);
typedef BOOL  (WINAPI *PFNWGLSWAPINTERVALEXTPROC)(int);

typedef void   (APIENTRY *PFNGLACTIVETEXTUREPROC)(GLenum);
typedef void   (APIENTRY *PFNGLGENBUFFERSPROC)(GLsizei, GLuint *);
typedef void   (APIENTRY *PFNGLDELETEBUFFERSPROC)(GLsizei, const GLuint *);
typedef void   (APIENTRY *PFNGLBINDBUFFERPROC)(GLenum, GLuint);
typedef void   (APIENTRY *PFNGLBUFFERDATAPROC)(GLenum, GLsizeiptr, const void *, GLenum);
typedef void   (APIENTRY *PFNGLBUFFERSUBDATAPROC)(GLenum, GLintptr, GLsizeiptr, const void *);
typedef void   (APIENTRY *PFNGLGENVERTEXARRAYSPROC)(GLsizei, GLuint *);
typedef void   (APIENTRY *PFNGLDELETEVERTEXARRAYSPROC)(GLsizei, const GLuint *);
typedef void   (APIENTRY *PFNGLBINDVERTEXARRAYPROC)(GLuint);
typedef void   (APIENTRY *PFNGLENABLEVERTEXATTRIBARRAYPROC)(GLuint);
typedef void   (APIENTRY *PFNGLVERTEXATTRIBPOINTERPROC)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void *);
typedef GLuint (APIENTRY *PFNGLCREATESHADERPROC)(GLenum);
typedef void   (APIENTRY *PFNGLDELETESHADERPROC)(GLuint);
typedef void   (APIENTRY *PFNGLSHADERSOURCEPROC)(GLuint, GLsizei, const GLchar *const *, const GLint *);
typedef void   (APIENTRY *PFNGLCOMPILESHADERPROC)(GLuint);
typedef void   (APIENTRY *PFNGLGETSHADERIVPROC)(GLuint, GLenum, GLint *);
typedef void   (APIENTRY *PFNGLGETSHADERINFOLOGPROC)(GLuint, GLsizei, GLsizei *, GLchar *);
typedef GLuint (APIENTRY *PFNGLCREATEPROGRAMPROC)(void);
typedef void   (APIENTRY *PFNGLDELETEPROGRAMPROC)(GLuint);
typedef void   (APIENTRY *PFNGLATTACHSHADERPROC)(GLuint, GLuint);
typedef void   (APIENTRY *PFNGLLINKPROGRAMPROC)(GLuint);
typedef void   (APIENTRY *PFNGLGETPROGRAMIVPROC)(GLuint, GLenum, GLint *);
typedef void   (APIENTRY *PFNGLGETPROGRAMINFOLOGPROC)(GLuint, GLsizei, GLsizei *, GLchar *);
typedef void   (APIENTRY *PFNGLUSEPROGRAMPROC)(GLuint);
typedef GLint  (APIENTRY *PFNGLGETUNIFORMLOCATIONPROC)(GLuint, const GLchar *);
typedef void   (APIENTRY *PFNGLUNIFORM2FPROC)(GLint, GLfloat, GLfloat);
typedef void   (APIENTRY *PFNGLUNIFORM1IPROC)(GLint, GLint);

static PFNGLACTIVETEXTUREPROC           p_glActiveTexture;
static PFNGLGENBUFFERSPROC              p_glGenBuffers;
static PFNGLDELETEBUFFERSPROC           p_glDeleteBuffers;
static PFNGLBINDBUFFERPROC              p_glBindBuffer;
static PFNGLBUFFERDATAPROC              p_glBufferData;
static PFNGLBUFFERSUBDATAPROC           p_glBufferSubData;
static PFNGLGENVERTEXARRAYSPROC         p_glGenVertexArrays;
static PFNGLDELETEVERTEXARRAYSPROC      p_glDeleteVertexArrays;
static PFNGLBINDVERTEXARRAYPROC         p_glBindVertexArray;
static PFNGLENABLEVERTEXATTRIBARRAYPROC p_glEnableVertexAttribArray;
static PFNGLVERTEXATTRIBPOINTERPROC     p_glVertexAttribPointer;
static PFNGLCREATESHADERPROC            p_glCreateShader;
static PFNGLDELETESHADERPROC            p_glDeleteShader;
static PFNGLSHADERSOURCEPROC            p_glShaderSource;
static PFNGLCOMPILESHADERPROC           p_glCompileShader;
static PFNGLGETSHADERIVPROC             p_glGetShaderiv;
static PFNGLGETSHADERINFOLOGPROC        p_glGetShaderInfoLog;
static PFNGLCREATEPROGRAMPROC           p_glCreateProgram;
static PFNGLDELETEPROGRAMPROC           p_glDeleteProgram;
static PFNGLATTACHSHADERPROC            p_glAttachShader;
static PFNGLLINKPROGRAMPROC             p_glLinkProgram;
static PFNGLGETPROGRAMIVPROC            p_glGetProgramiv;
static PFNGLGETPROGRAMINFOLOGPROC       p_glGetProgramInfoLog;
static PFNGLUSEPROGRAMPROC              p_glUseProgram;
static PFNGLGETUNIFORMLOCATIONPROC      p_glGetUniformLocation;
static PFNGLUNIFORM2FPROC               p_glUniform2f;
static PFNGLUNIFORM1IPROC               p_glUniform1i;

typedef struct {
    float   x, y;
    float   u, v;
    uint8_t r, g, b, a;
} BatchVertex;

#define MAX_BATCH_VERTICES (65536 * 6)
#define ATLAS_SIZE         512
#define SOLID_UV           (0.5f / (float)ATLAS_SIZE)

static BatchVertex g_vertices[MAX_BATCH_VERTICES];
static size_t      g_vertex_count = 0;

typedef void (*GenericFnPtr)(void);

static GenericFnPtr gl_get_proc(HMODULE gl_dll, const char *name) {
    GenericFnPtr fn = (GenericFnPtr)wglGetProcAddress(name);
    if (!fn && gl_dll) {
        fn = (GenericFnPtr)GetProcAddress(gl_dll, name);
    }
    return fn;
}

static bool load_gl33_procs(void) {
    HMODULE gl_dll = GetModuleHandleW(L"opengl32.dll");
#define LOAD_GL(type, var, sym) \
    do { \
        var = (type)gl_get_proc(gl_dll, sym); \
        if (!var) return false; \
    } while (0)

    LOAD_GL(PFNGLACTIVETEXTUREPROC,           p_glActiveTexture,           "glActiveTexture");
    LOAD_GL(PFNGLGENBUFFERSPROC,              p_glGenBuffers,              "glGenBuffers");
    LOAD_GL(PFNGLDELETEBUFFERSPROC,           p_glDeleteBuffers,           "glDeleteBuffers");
    LOAD_GL(PFNGLBINDBUFFERPROC,              p_glBindBuffer,              "glBindBuffer");
    LOAD_GL(PFNGLBUFFERDATAPROC,              p_glBufferData,              "glBufferData");
    LOAD_GL(PFNGLBUFFERSUBDATAPROC,           p_glBufferSubData,           "glBufferSubData");
    LOAD_GL(PFNGLGENVERTEXARRAYSPROC,         p_glGenVertexArrays,         "glGenVertexArrays");
    LOAD_GL(PFNGLDELETEVERTEXARRAYSPROC,      p_glDeleteVertexArrays,      "glDeleteVertexArrays");
    LOAD_GL(PFNGLBINDVERTEXARRAYPROC,         p_glBindVertexArray,         "glBindVertexArray");
    LOAD_GL(PFNGLENABLEVERTEXATTRIBARRAYPROC, p_glEnableVertexAttribArray, "glEnableVertexAttribArray");
    LOAD_GL(PFNGLVERTEXATTRIBPOINTERPROC,     p_glVertexAttribPointer,     "glVertexAttribPointer");
    LOAD_GL(PFNGLCREATESHADERPROC,            p_glCreateShader,            "glCreateShader");
    LOAD_GL(PFNGLDELETESHADERPROC,            p_glDeleteShader,            "glDeleteShader");
    LOAD_GL(PFNGLSHADERSOURCEPROC,            p_glShaderSource,            "glShaderSource");
    LOAD_GL(PFNGLCOMPILESHADERPROC,           p_glCompileShader,           "glCompileShader");
    LOAD_GL(PFNGLGETSHADERIVPROC,             p_glGetShaderiv,             "glGetShaderiv");
    LOAD_GL(PFNGLGETSHADERINFOLOGPROC,        p_glGetShaderInfoLog,        "glGetShaderInfoLog");
    LOAD_GL(PFNGLCREATEPROGRAMPROC,           p_glCreateProgram,           "glCreateProgram");
    LOAD_GL(PFNGLDELETEPROGRAMPROC,           p_glDeleteProgram,           "glDeleteProgram");
    LOAD_GL(PFNGLATTACHSHADERPROC,            p_glAttachShader,            "glAttachShader");
    LOAD_GL(PFNGLLINKPROGRAMPROC,             p_glLinkProgram,             "glLinkProgram");
    LOAD_GL(PFNGLGETPROGRAMIVPROC,            p_glGetProgramiv,            "glGetProgramiv");
    LOAD_GL(PFNGLGETPROGRAMINFOLOGPROC,       p_glGetProgramInfoLog,       "glGetProgramInfoLog");
    LOAD_GL(PFNGLUSEPROGRAMPROC,              p_glUseProgram,              "glUseProgram");
    LOAD_GL(PFNGLGETUNIFORMLOCATIONPROC,      p_glGetUniformLocation,      "glGetUniformLocation");
    LOAD_GL(PFNGLUNIFORM2FPROC,               p_glUniform2f,               "glUniform2f");
    LOAD_GL(PFNGLUNIFORM1IPROC,               p_glUniform1i,               "glUniform1i");

#undef LOAD_GL
    return true;
}

static uint32_t compile_shader(GLenum type, const char *src) {
    GLuint s = p_glCreateShader(type);
    p_glShaderSource(s, 1, &src, NULL);
    p_glCompileShader(s);

    GLint ok = 0;
    p_glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512];
        p_glGetShaderInfoLog(s, (GLsizei)sizeof(log), NULL, log);
        fprintf(stderr, "[GL] shader error: %s\n", log);
        p_glDeleteShader(s);
        return 0;
    }
    return s;
}

static uint32_t create_batch_program(void) {
    static const char *vs_src =
        "#version 330 core\n"
        "layout(location = 0) in vec2 a_pos;\n"
        "layout(location = 1) in vec2 a_uv;\n"
        "layout(location = 2) in vec4 a_color;\n"
        "uniform vec2 u_screen;\n"
        "out vec2 v_uv;\n"
        "out vec4 v_color;\n"
        "void main() {\n"
        "    vec2 ndc = vec2((a_pos.x / u_screen.x) * 2.0 - 1.0,\n"
        "                    1.0 - (a_pos.y / u_screen.y) * 2.0);\n"
        "    gl_Position = vec4(ndc, 0.0, 1.0);\n"
        "    v_uv = a_uv;\n"
        "    v_color = a_color;\n"
        "}\n";

    static const char *fs_src =
        "#version 330 core\n"
        "in vec2 v_uv;\n"
        "in vec4 v_color;\n"
        "uniform sampler2D u_atlas;\n"
        "out vec4 frag_color;\n"
        "void main() {\n"
        "    frag_color = v_color * texture(u_atlas, v_uv);\n"
        "}\n";

    uint32_t vs = compile_shader(GL_VERTEX_SHADER, vs_src);
    uint32_t fs = compile_shader(GL_FRAGMENT_SHADER, fs_src);
    if (!vs || !fs) {
        if (vs) p_glDeleteShader(vs);
        if (fs) p_glDeleteShader(fs);
        return 0;
    }

    GLuint prog = p_glCreateProgram();
    p_glAttachShader(prog, vs);
    p_glAttachShader(prog, fs);
    p_glLinkProgram(prog);
    p_glDeleteShader(vs);
    p_glDeleteShader(fs);

    GLint ok = 0;
    p_glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[512];
        p_glGetProgramInfoLog(prog, (GLsizei)sizeof(log), NULL, log);
        fprintf(stderr, "[GL] link error: %s\n", log);
        p_glDeleteProgram(prog);
        return 0;
    }
    return prog;
}

static bool build_gdi_font_atlas(GLRenderer *r, int font_px_height) {
    uint8_t *atlas = (uint8_t *)calloc(ATLAS_SIZE * ATLAS_SIZE * 4, 1);
    if (!atlas) return false;

    for (int y = 0; y < 2; ++y) {
        for (int x = 0; x < 2; ++x) {
            size_t idx = ((size_t)y * ATLAS_SIZE + (size_t)x) * 4;
            atlas[idx + 0] = 255;
            atlas[idx + 1] = 255;
            atlas[idx + 2] = 255;
            atlas[idx + 3] = 255;
        }
    }

    const int cell_cap = 128;
    BITMAPINFO bmi;
    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth       = cell_cap;
    bmi.bmiHeader.biHeight      = -cell_cap;
    bmi.bmiHeader.biPlanes      = 1;
    bmi.bmiHeader.biBitCount    = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    HDC mem_dc = CreateCompatibleDC(NULL);
    void *dib_bits = NULL;
    HBITMAP dib = CreateDIBSection(mem_dc, &bmi, DIB_RGB_COLORS, &dib_bits, NULL, 0);
    if (!mem_dc || !dib || !dib_bits) {
        if (dib) DeleteObject(dib);
        if (mem_dc) DeleteDC(mem_dc);
        free(atlas);
        return false;
    }

    HGDIOBJ old_bmp = SelectObject(mem_dc, dib);
    HFONT font = CreateFontW(
        -font_px_height, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        ANSI_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas"
    );
    HGDIOBJ old_font = SelectObject(mem_dc, font);

    SetBkMode(mem_dc, OPAQUE);
    SetBkColor(mem_dc, RGB(0, 0, 0));
    SetTextColor(mem_dc, RGB(255, 255, 255));

    TEXTMETRICW tm;
    GetTextMetricsW(mem_dc, &tm);
    r->font_line_height = (float)(tm.tmHeight + tm.tmExternalLeading);

    int pen_x = 4;
    int pen_y = 4;
    int row_h = (int)tm.tmHeight;

    for (int ch = 32; ch < 127; ++ch) {
        wchar_t wc = (wchar_t)ch;
        SIZE sz = {0, 0};
        GetTextExtentPoint32W(mem_dc, &wc, 1, &sz);

        ABC abc = {0, (UINT)sz.cx, 0};
        int pad_left = 0;
        float advance = (float)sz.cx;
        if (GetCharABCWidthsW(mem_dc, (UINT)ch, (UINT)ch, &abc)) {
            if (abc.abcA < 0) pad_left = -abc.abcA;
            advance = (float)(abc.abcA + (int)abc.abcB + abc.abcC);
        }

        int gw = sz.cx + pad_left + 2;
        int gh = (int)tm.tmHeight;
        if (gw > cell_cap - 2) gw = cell_cap - 2;
        if (gh > cell_cap - 2) gh = cell_cap - 2;

        if (pen_x + gw + 2 >= ATLAS_SIZE) {
            pen_x = 4;
            pen_y += row_h + 2;
        }
        if (pen_y + gh + 2 >= ATLAS_SIZE) break;

        memset(dib_bits, 0, (size_t)cell_cap * (size_t)cell_cap * 4);
        TextOutW(mem_dc, pad_left, 0, &wc, 1);
        GdiFlush();

        const uint8_t *src_bytes = (const uint8_t *)dib_bits;
        for (int y = 0; y < gh; ++y) {
            for (int x = 0; x < gw; ++x) {
                uint8_t lum = src_bytes[((size_t)y * cell_cap + (size_t)x) * 4 + 1];
                size_t dst_idx = (((size_t)(pen_y + y)) * ATLAS_SIZE + (size_t)(pen_x + x)) * 4;
                atlas[dst_idx + 0] = 255;
                atlas[dst_idx + 1] = 255;
                atlas[dst_idx + 2] = 255;
                atlas[dst_idx + 3] = lum;
            }
        }

        GlyphMetric *gm = &r->glyphs[ch - 32];
        gm->x0      = (float)(-pad_left);
        gm->y0      = 0.0f;
        gm->x1      = (float)(gw - pad_left);
        gm->y1      = (float)gh;
        gm->u0      = (float)pen_x / (float)ATLAS_SIZE;
        gm->v0      = (float)pen_y / (float)ATLAS_SIZE;
        gm->u1      = (float)(pen_x + gw) / (float)ATLAS_SIZE;
        gm->v1      = (float)(pen_y + gh) / (float)ATLAS_SIZE;
        gm->advance = advance;

        pen_x += gw + 2;
    }

    SelectObject(mem_dc, old_font);
    SelectObject(mem_dc, old_bmp);
    DeleteObject(font);
    DeleteObject(dib);
    DeleteDC(mem_dc);

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, ATLAS_SIZE, ATLAS_SIZE, 0, GL_RGBA, GL_UNSIGNED_BYTE, atlas);

    free(atlas);
    r->atlas_tex = tex;
    return true;
}

bool gl_renderer_init(GLRenderer *r, HWND hwnd, int font_px_height) {
    memset(r, 0, sizeof(*r));

    HWND dummy_wnd = CreateWindowExW(
        0, L"STATIC", L"", WS_POPUP,
        0, 0, 1, 1, NULL, NULL, GetModuleHandleW(NULL), NULL
    );
    if (!dummy_wnd) return false;

    HDC dummy_dc = GetDC(dummy_wnd);
    PIXELFORMATDESCRIPTOR pfd;
    memset(&pfd, 0, sizeof(pfd));
    pfd.nSize      = sizeof(pfd);
    pfd.nVersion   = 1;
    pfd.dwFlags    = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;

    int dummy_pf = ChoosePixelFormat(dummy_dc, &pfd);
    if (!dummy_pf || !SetPixelFormat(dummy_dc, dummy_pf, &pfd)) {
        ReleaseDC(dummy_wnd, dummy_dc);
        DestroyWindow(dummy_wnd);
        return false;
    }

    HGLRC dummy_rc = wglCreateContext(dummy_dc);
    if (!dummy_rc || !wglMakeCurrent(dummy_dc, dummy_rc)) {
        if (dummy_rc) wglDeleteContext(dummy_rc);
        ReleaseDC(dummy_wnd, dummy_dc);
        DestroyWindow(dummy_wnd);
        return false;
    }

    PFNWGLCHOOSEPIXELFORMATARBPROC    wglChoosePixelFormatARB    =
        (PFNWGLCHOOSEPIXELFORMATARBPROC)gl_get_proc(NULL, "wglChoosePixelFormatARB");
    PFNWGLCREATECONTEXTATTRIBSARBPROC wglCreateContextAttribsARB =
        (PFNWGLCREATECONTEXTATTRIBSARBPROC)gl_get_proc(NULL, "wglCreateContextAttribsARB");
    PFNWGLSWAPINTERVALEXTPROC         wglSwapIntervalEXT         =
        (PFNWGLSWAPINTERVALEXTPROC)gl_get_proc(NULL, "wglSwapIntervalEXT");

    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(dummy_rc);
    ReleaseDC(dummy_wnd, dummy_dc);
    DestroyWindow(dummy_wnd);

    if (!wglChoosePixelFormatARB || !wglCreateContextAttribsARB) {
        return false;
    }

    r->hdc = GetDC(hwnd);
    const int pf_attribs_msaa[] = {
        WGL_DRAW_TO_WINDOW_ARB, GL_TRUE,
        WGL_SUPPORT_OPENGL_ARB, GL_TRUE,
        WGL_DOUBLE_BUFFER_ARB,  GL_TRUE,
        WGL_PIXEL_TYPE_ARB,     WGL_TYPE_RGBA_ARB,
        WGL_COLOR_BITS_ARB,     32,
        WGL_ALPHA_BITS_ARB,     8,
        WGL_SAMPLE_BUFFERS_ARB, 1,
        WGL_SAMPLES_ARB,        4,
        0
    };
    const int pf_attribs_basic[] = {
        WGL_DRAW_TO_WINDOW_ARB, GL_TRUE,
        WGL_SUPPORT_OPENGL_ARB, GL_TRUE,
        WGL_DOUBLE_BUFFER_ARB,  GL_TRUE,
        WGL_PIXEL_TYPE_ARB,     WGL_TYPE_RGBA_ARB,
        WGL_COLOR_BITS_ARB,     32,
        WGL_ALPHA_BITS_ARB,     8,
        0
    };

    int pixel_format = 0;
    UINT num_formats = 0;
    if (!wglChoosePixelFormatARB(r->hdc, pf_attribs_msaa, NULL, 1, &pixel_format, &num_formats) || num_formats == 0) {
        if (!wglChoosePixelFormatARB(r->hdc, pf_attribs_basic, NULL, 1, &pixel_format, &num_formats) || num_formats == 0) {
            return false;
        }
    }

    PIXELFORMATDESCRIPTOR real_pfd;
    DescribePixelFormat(r->hdc, pixel_format, sizeof(real_pfd), &real_pfd);
    if (!SetPixelFormat(r->hdc, pixel_format, &real_pfd)) return false;

    const int ctx_attribs[] = {
        WGL_CONTEXT_MAJOR_VERSION_ARB, 3,
        WGL_CONTEXT_MINOR_VERSION_ARB, 3,
        WGL_CONTEXT_PROFILE_MASK_ARB,  WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
        0
    };
    r->hglrc = wglCreateContextAttribsARB(r->hdc, 0, ctx_attribs);
    if (!r->hglrc || !wglMakeCurrent(r->hdc, r->hglrc)) return false;

    if (wglSwapIntervalEXT) {
        wglSwapIntervalEXT(1);
    }

    if (!load_gl33_procs()) return false;

    r->gpu_renderer = (const char *)glGetString(GL_RENDERER);
    r->gl_version   = (const char *)glGetString(GL_VERSION);

    r->shader_prog = create_batch_program();
    if (!r->shader_prog) return false;
    r->u_screen_size = p_glGetUniformLocation(r->shader_prog, "u_screen");

    p_glGenVertexArrays(1, &r->vao);
    p_glGenBuffers(1, &r->vbo);
    p_glBindVertexArray(r->vao);
    p_glBindBuffer(GL_ARRAY_BUFFER, r->vbo);
    p_glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof(g_vertices), NULL, GL_DYNAMIC_DRAW);

    p_glEnableVertexAttribArray(0);
    p_glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(BatchVertex), (const void *)offsetof(BatchVertex, x));
    p_glEnableVertexAttribArray(1);
    p_glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(BatchVertex), (const void *)offsetof(BatchVertex, u));
    p_glEnableVertexAttribArray(2);
    p_glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(BatchVertex), (const void *)offsetof(BatchVertex, r));

    if (!build_gdi_font_atlas(r, font_px_height)) return false;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_MULTISAMPLE);

    RECT rc;
    GetClientRect(hwnd, &rc);
    gl_renderer_resize(r, rc.right - rc.left, rc.bottom - rc.top);
    return true;
}

void gl_renderer_shutdown(GLRenderer *r, HWND hwnd) {
    if (r->atlas_tex) glDeleteTextures(1, &r->atlas_tex);
    if (r->vbo) p_glDeleteBuffers(1, &r->vbo);
    if (r->vao) p_glDeleteVertexArrays(1, &r->vao);
    if (r->shader_prog) p_glDeleteProgram(r->shader_prog);

    wglMakeCurrent(NULL, NULL);
    if (r->hglrc) wglDeleteContext(r->hglrc);
    if (r->hdc) ReleaseDC(hwnd, r->hdc);
    memset(r, 0, sizeof(*r));
}

void gl_renderer_resize(GLRenderer *r, int width, int height) {
    r->width  = (width > 1) ? width : 1;
    r->height = (height > 1) ? height : 1;
    glViewport(0, 0, r->width, r->height);
}

void gl_flush(GLRenderer *r) {
    if (g_vertex_count == 0) return;

    p_glUseProgram(r->shader_prog);
    p_glUniform2f(r->u_screen_size, (float)r->width, (float)r->height);

    p_glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, r->atlas_tex);

    p_glBindVertexArray(r->vao);
    p_glBindBuffer(GL_ARRAY_BUFFER, r->vbo);
    p_glBufferSubData(GL_ARRAY_BUFFER, 0, (GLsizeiptr)(g_vertex_count * sizeof(BatchVertex)), g_vertices);

    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)g_vertex_count);
    g_vertex_count = 0;
}

void gl_begin_frame(GLRenderer *r, uint32_t clear_rgba) {
    (void)r;
    g_vertex_count = 0;
    float cr = (float)((clear_rgba >> 24) & 0xFF) / 255.0f;
    float cg = (float)((clear_rgba >> 16) & 0xFF) / 255.0f;
    float cb = (float)((clear_rgba >> 8)  & 0xFF) / 255.0f;
    float ca = (float)(clear_rgba         & 0xFF) / 255.0f;
    glClearColor(cr, cg, cb, ca);
    glClear(GL_COLOR_BUFFER_BIT);
}

void gl_end_frame(GLRenderer *r) {
    gl_flush(r);
    SwapBuffers(r->hdc);
}

static void push_quad(
    GLRenderer *r,
    float x0, float y0, float x1, float y1,
    float x2, float y2, float x3, float y3,
    float u0, float v0, float u1, float v1,
    uint32_t rgba
) {
    if (g_vertex_count + 6 > MAX_BATCH_VERTICES) {
        gl_flush(r);
    }
    uint8_t cr = (uint8_t)((rgba >> 24) & 0xFF);
    uint8_t cg = (uint8_t)((rgba >> 16) & 0xFF);
    uint8_t cb = (uint8_t)((rgba >> 8)  & 0xFF);
    uint8_t ca = (uint8_t)(rgba         & 0xFF);

    BatchVertex *v = &g_vertices[g_vertex_count];
    v[0] = (BatchVertex){x0, y0, u0, v0, cr, cg, cb, ca};
    v[1] = (BatchVertex){x1, y1, u1, v0, cr, cg, cb, ca};
    v[2] = (BatchVertex){x2, y2, u1, v1, cr, cg, cb, ca};
    v[3] = (BatchVertex){x0, y0, u0, v0, cr, cg, cb, ca};
    v[4] = (BatchVertex){x2, y2, u1, v1, cr, cg, cb, ca};
    v[5] = (BatchVertex){x3, y3, u0, v1, cr, cg, cb, ca};
    g_vertex_count += 6;
}

void gl_draw_rect(GLRenderer *r, float x, float y, float w, float h, uint32_t rgba) {
    push_quad(
        r,
        x,     y,
        x + w, y,
        x + w, y + h,
        x,     y + h,
        SOLID_UV, SOLID_UV, SOLID_UV, SOLID_UV,
        rgba
    );
}

void gl_draw_rect_outline(GLRenderer *r, float x, float y, float w, float h, float thickness, uint32_t rgba) {
    gl_draw_rect(r, x, y, w, thickness, rgba);
    gl_draw_rect(r, x, y + h - thickness, w, thickness, rgba);
    gl_draw_rect(r, x, y + thickness, thickness, h - 2.0f * thickness, rgba);
    gl_draw_rect(r, x + w - thickness, y + thickness, thickness, h - 2.0f * thickness, rgba);
}

void gl_draw_line(GLRenderer *r, float x0, float y0, float x1, float y1, float thickness, uint32_t rgba) {
    float dx = x1 - x0;
    float dy = y1 - y0;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 0.0001f) return;

    float nx = (-dy / len) * (thickness * 0.5f);
    float ny = ( dx / len) * (thickness * 0.5f);

    push_quad(
        r,
        x0 + nx, y0 + ny,
        x1 + nx, y1 + ny,
        x1 - nx, y1 - ny,
        x0 - nx, y0 - ny,
        SOLID_UV, SOLID_UV, SOLID_UV, SOLID_UV,
        rgba
    );
}

float gl_measure_text(const GLRenderer *r, const char *text) {
    if (!text) return 0.0f;
    float w = 0.0f;
    for (const unsigned char *p = (const unsigned char *)text; *p; ++p) {
        if (*p >= 32 && *p < 127) {
            w += r->glyphs[*p - 32].advance;
        }
    }
    return w;
}

void gl_draw_text(GLRenderer *r, float x, float y, const char *text, uint32_t rgba) {
    if (!text) return;
    float pen_x = floorf(x);
    float pen_y = floorf(y);

    for (const unsigned char *p = (const unsigned char *)text; *p; ++p) {
        if (*p == '\n') {
            pen_x = floorf(x);
            pen_y += r->font_line_height;
            continue;
        }
        if (*p < 32 || *p >= 127) continue;

        const GlyphMetric *gm = &r->glyphs[*p - 32];
        float x0 = pen_x + gm->x0;
        float y0 = pen_y + gm->y0;
        float x1 = pen_x + gm->x1;
        float y1 = pen_y + gm->y1;

        push_quad(
            r,
            x0, y0,
            x1, y0,
            x1, y1,
            x0, y1,
            gm->u0, gm->v0, gm->u1, gm->v1,
            rgba
        );
        pen_x += floorf(gm->advance + 0.5f);
    }
}
