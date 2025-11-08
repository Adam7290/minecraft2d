.PHONY: clean all
.SUFFIXES: 

PACKAGES := sdl3 sdl3-image glew

CFLAGS := -g -Wall -std=gnu99 -I./ -I./sources -I./external/flecs/distr `pkg-config --cflags $(PACKAGES)`
LDFLAGS := -lm `pkg-config --libs $(PACKAGES)` 

PROJECT := minecraft2d
BINARY := ${PROJECT}

SOURCES := \
	main.c \
	game.c \
	libimpls.c \
	assets.c \
	util/hash.c \
	util/hashmap.c \
	util/gametime.c \
	util/dynlimits.c \
	util/glutil.c \
	util/spritebatch.c \
	util/mat.c \
	util/misc.c \
	util/inputmgr.c \
	world/layer.c \
	world/entity.c \
	world/chunkmap.c \
	world/lighting.c \
	world/pos.c \
	worldgen/basic.c \
	world/tile.c \
	world/comps/name.c \
	world/comps/transform.c \
	world/comps/humanoid.c \
	world/comps/player.c \
	#world/comps/player.c \
	#debug/dbgmenu.c

ASSETS := \
	tiles.png \
	player.png \
	skin_guide.png \
	spritebatch.vert.glsl spritebatch.frag.glsl

SOURCES := $(addprefix sources/,${SOURCES})
COMPILED_SOURCES := ${SOURCES:.c=.o}

ASSETS := $(addprefix assets/,${ASSETS})
COMPILED_ASSETS := $(addsuffix .inc,${ASSETS})

FILES_TO_CLEANUP := ${BINARY} ${COMPILED_SOURCES} ${COMPILED_SHADERS} ${COMPILED_ASSETS} compile_commands.json
FOLDERS_TO_CLEANUP := .cache

all: ${BINARY} compile_commands.json
run: ${BINARY}
	@echo Running ${BINARY}...
	@./${BINARY}

debug: ${BINARY}
	@echo Debugging ${BINARY}...
	@gdb ./${BINARY}

%.png.inc: %.png
	@echo Building $@...
	cat $< | xxd -i > $@
	@rm -f sources/assets.o

%.glsl.inc: %.glsl
	@echo Building $@...
	cat $< | xxd -i > $@
	echo ", 0x00" >> $@
	@rm -f sources/assets.o

%.o: %.c
	@echo Building $@...
	${CC} -c ${CFLAGS} $< -o $@

${BINARY}: ${COMPILED_ASSETS} ${COMPILED_SHADERS} ${COMPILED_SOURCES} 
	@echo Linking ${BINARY}...
	${CC} ${LDFLAGS} -o $@ ${COMPILED_SOURCES}

compile_commands.json:
	@echo Creating compile_commands.json...
	compiledb -n make

clean: 
	@echo Deleting ${FILES_TO_CLEANUP} ${FOLDERS_TO_CLEANUP}
	rm -f ${FILES_TO_CLEANUP}
	rm -rf ${FOLDERS_TO_CLEANUP}
