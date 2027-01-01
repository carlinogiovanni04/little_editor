CC ?= cc
CFLAGS  ?= -Ivendor/include -std=c11 -Wall -Wextra -O2 $(shell pkg-config --cflags sdl3 SDL3_ttf)
LDFLAGS ?= $(shell pkg-config --libs sdl3 SDL3_ttf) -lm -lSDL3 -lSDL3_ttf

SRC = src/main.c src/string8.c src/arena.c src/textfont.c src/textbuffer.c src/caret.c src/theme.c src/fileio.c src/ui.c src/utf8.c src/platform.c

all: bin/little_editor

bin/little_editor: $(SRC)
	mkdir -p bin
	$(CC) $(CFLAGS) $(SRC) -o bin/little_editor $(LDFLAGS)

clean:
	rm -rf bin/little_editor
