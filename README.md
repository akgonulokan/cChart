# cChart

Experimental market charting and technical analysis tool in C11 for Windows, written from scratch as a learning project. It currently uses Win32, WGL, OpenGL 3.3 Core, GDI, and embedded [s7 Scheme](https://cm-gitlab.stanford.edu/bil/s7) without external UI or graphics libraries.

## Design Notes

Linking directly against Windows system libraries (`user32`, `gdi32`, `opengl32`) and `s7` avoids third party C package dependencies and keeps incremental rebuilds under a second once `vendor/s7.o` is compiled. OpenGL 3.3 Core is used instead of GDI (CPU bound on full window redraws) and Direct2D/DirectWrite (official Windows SDK `dwrite.h` exposes no C interface, whereas OpenGL 3.3 Core provides a standard C ABI with direct vertex buffer and shader control). The project builds with MSYS2 `CLANG64` (`lld` + `ucrtbase.dll`) because MinGW GCC on Windows does not ship AddressSanitizer or UndefinedBehaviorSanitizer runtimes (`-fsanitize=address,undefined`). `s7` is embedded as a single `.c`/`.h` pair so the render loop stays in C while indicators can be scripted in Scheme using native `double` vectors (`#r(...)`).

## Implementation Details

Because `opengl32.dll` only exports OpenGL 1.1 and Win32 permits `SetPixelFormat` only once per window, an invisible `1x1` dummy window is created first to resolve `wglChoosePixelFormatARB` and `wglCreateContextAttribsARB` before initializing the real 4x MSAA context. Only the 27 OpenGL 1.2+ procedures and 3 WGL extensions used by the renderer are loaded manually.

`Consolas` ASCII glyphs are rasterized once at startup via GDI `CreateDIBSection` (`biHeight < 0`) with `GetCharABCWidthsW` overhang offsets, storing grayscale intensity in the texture alpha channel instead of linking `FreeType`. Writing a `2x2` solid white block at `(0, 0)` of the font atlas lets rectangles, lines, and text share one fragment shader (`v_color * texture(u_atlas, v_uv)`) and submit in a single `glDrawArrays` call. Since `glLineWidth > 1.0` is deprecated in Core Profile, thick lines are generated as quads along the 2D normal `(-dy/len, dx/len)`. CPU batch submission is timed with `QueryPerformanceCounter` before `SwapBuffers` so VSync wait time is excluded from render metrics.

## Build

Requires MSYS2 `CLANG64` (`mingw-w64-clang-x86_64-clang`, `mingw-w64-clang-x86_64-make`).

```powershell
C:\msys64\clang64\bin\mingw32-make.exe run
C:\msys64\clang64\bin\mingw32-make.exe test
C:\msys64\clang64\bin\mingw32-make.exe release
```
