/* Allocation mémoire minimale pour la démonstration WebAssembly.
 * Allocateur linéaire : la mémoire est réutilisée dès que tous les blocs
 * ont été libérés, ce qui arrive à chaque reconstruction de l'index. */
#include <stddef.h>
#include <stdint.h>

extern unsigned char __heap_base;
static uintptr_t sommet = 0;
static size_t blocs_actifs = 0;

void *malloc(size_t taille)
{
    if (blocs_actifs == 0 || sommet == 0) {
        sommet = (uintptr_t)&__heap_base;
    }
    if (taille == 0) {
        taille = 1;
    }
    uintptr_t debut = (sommet + 15u) & ~(uintptr_t)15u;
    uintptr_t fin = debut + taille;
    uintptr_t disponible = (uintptr_t)__builtin_wasm_memory_size(0) * 65536u;
    if (fin > disponible) {
        size_t pages = (size_t)((fin - disponible + 65535u) / 65536u);
        if (__builtin_wasm_memory_grow(0, pages) == (size_t)-1) {
            return NULL;
        }
    }
    sommet = fin;
    blocs_actifs++;
    return (void *)debut;
}

void free(void *pointeur)
{
    if (pointeur != NULL && blocs_actifs > 0) {
        blocs_actifs--;
    }
}

void *memset(void *destination, int valeur, size_t taille)
{
    unsigned char *d = destination;
    while (taille--) {
        *d++ = (unsigned char)valeur;
    }
    return destination;
}

void *memcpy(void *destination, const void *source, size_t taille)
{
    unsigned char *d = destination;
    const unsigned char *s = source;
    while (taille--) {
        *d++ = *s++;
    }
    return destination;
}

void *memmove(void *destination, const void *source, size_t taille)
{
    unsigned char *d = destination;
    const unsigned char *s = source;
    if (d < s) {
        while (taille--) {
            *d++ = *s++;
        }
    } else {
        while (taille--) {
            d[taille] = s[taille];
        }
    }
    return destination;
}

void *calloc(size_t nombre, size_t taille)
{
    if (taille != 0 && nombre > SIZE_MAX / taille) {
        return NULL;
    }
    void *bloc = malloc(nombre * taille);
    if (bloc != NULL) {
        memset(bloc, 0, nombre * taille);
    }
    return bloc;
}

/* fmin et fmax selon la norme C : une valeur NaN est ignorée. */
double fmin(double a, double b)
{
    if (a != a) return b;
    if (b != b) return a;
    return a < b ? a : b;
}

double fmax(double a, double b)
{
    if (a != a) return b;
    if (b != b) return a;
    return a > b ? a : b;
}
