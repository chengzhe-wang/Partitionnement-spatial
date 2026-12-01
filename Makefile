CC = cc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
CPPFLAGS = -Iinclude
LDLIBS = -lm

PROGRAMME = build/scene
COMMUNS = src/scene.c src/recherche.c src/naif.c src/grille.c src/quadtree.c src/index_spatial.c
SOURCES = src/main.c src/benchmark.c src/svg.c $(COMMUNS)
ENTETES = include/scene.h include/recherche.h include/naif.h include/grille.h include/quadtree.h include/index_spatial.h include/benchmark.h include/svg.h
TEST = build/test_naif
TEST_GRILLE = build/test_grille
TEST_QUADTREE = build/test_quadtree
TEST_MOUVEMENTS = build/test_mouvements
TEST_SVG = build/test_svg

.PHONY: all test test-demo demo clean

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

$(TEST_MOUVEMENTS): tests/test_mouvements.c $(COMMUNS) $(ENTETES)
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_mouvements.c $(COMMUNS) -o $(TEST_MOUVEMENTS) $(LDLIBS)

$(TEST_SVG): tests/test_svg.c src/svg.c $(COMMUNS) $(ENTETES)
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_svg.c src/svg.c $(COMMUNS) -o $(TEST_SVG) $(LDLIBS)

test: $(TEST) $(TEST_GRILLE) $(TEST_QUADTREE) $(TEST_MOUVEMENTS) $(TEST_SVG)
	./$(TEST)
	./$(TEST_GRILLE)
	./$(TEST_QUADTREE)
	./$(TEST_MOUVEMENTS)
	./$(TEST_SVG)

# Tests optionnels de la page autonome, avec Node.js et le compilateur C habituel.
build/test_demo_reference: demo/tests/reference_native.c $(COMMUNS) $(ENTETES)
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) demo/tests/reference_native.c $(COMMUNS) -o $@ $(LDLIBS)

test-demo: build/test_demo_reference
	node demo/tests/test_moteur.cjs build/test_demo_reference

# Reconstruction optionnelle, avec LLVM capable de cibler wasm32.
demo:
	sh demo/construire_demo.sh

clean:
	rm -rf build
