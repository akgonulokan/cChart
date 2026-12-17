CLANG_BIN     ?= C:/msys64/clang64/bin
CLANG_BIN_WIN := $(subst /,\,$(CLANG_BIN))
export PATH   := $(PATH);$(CLANG_BIN)

ifeq ($(origin CC),default)
CC := clang
endif
BUILD    := build
TARGET   := $(BUILD)/platform.exe

SANFLAGS := -fsanitize=address,undefined
CFLAGS   := -std=c11 -Wall -Wextra -Wpedantic -O1 -g $(SANFLAGS) -Isrc -Ivendor -DUNICODE -D_UNICODE
S7FLAGS  := -O2 -DMS_WINDOWS=1 -DWITH_C_LOADER=0 -Ivendor -Wno-unused-parameter -Wno-sign-compare
LDFLAGS  := $(SANFLAGS) -fuse-ld=lld
LDLIBS   := -luser32 -lgdi32 -lopengl32 -lwinhttp -lpthread

APP_SRCS := src/main.c src/gl_renderer.c
APP_OBJS := $(patsubst src/%.c,$(BUILD)/%.o,$(APP_SRCS))
S7_OBJ   := $(BUILD)/s7.o

.PHONY: all release clean test run

all: $(TARGET)

$(BUILD):
	@if not exist "$(BUILD)" mkdir "$(BUILD)"

$(S7_OBJ): vendor/s7.c vendor/s7.h | $(BUILD)
	$(CC) $(S7FLAGS) -c vendor/s7.c -o $(S7_OBJ)

$(BUILD)/%.o: src/%.c src/gl_renderer.h src/opengl.h vendor/s7.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET): $(APP_OBJS) $(S7_OBJ)
	$(CC) $(LDFLAGS) $(APP_OBJS) $(S7_OBJ) -o $(TARGET) $(LDLIBS)
	@copy /Y "$(CLANG_BIN_WIN)\libwinpthread-1.dll" "$(BUILD)\" >nul
	@if not "$(SANFLAGS)"=="" copy /Y "$(CLANG_BIN_WIN)\libclang_rt.asan_dynamic-x86_64.dll" "$(BUILD)\" >nul

release: SANFLAGS :=
release: CFLAGS   := -std=c11 -Wall -Wextra -Wpedantic -O3 -Isrc -Ivendor -DUNICODE -D_UNICODE
release: LDFLAGS  := -fuse-ld=lld -mwindows -Wl,-s
release: $(TARGET)

test: $(TARGET)
	$(TARGET) --self-test

run: $(TARGET)
	$(TARGET)

clean:
	@if exist "$(BUILD)" rmdir /s /q "$(BUILD)"
