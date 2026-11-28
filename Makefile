CC = cc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
CPPFLAGS = -Iinclude
LDLIBS = -lm

PROGRAMME = build/scene
COMMUNS = src/scene.c src/recherche.c src/naif.c src/grille.c src/quadtree.c
SOURCES = src/main.c $(COMMUNS)
ENTETES = include/scene.h include/recherche.h include/naif.h include/grille.h include/quadtree.h
TEST = build/test_naif
TEST_GRILLE = build/test_grille
TEST_QUADTREE = build/test_quadtree

.PHONY: all test clean

all: $(PROGRAMME)

$(PROGRAMME): $(SOURCES) $(ENTETES)
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $(PROGRAMME) $(LDLIBS)

$(TEST): tests/test_naif.c src/naif.c src/recherche.c $(ENTETES)
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_naif.c src/naif.c src/recherche.c -o $(TEST) $(LDLIBS)

$(TEST_GRILLE): tests/test_grille.c $(COMMUNS) $(ENTETES)
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_grille.c $(COMMUNS) -o $(TEST_GRILLE) $(LDLIBS)

$(TEST_QUADTREE): tests/test_quadtree.c $(COMMUNS) $(ENTETES)
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_quadtree.c $(COMMUNS) -o $(TEST_QUADTREE) $(LDLIBS)

test: $(TEST) $(TEST_GRILLE) $(TEST_QUADTREE)
	./$(TEST)
	./$(TEST_GRILLE)
	./$(TEST_QUADTREE)

clean:
	rm -rf build
