.PHONY: clean all
.SUFFIXES: 

CFLAGS := -g -Wall -std=c99 -I./ -I./sources `pkg-config --cflags sdl3 sdl3-image libADMutils`
LDFLAGS := `pkg-config --libs sdl3 sdl3-image`

PROJECT := minecraft2d
BINARY := ${PROJECT}

SOURCES := \
	main.c \
	util/hash.c \
	util/hashmap.c \
	util/gametime.c \
	util/dynlimits.c \
	render/chunk_renderer.c \
	render/view.c \
	world/world.c \
	world/lighting.c \
	world/pos.c \
	worldgen/basic.c \
	tile/settings.c

SOURCES := $(addprefix sources/,${SOURCES})
COMPILED_SOURCES := ${SOURCES:.c=.o}

ASSETS := stone.png dirt.png grass.png glowstone.png
ASSETS := $(addprefix assets/,${ASSETS})
COMPILED_ASSETS := $(addsuffix .asset,${ASSETS})

all: ${BINARY} compile_commands.json
run: ${BINARY}
	@echo Running ${BINARY}...
	@./${BINARY}

define BUILDASSET
@echo Building $@...
cat $< | xxd -i > $@
endef

%.png.asset: %.png
	${BUILDASSET}

%.o: %.c
	@echo Building $@...
	${CC} -c ${CFLAGS} $< -o $@

${BINARY}: ${COMPILED_ASSETS} ${COMPILED_SOURCES} 
	@echo Linking ${BINARY}...
	${CC} ${LDFLAGS} -o $@ ${COMPILED_SOURCES}

compile_commands.json:
	@echo Creating compile_commands.json...
	compiledb -n make

clean: 
	rm -f ${BINARY} ${COMPILED_SOURCES} ${COMPILED_ASSETS} compile_commands.json
	rm -rf .cache 

