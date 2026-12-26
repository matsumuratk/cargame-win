# mingw32-make -j12   (llvm-mingw toolchain)
T ?= .toolchain/llvm/bin/
CXX=$(T)x86_64-w64-mingw32-clang++
CC=$(T)x86_64-w64-mingw32-clang
RL=third_party/raylib_src
RLF=-O2 -DSUPPORT_FILEFORMAT_JPG=1 -DPLATFORM_DESKTOP -DPLATFORM_DESKTOP_GLFW -DGRAPHICS_API_OPENGL_43 -D_GNU_SOURCE -I$(RL) -I$(RL)/external/glfw/include -w
CF=-std=c++20 -O2 -march=x86-64-v3 -ffast-math -fno-finite-math-only -I$(RL) -Isrc -Wall -Wno-missing-braces -Wno-unused-function -Wno-missing-field-initializers -Wno-missing-designated-field-initializers
RLO=$(patsubst %,build/rl_%.o,rcore rglfw rshapes rtextures rtext rmodels raudio)
SRC=$(wildcard src/*.cpp)
OBJ=$(patsubst src/%.cpp,build/%.o,$(SRC))
all: RAINRUNNER.exe
RAINRUNNER.exe: $(OBJ) $(RLO) build/app.res.o
	$(CXX) -o $@ $^ -static -mwindows -lopengl32 -lgdi32 -lwinmm -lshell32 -luser32 -s
build/rl_%.o: $(RL)/%.c
	$(CC) $(RLF) -c $< -o $@
build/%.o: src/%.cpp $(wildcard src/*.h)
	$(CXX) $(CF) -c $< -o $@
build/app.res.o: src/app.rc src/app.manifest
	$(T)x86_64-w64-mingw32-windres $< -o $@
