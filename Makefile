CC          ?= gcc
CFLAGS      ?= -std=c99 -Wall -Wextra -Werror -Wpedantic -O2
GL_LDFLAGS  ?= -lEGL -lGLESv2 -lm

ENGINE_CORE := engine/core/monokernel.c
ENGINE_REN  := engine/render/renderer_gles3.c
GAME_SRC    := game/story.c game/world_gen.c game/maskward.c

.PHONY: all test shots apk clean

all: build/test_maskward build/render_shots

build:
	mkdir -p build

build/test_maskward: $(ENGINE_CORE) $(GAME_SRC) tests/test_maskward.c game/story.h game/world_gen.h game/maskward.h | build
	$(CC) $(CFLAGS) -Iengine/core -Igame $(ENGINE_CORE) $(GAME_SRC) tests/test_maskward.c -o $@ -lm

build/render_shots: $(ENGINE_CORE) $(ENGINE_REN) $(GAME_SRC) tests/render_shots.c game/story.h game/world_gen.h game/maskward.h | build
	$(CC) $(CFLAGS) -Iengine/core -Iengine/render -Igame $(ENGINE_CORE) $(ENGINE_REN) $(GAME_SRC) tests/render_shots.c -o $@ $(GL_LDFLAGS)

test: build/test_maskward
	./build/test_maskward

shots: build/render_shots
	LIBGL_ALWAYS_SOFTWARE=1 ./build/render_shots build

apk:
	./android/build_apk.sh

clean:
	rm -rf build
