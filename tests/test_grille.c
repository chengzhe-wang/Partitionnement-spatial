#include "grille.h"
#include "naif.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int comparer_ids(const void *a, const void *b)
{
    size_t x = *(const size_t *)a;
    size_t y = *(const size_t *)b;
    return (x > y) - (x < y);
}

static int comparer_paires(const void *a, const void *b)
{
    const PaireCollision *x = a;
    const PaireCollision *y = b;
    if (x->id_a != y->id_a) {
        return (x->id_a > y->id_a) - (x->id_a < y->id_a);
    }
    return (x->id_b > y->id_b) - (x->id_b < y->id_b);
}

static void comparer_recherches(const Grille *grille)
{
    const Rectangle zones[] = {
        {0, 0, 1000, 1000}, {50, 50, 50, 50}, {48, 48, 52, 52},
        {150, 150, 350, 350}, {970, 970, 1000, 1000},
        {500, 0, 500, 1000}, {-100, -100, -10, -10}, {1100, 1100, 1200, 1200}
    };
    const double points[][2] = {
        {0, 0}, {1000, 1000}, {500, 500}, {50, 50}, {25, 25}, {-50, 1100}
    };
    const size_t valeurs_k[] = {0, 1, 3, grille->nombre, grille->nombre + 5};
    size_t capacite = grille->nombre > 0 ? grille->nombre : 1;
    size_t *ids_naifs = malloc(capacite * sizeof(size_t));
    size_t *ids_grille = malloc(capacite * sizeof(size_t));
    Voisin *voisins_naifs = malloc(capacite * sizeof(Voisin));
    Voisin *voisins_grille = malloc(capacite * sizeof(Voisin));
    assert(ids_naifs && ids_grille && voisins_naifs && voisins_grille);

    for (size_t z = 0; z < sizeof(zones) / sizeof(zones[0]); z++) {
        size_t n = rechercher_rectangle_naif(grille->objets, grille->nombre, zones[z], ids_naifs);
        size_t g = rechercher_rectangle_grille(grille, zones[z], ids_grille);
        assert(n == g);
        /* Le parcours diffère, mais les ensembles doivent être identiques. */
        qsort(ids_naifs, n, sizeof(size_t), comparer_ids);
        qsort(ids_grille, g, sizeof(size_t), comparer_ids);
        for (size_t i = 0; i < n; i++) {
            assert(ids_naifs[i] == ids_grille[i]);
        }
    }
    for (size_t p = 0; p < sizeof(points) / sizeof(points[0]); p++) {
        for (size_t j = 0; j < sizeof(valeurs_k) / sizeof(valeurs_k[0]); j++) {
            size_t n = rechercher_voisins_naif(grille->objets, grille->nombre,
                                               points[p][0], points[p][1], valeurs_k[j], voisins_naifs);
            size_t g = rechercher_voisins_grille(grille, points[p][0], points[p][1],
                                                 valeurs_k[j], voisins_grille);
            assert(n == g);
            for (size_t i = 0; i < n; i++) {
                assert(voisins_naifs[i].id == voisins_grille[i].id);
                assert(voisins_naifs[i].distance_carree == voisins_grille[i].distance_carree);
            }
        }
    }
    assert(rechercher_voisins_grille(grille, 0, 0, 0, NULL) == 0);
    free(ids_naifs);
    free(ids_grille);
    free(voisins_naifs);
    free(voisins_grille);
}

static void comparer_collisions(const Grille *grille)
{
    uint64_t total = detecter_collisions_naif(grille->objets, grille->nombre, NULL, 0);
    size_t capacite = total > 0 ? (size_t)total : 1;
    PaireCollision *naives = malloc(capacite * sizeof(*naives));
    PaireCollision *avec_grille = malloc(capacite * sizeof(*avec_grille));
    PaireCollision apercu[2] = {{SIZE_MAX, SIZE_MAX}, {SIZE_MAX, SIZE_MAX}};
    assert(naives && avec_grille);

    assert(detecter_collisions_grille(grille, NULL, 0) == total);
    assert(detecter_collisions_naif(grille->objets, grille->nombre, naives, capacite) == total);
    assert(detecter_collisions_grille(grille, avec_grille, capacite) == total);
    assert(detecter_collisions_grille(grille, apercu, 1) == total);
    assert(apercu[1].id_a == SIZE_MAX && apercu[1].id_b == SIZE_MAX);
    if (total > 0) {
        assert(apercu[0].id_a == avec_grille[0].id_a);
        assert(apercu[0].id_b == avec_grille[0].id_b);
    }

    qsort(naives, (size_t)total, sizeof(*naives), comparer_paires);
    qsort(avec_grille, (size_t)total, sizeof(*avec_grille), comparer_paires);
    for (size_t i = 0; i < (size_t)total; i++) {
        assert(naives[i].id_a == avec_grille[i].id_a);
        assert(naives[i].id_b == avec_grille[i].id_b);
        if (i > 0) {
            assert(comparer_paires(&avec_grille[i - 1], &avec_grille[i]) != 0);
        }
    }
    free(naives);
    free(avec_grille);
}

static void comparer_scene(const Objet objets[], size_t nombre, double taille)
{
    Grille grille = {0};
    assert(construire_grille(&grille, objets, nombre, taille));
    comparer_recherches(&grille);
    comparer_collisions(&grille);
    liberer_grille(&grille);
}

static void tester_construction(void)
{
    Objet objets[] = {
        {100, 10, 10, 2, 0, 0}, {500, 49, 49, 5, 0, 0},
        {900, 50, 50, 0, 0, 0}, {700, 1000, 1000, 0, 0, 0}
    };
    Grille grille = {0};
    assert(construire_grille(&grille, objets, 4, 50));
    assert(grille.cote == 20 && grille.rayon_max == 5);
    assert(grille.premiers[0] == 1);
    assert(grille.suivants[1] == 0 && grille.suivants[0] == SIZE_MAX);
    assert(grille.premiers[21] == 2 && grille.premiers[399] == 3);

    /* Un échec de construction conserve la grille précédente. */
    assert(!construire_grille(&grille, objets, 4, 0));
    assert(!construire_grille(&grille, objets, 4, 0.5));
    assert(!construire_grille(&grille, objets, 4, 1001));
    assert(!construire_grille(&grille, objets, 4, NAN));
    assert(!construire_grille(&grille, NULL, 4, 50));
    Objet invalide = {1, -1, 10, 2, 0, 0};
    assert(!construire_grille(&grille, &invalide, 1, 50));
    invalide = (Objet){1, 10, 10, INFINITY, 0, 0};
    assert(!construire_grille(&grille, &invalide, 1, 50));
    assert(grille.nombre == 4 && grille.premiers[0] == 1);

    /* La reconstruction remplace l'index après un changement de position. */
    objets[1].x = 900;
    objets[1].y = 900;
    assert(construire_grille(&grille, objets, 4, 50));
    assert(grille.premiers[0] == 0 && grille.premiers[378] == 1);
    comparer_recherches(&grille);
    comparer_collisions(&grille);
    liberer_grille(&grille);
    liberer_grille(&grille);
}

static void tester_cas_limites(void)
{
    const Objet objets[] = {
        {40, 0, 0, 0, 0, 0}, {5, 1000, 1000, 0, 0, 0},
        {90, 45, 50, 5, 0, 0}, {8, 55, 50, 5, 0, 0},
        {22, 100, 50, 40, 0, 0}, {2, 200, 50, 60, 0, 0},
        {31, 50, 50, 0, 0, 0}, {71, 50, 50, 0, 0, 0},
        {99, 47, 46, 5, 0, 0}, {63, 46, 46, 5, 0, 0},
        {12, 999, 999, 1, 0, 0}, {15, 10, 10, 600, 0, 0}
    };
    const double tailles[] = {25, 50, 73.5, 1000};
    for (size_t t = 0; t < sizeof(tailles) / sizeof(tailles[0]); t++) {
        comparer_scene(objets, sizeof(objets) / sizeof(objets[0]), tailles[t]);
        comparer_scene(NULL, 0, tailles[t]);
        comparer_scene(objets, 1, tailles[t]);
    }

    const Objet egalites[] = {{90, 0, 25, 0, 0, 0}, {1, 50, 25, 0, 0, 0}};
    comparer_scene(egalites, 2, 50);
    comparer_scene(egalites, 2, 1);

    Objet superposes[12];
    for (size_t i = 0; i < 12; i++) {
        superposes[i] = (Objet){100 - i, 500, 500, 5, 0, 0};
    }
    comparer_scene(superposes, 12, 50);
}

static void tester_scenes_generees(void)
{
    Objet objets[256];
    const double tailles[] = {25, 50, 73.5, 1000};
    for (int repartition = 0; repartition < 2; repartition++) {
        for (int rayons = 0; rayons < 2; rayons++) {
            for (uint32_t graine = 0; graine < 4; graine++) {
                generer_scene(objets, 256, graine, (Repartition)repartition, (Tailles)rayons);
                for (size_t t = 0; t < sizeof(tailles) / sizeof(tailles[0]); t++) {
                    comparer_scene(objets, 256, tailles[t]);
                }
            }
        }
    }
}

int main(void)
{
    tester_construction();
    puts("OK : construction, validation et libération de la grille");
    tester_cas_limites();
    puts("OK : limites des cellules, grands rayons, égalités et scènes vides");
    tester_scenes_generees();
    puts("OK : résultats identiques au naïf pour 64 configurations générées");
    return 0;
}
