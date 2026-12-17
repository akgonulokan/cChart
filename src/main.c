#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "gl_renderer.h"
#include "s7.h"

#ifndef DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
#define DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 ((HANDLE)(intptr_t)-4)
#endif

typedef struct {
    HWND        hwnd;
    GLRenderer  gl;
    s7_scheme  *s7;
    bool        running;
    bool        gl_ready;

    int         mouse_x;
    int         mouse_y;
    bool        mouse_in_window;

    LARGE_INTEGER qpc_freq;
    char          s7_info[160];
    double        s7_sma_test;
    double        fps;
    double        frame_ms;
    double        cpu_ms;
    double        last_cpu_ms;
} AppState;

typedef BOOL (WINAPI *PFN_SetProcessDpiAwarenessContext)(HANDLE);
typedef UINT (WINAPI *PFN_GetDpiForWindow)(HWND);
typedef void (*GenericProc)(void);

static void enable_dpi_awareness(void) {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (!user32) return;
    PFN_SetProcessDpiAwarenessContext fn =
        (PFN_SetProcessDpiAwarenessContext)(GenericProc)GetProcAddress(user32, "SetProcessDpiAwarenessContext");
    if (fn) {
        fn(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    }
}

static int get_window_dpi(HWND hwnd) {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32) {
        PFN_GetDpiForWindow fn =
            (PFN_GetDpiForWindow)(GenericProc)GetProcAddress(user32, "GetDpiForWindow");
        if (fn) {
            UINT dpi = fn(hwnd);
            if (dpi >= 96) return (int)dpi;
        }
    }
    return 96;
}

static void render_dashboard_frame(AppState *app) {
    if (!app->gl_ready) return;

    GLRenderer *r = &app->gl;
    const float w = (float)r->width;
    const float h = (float)r->height;

    LARGE_INTEGER t0, t1;
    QueryPerformanceCounter(&t0);

    gl_begin_frame(r, RGBA(13, 17, 23, 255));

    const float top_h = r->font_line_height + 16.0f;
    gl_draw_rect(r, 0.0f, 0.0f, w, top_h, RGBA(22, 27, 34, 255));
    gl_draw_line(r, 0.0f, top_h, w, top_h, 1.0f, RGBA(48, 54, 61, 255));

    char header[256];
    snprintf(
        header, sizeof(header),
        "cChart  |  %dx%d  |  %.1f FPS (%.2f ms)  |  CPU: %.3f ms  |  Draw Calls: %u  |  Vertices: %u",
        r->width, r->height, app->fps, app->frame_ms, app->cpu_ms, r->last_draw_calls, r->last_vertices
    );
    gl_draw_text(r, 14.0f, 8.0f, header, RGBA(230, 237, 243, 255));

    const float pad = 24.0f;
    const float chart_x = pad;
    const float chart_y = top_h + pad;
    const float chart_w = (w > 2.0f * pad) ? (w - 2.0f * pad) : 10.0f;
    const float chart_h = (h > chart_y + pad) ? (h - chart_y - pad) : 10.0f;

    gl_draw_rect(r, chart_x, chart_y, chart_w, chart_h, RGBA(16, 20, 28, 255));
    for (int i = 1; i < 6; ++i) {
        float gy = chart_y + (chart_h * (float)i) / 6.0f;
        gl_draw_line(r, chart_x, gy, chart_x + chart_w, gy, 1.0f, RGBA(30, 36, 46, 255));
    }
    for (int i = 1; i < 8; ++i) {
        float gx = chart_x + (chart_w * (float)i) / 8.0f;
        gl_draw_line(r, gx, chart_y, gx, chart_y + chart_h, 1.0f, RGBA(30, 36, 46, 255));
    }
    gl_draw_rect_outline(r, chart_x, chart_y, chart_w, chart_h, 1.0f, RGBA(48, 54, 61, 255));

    float info_x = chart_x + 20.0f;
    float info_y = chart_y + 20.0f;
    float lh     = r->font_line_height + 4.0f;

    char line_gpu[256];
    char line_gl[256];
    char line_s7_calc[256];
    snprintf(line_gpu, sizeof(line_gpu), "GPU          : %s", r->gpu_renderer ? r->gpu_renderer : "N/A");
    snprintf(line_gl,  sizeof(line_gl),  "OpenGL       : %s", r->gl_version   ? r->gl_version   : "N/A");
    snprintf(
        line_s7_calc, sizeof(line_s7_calc),
        "Lisp Test    : (sma-5 #r(96420.5 96455.0 96410.0 96488.25 96512.75)) => %.2f",
        app->s7_sma_test
    );

    gl_draw_text(r, info_x, info_y + 0.0f * lh, "STATUS: OK (C11 + Win32 + OpenGL 3.3 + s7)", RGBA(63, 185, 80, 255));
    gl_draw_text(r, info_x, info_y + 1.2f * lh, line_gpu,     RGBA(139, 148, 158, 255));
    gl_draw_text(r, info_x, info_y + 2.2f * lh, line_gl,      RGBA(139, 148, 158, 255));
    gl_draw_text(r, info_x, info_y + 3.2f * lh, app->s7_info, RGBA(121, 192, 255, 255));
    gl_draw_text(r, info_x, info_y + 4.2f * lh, line_s7_calc, RGBA(210, 168, 255, 255));

    if (app->mouse_in_window) {
        float mx = (float)app->mouse_x;
        float my = (float)app->mouse_y;
        if (mx >= chart_x && mx <= chart_x + chart_w && my >= chart_y && my <= chart_y + chart_h) {
            gl_draw_line(r, chart_x, my, chart_x + chart_w, my, 1.0f, RGBA(110, 118, 129, 180));
            gl_draw_line(r, mx, chart_y, mx, chart_y + chart_h, 1.0f, RGBA(110, 118, 129, 180));

            char coord_buf[64];
            snprintf(coord_buf, sizeof(coord_buf), "X:%d Y:%d", app->mouse_x, app->mouse_y);
            float tw = gl_measure_text(r, coord_buf) + 12.0f;
            float th = r->font_line_height + 6.0f;
            float bx = (mx + 14.0f + tw < chart_x + chart_w) ? (mx + 14.0f) : (mx - tw - 10.0f);
            float by = (my - th - 6.0f > chart_y) ? (my - th - 6.0f) : (my + 10.0f);

            gl_draw_rect(r, bx, by, tw, th, RGBA(33, 38, 45, 235));
            gl_draw_rect_outline(r, bx, by, tw, th, 1.0f, RGBA(88, 166, 255, 200));
            gl_draw_text(r, bx + 6.0f, by + 3.0f, coord_buf, RGBA(230, 237, 243, 255));
        }
    }

    gl_end_frame(r);
    QueryPerformanceCounter(&t1);
    if (app->qpc_freq.QuadPart > 0) {
        app->last_cpu_ms = ((double)(t1.QuadPart - t0.QuadPart) * 1000.0) / (double)app->qpc_freq.QuadPart;
        if (app->cpu_ms <= 0.0) {
            app->cpu_ms = app->last_cpu_ms;
        }
    }
    gl_swap_buffers(r);
}

static LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    AppState *app = (AppState *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (msg) {
        case WM_NCCREATE: {
            const CREATESTRUCTW *cs = (const CREATESTRUCTW *)lparam;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)cs->lpCreateParams);
            return TRUE;
        }
        case WM_SIZE: {
            if (app && app->gl_ready) {
                gl_renderer_resize(&app->gl, LOWORD(lparam), HIWORD(lparam));
                render_dashboard_frame(app);
            }
            return 0;
        }
        case WM_MOUSEMOVE: {
            if (app) {
                app->mouse_x = GET_X_LPARAM(lparam);
                app->mouse_y = GET_Y_LPARAM(lparam);
                if (!app->mouse_in_window) {
                    TRACKMOUSEEVENT tme;
                    tme.cbSize    = sizeof(tme);
                    tme.dwFlags   = TME_LEAVE;
                    tme.hwndTrack = hwnd;
                    TrackMouseEvent(&tme);
                    app->mouse_in_window = true;
                }
            }
            return 0;
        }
        case WM_MOUSELEAVE: {
            if (app) app->mouse_in_window = false;
            return 0;
        }
        case WM_KEYDOWN: {
            if (wparam == VK_ESCAPE) {
                DestroyWindow(hwnd);
            }
            return 0;
        }
        case WM_ERASEBKGND:
            return 1;
        case WM_DESTROY: {
            if (app) app->running = false;
            PostQuitMessage(0);
            return 0;
        }
        default:
            return DefWindowProcW(hwnd, msg, wparam, lparam);
    }
}

static bool init_s7_bridge_check(AppState *app) {
    app->s7 = s7_init();
    if (!app->s7) return false;

    s7_pointer ver = s7_eval_c_string(app->s7, "(*s7* 'version)");
    const char *ver_str = s7_is_string(ver) ? s7_string(ver) : "s7";
    snprintf(app->s7_info, sizeof(app->s7_info), "Lisp Engine  : %s", ver_str);

    s7_pointer sma_res = s7_eval_c_string(
        app->s7,
        "(let ((v #r(96420.5 96455.0 96410.0 96488.25 96512.75))"
        "      (n 5))"
        "  (do ((i 0 (+ i 1))"
        "       (sum 0.0 (+ sum (v i))))"
        "      ((= i n) (/ sum n))))"
    );
    app->s7_sma_test = s7_is_real(sma_res) ? s7_real(sma_res) : 0.0;
    return true;
}

int main(int argc, char **argv) {
    bool self_test = false;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--self-test") == 0) {
            self_test = true;
        }
    }

    enable_dpi_awareness();

    AppState app;
    memset(&app, 0, sizeof(app));
    QueryPerformanceFrequency(&app.qpc_freq);

    if (!init_s7_bridge_check(&app)) {
        fprintf(stderr, "s7_init failed\n");
        return 1;
    }

    HINSTANCE hinst = GetModuleHandleW(NULL);
    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = window_proc;
    wc.hInstance     = hinst;
    wc.hCursor       = LoadCursor(NULL, IDC_CROSS);
    wc.lpszClassName = L"cChartWndClass";

    if (!RegisterClassExW(&wc)) {
        s7_free(app.s7);
        return 1;
    }

    app.hwnd = CreateWindowExW(
        0,
        wc.lpszClassName,
        L"cChart",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1280, 760,
        NULL, NULL, hinst, &app
    );
    if (!app.hwnd) {
        s7_free(app.s7);
        return 1;
    }

    int dpi = get_window_dpi(app.hwnd);
    int font_px = (15 * dpi) / 96;

    if (!gl_renderer_init(&app.gl, app.hwnd, font_px)) {
        DestroyWindow(app.hwnd);
        s7_free(app.s7);
        return 1;
    }
    app.gl_ready = true;
    app.running  = true;

    ShowWindow(app.hwnd, self_test ? SW_SHOWNOACTIVATE : SW_SHOW);
    UpdateWindow(app.hwnd);

    LARGE_INTEGER prev_counter;
    QueryPerformanceCounter(&prev_counter);

    int frame_counter   = 0;
    double accum_sec    = 0.0;
    double accum_cpu_ms = 0.0;
    int test_frames     = 0;

    while (app.running) {
        MSG msg;
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                app.running = false;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!app.running) break;

        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        double dt = (double)(now.QuadPart - prev_counter.QuadPart) / (double)app.qpc_freq.QuadPart;
        prev_counter = now;

        render_dashboard_frame(&app);

        accum_sec    += dt;
        accum_cpu_ms += app.last_cpu_ms;
        frame_counter++;
        if (accum_sec >= 0.25) {
            app.fps       = (double)frame_counter / accum_sec;
            app.frame_ms  = (accum_sec * 1000.0) / (double)frame_counter;
            app.cpu_ms    = accum_cpu_ms / (double)frame_counter;
            frame_counter = 0;
            accum_sec     = 0.0;
            accum_cpu_ms  = 0.0;
        }

        if (self_test) {
            test_frames++;
            if (test_frames >= 5) {
                printf("SELF_TEST_OK\n");
                printf("  GPU  : %s\n", app.gl.gpu_renderer ? app.gl.gpu_renderer : "N/A");
                printf("  GL   : %s\n", app.gl.gl_version   ? app.gl.gl_version   : "N/A");
                printf("  %s\n", app.s7_info);
                printf("  SMA5 : %.2f\n", app.s7_sma_test);
                printf("  Batch: %u draw call(s), %u vertices, CPU %.3f ms\n",
                       app.gl.last_draw_calls, app.gl.last_vertices, app.last_cpu_ms);
                DestroyWindow(app.hwnd);
            }
        }
    }

    app.gl_ready = false;
    gl_renderer_shutdown(&app.gl, app.hwnd);
    s7_free(app.s7);
    return 0;
}
