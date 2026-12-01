/* Mini bibliothèque standard pour compiler le projet en WebAssembly.
 * Utilisée seulement par la démonstration interactive. */
#ifndef DEMO_STDLIB_H
#define DEMO_STDLIB_H
#include <stddef.h>
void *malloc(size_t taille);
void *calloc(size_t nombre, size_t taille);
void free(void *pointeur);
#endif
