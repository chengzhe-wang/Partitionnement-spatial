CC = cc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
CPPFLAGS = -Iinclude

PROGRAMME = build/scene
SOURCES = src/main.c src/scene.c

.PHONY: all clean

all: $(PROGRAMME)

$(PROGRAMME): $(SOURCES) include/scene.h
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $(PROGRAMME)

clean:
	rm -rf build
