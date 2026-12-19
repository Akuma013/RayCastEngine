# -pthread: the enemies of a level are placed by threads (spawn_enemies in src/level/level.c)
CFLAGS = -Wall -Wextra -O2 -pthread
SRC = \
    src/rce.c \
    src/game/game.c \
    src/game/player.c \
	src/level/map.c \
    src/audio/audio.c \
	src/renderer/raycaster.c \
	src/renderer/textures.c \
	src/renderer/sprites.c \
	src/editor/editor.c \
	src/input/input.c \
	src/renderer/renderer.c \
	src/renderer/hud.c \
	src/level/level.c \
	src/level/path.c \
	src/weapon/weapon.c \
	src/menu/menu.c \

MINGW = x86_64-w64-mingw32
MINGW_ROOT = /usr/$(MINGW)/sys-root/mingw

# Native Windows build (MSYS2 MINGW64). Library names differ from the
# Fedora cross-build: freeglut/openal here, glut/OpenAL32 there.
MSYS_ROOT = /mingw64

.PHONY: all linux windows windows-native clean

# SYSTEMROOT is set on Windows (cmd, PowerShell and MSYS2 alike) and
# unset on Linux, so a bare "make" does the right thing on either box.
ifdef SYSTEMROOT
all: windows-native
else
all: linux
endif

linux:
	gcc $(CFLAGS) $(SRC) -o rce_game \
		-lGL -lGLU -lglut -lopenal -lSDL2  -lm 

# Build the .exe on Windows itself, from the MSYS2 MINGW64 shell
windows-native:
	gcc $(CFLAGS) $(SRC) -o rce_game.exe \
		-mconsole \
		-lfreeglut -lopengl32 -lglu32 -lopenal -lSDL2 -lm

	@cp -f $(MSYS_ROOT)/bin/libfreeglut.dll .
	@cp -f $(MSYS_ROOT)/bin/libopenal-1.dll .
	@cp -f $(MSYS_ROOT)/bin/SDL2.dll .
	@cp -f $(MSYS_ROOT)/bin/libgcc_s_seh-1.dll .
	@cp -f $(MSYS_ROOT)/bin/libwinpthread-1.dll .
	@cp -f $(MSYS_ROOT)/bin/libstdc++-6.dll .

# Cross-build Windows version from Linux + collect required DLLs
windows:
	$(MINGW)-gcc $(CFLAGS) $(SRC) -o rce_game.exe \
		-mconsole \
		-lopengl32 -lglu32 -lglut -lOpenAL32 -lSDL2 -lm

# 	@mkdir -p dist

	@cp $(MINGW_ROOT)/bin/OpenAL32.dll .
	@cp $(MINGW_ROOT)/bin/libglut.dll .
	@cp $(MINGW_ROOT)/bin/SDL2.dll .
	@cp $(MINGW_ROOT)/bin/libgcc_s_seh-1.dll .
	@cp $(MINGW_ROOT)/bin/libwinpthread-1.dll .
	@cp $(MINGW_ROOT)/bin/libstdc++-6.dll .

clean:
	rm -f rce_game rce_game.exe
	rm -rf dist


# CC_LINUX = gcc
# CC_WINDOWS = x86_64-w64-mingw32-gcc

# CFLAGS = -Wall -Wextra
# SRC = rce.c

# TARGET = unga_bunga.exe

# LIBS_WINDOWS = -lopengl32 -lglu32 -lfreeglut -lopenal32
# LIBS_LINUX = -lGL -lGLU -lglut -lopenal -lm

# all:
# 	$(CC_WINDOWS) $(CFLAGS) $(SRC) -o $(TARGET) $(LIBS_WINDOWS)

# clean:
# 	rm -f $(TARGET)



# CC = gcc
# CFLAGS = -Wall -Wextra
# LIBS = -lGL -lGLU -lglut -lopenal -lm 

# TARGET = unga_bunga.exe
# SRC = rce.c

# all: $(TARGET)

# $(TARGET): $(SRC)
# 	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) $(LIBS)

# clean:
# 	rm -f $(TARGET)