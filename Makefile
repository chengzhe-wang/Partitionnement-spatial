CC = cc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
CPPFLAGS = -Iinclude
LDLIBS = -lm

PROGRAMME = build/scene
SOURCES = src/main.c src/scene.c src/naif.c
ENTETES = include/scene.h include/naif.h
TEST = build/test_naif

.PHONY: all test clean

all: $(PROGRAMME)

$(PROGRAMME): $(SOURCES) $(ENTETES)
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $(PROGRAMME) $(LDLIBS)

$(TEST): tests/test_naif.c src/naif.c $(ENTETES)
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_naif.c src/naif.c -o $(TEST) $(LDLIBS)

test: $(TEST)
	./$(TEST)

clean:
	rm -rf build
