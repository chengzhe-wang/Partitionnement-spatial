#include "quadtree.h"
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

/* Vérifie l'arbre lui-même, pas seulement ses résultats de recherche. */
static size_t verifier_noeud(const Quadtree *arbre, const NoeudQuadtree *noeud,
                             size_t profondeur, int vus[], size_t *nombre_noeuds)
{
    size_t nombre = 0;
    (*nombre_noeuds)++;
    assert(profondeur <= arbre->profondeur_max);
    if (noeud->enfants[0] == NULL) {
        assert(noeud->nombre <= arbre->capacite || profondeur == arbre->profondeur_max);
        for (size_t q = 0; q < 4; q++) {
            assert(noeud->enfants[q] == NULL);
        }
        for (size_t i = noeud->premier; i != SIZE_MAX; i = arbre->suivants[i]) {
            assert(i < arbre->nombre && vus[i] == 0);
            vus[i] = 1;
            assert(arbre->objets[i].x >= noeud->zone.x_min);
            assert(arbre->objets[i].x <= noeud->zone.x_max);
            assert(arbre->objets[i].y >= noeud->zone.y_min);
            assert(arbre->objets[i].y <= noeud->zone.y_max);
            nombre++;
        }
    } else {
        assert(noeud->premier == SIZE_MAX);
        assert(noeud->nombre > arbre->capacite && profondeur < arbre->profondeur_max);
        double mx = (noeud->zone.x_min + noeud->zone.x_max) / 2;
        double my = (noeud->zone.y_min + noeud->zone.y_max) / 2;
        for (size_t q = 0; q < 4; q++) {
            const NoeudQuadtree *enfant = noeud->enfants[q];
            assert(enfant != NULL);
            assert(enfant->zone.x_min == (q % 2 == 0 ? noeud->zone.x_min : mx));
            assert(enfant->zone.x_max == (q % 2 == 0 ? mx : noeud->zone.x_max));
            assert(enfant->zone.y_min == (q < 2 ? noeud->zone.y_min : my));
            assert(enfant->zone.y_max == (q < 2 ? my : noeud->zone.y_max));
            nombre += verifier_noeud(arbre, enfant, profondeur + 1, vus, nombre_noeuds);
        }
    }
    assert(nombre == noeud->nombre);
    return nombre;
}

static void comparer_recherches(const Quadtree *arbre, const Grille *grille)
{
    const Rectangle zones[] = {
        {0, 0, 1000, 1000}, {500, 500, 500, 500}, {495, 495, 505, 505},
        {150, 150, 350, 350}, {500, 0, 500, 1000}, {970, 970, 1000, 1000},
        {-100, -100, -10, -10}, {1100, 1100, 1200, 1200}
    };
    const double points[][2] = {
        {0, 0}, {1000, 1000}, {500, 500}, {250, 250}, {750, 500}, {-50, 1100}
    };
    const size_t valeurs_k[] = {0, 1, 3, arbre->nombre, arbre->nombre + 5};
    size_t capacite = arbre->nombre > 0 ? arbre->nombre : 1;
    size_t *ids[3];
    Voisin *voisins[3];
    for (size_t methode = 0; methode < 3; methode++) {
        ids[methode] = malloc(capacite * sizeof(size_t));
        voisins[methode] = malloc(capacite * sizeof(Voisin));
        assert(ids[methode] && voisins[methode]);
    }
    for (size_t z = 0; z < sizeof(zones) / sizeof(zones[0]); z++) {
        size_t n = rechercher_rectangle_naif(arbre->objets, arbre->nombre, zones[z], ids[0]);
        assert(rechercher_rectangle_grille(grille, zones[z], ids[1]) == n);
        assert(rechercher_rectangle_quadtree(arbre, zones[z], ids[2]) == n);
        for (size_t methode = 0; methode < 3; methode++) {
            qsort(ids[methode], n, sizeof(size_t), comparer_ids);
        }
        for (size_t i = 0; i < n; i++) {
            assert(ids[0][i] == ids[1][i] && ids[0][i] == ids[2][i]);
        }
    }
    for (size_t p = 0; p < sizeof(points) / sizeof(points[0]); p++) {
        for (size_t j = 0; j < sizeof(valeurs_k) / sizeof(valeurs_k[0]); j++) {
            size_t k = valeurs_k[j];
            size_t n = rechercher_voisins_naif(arbre->objets, arbre->nombre,
                                               points[p][0], points[p][1], k, voisins[0]);
            assert(rechercher_voisins_grille(grille, points[p][0], points[p][1], k, voisins[1]) == n);
            assert(rechercher_voisins_quadtree(arbre, points[p][0], points[p][1], k, voisins[2]) == n);
            for (size_t i = 0; i < n; i++) {
                for (size_t methode = 1; methode < 3; methode++) {
                    assert(voisins[0][i].id == voisins[methode][i].id);
                    assert(voisins[0][i].distance_carree == voisins[methode][i].distance_carree);
                }
            }
        }
    }
    assert(rechercher_voisins_quadtree(arbre, 0, 0, 0, NULL) == 0);
    for (size_t methode = 0; methode < 3; methode++) {
        free(ids[methode]);
        free(voisins[methode]);
    }
}

static void comparer_collisions(const Quadtree *arbre, const Grille *grille)
{
    uint64_t total = detecter_collisions_naif(arbre->objets, arbre->nombre, NULL, 0);
    size_t capacite = total > 0 ? (size_t)total : 1;
    PaireCollision *paires[3];
    PaireCollision apercu[2] = {{SIZE_MAX, SIZE_MAX}, {SIZE_MAX, SIZE_MAX}};
    for (size_t methode = 0; methode < 3; methode++) {
        paires[methode] = malloc(capacite * sizeof(PaireCollision));
        assert(paires[methode]);
    }
    assert(detecter_collisions_naif(arbre->objets, arbre->nombre, paires[0], capacite) == total);
    assert(detecter_collisions_grille(grille, paires[1], capacite) == total);
    assert(detecter_collisions_quadtree(arbre, paires[2], capacite) == total);
    assert(detecter_collisions_quadtree(arbre, NULL, 0) == total);
    assert(detecter_collisions_quadtree(arbre, apercu, 1) == total);
    assert(apercu[1].id_a == SIZE_MAX && apercu[1].id_b == SIZE_MAX);
    if (total > 0) {
        assert(apercu[0].id_a == paires[2][0].id_a && apercu[0].id_b == paires[2][0].id_b);
    }
    for (size_t methode = 0; methode < 3; methode++) {
        qsort(paires[methode], (size_t)total, sizeof(PaireCollision), comparer_paires);
    }
    for (size_t i = 0; i < (size_t)total; i++) {
        for (size_t methode = 1; methode < 3; methode++) {
            assert(comparer_paires(&paires[0][i], &paires[methode][i]) == 0);
        }
        if (i > 0) {
            assert(comparer_paires(&paires[2][i - 1], &paires[2][i]) != 0);
        }
    }
    for (size_t methode = 0; methode < 3; methode++) {
        free(paires[methode]);
    }
}

static void comparer_scene(const Objet objets[], size_t nombre, size_t capacite, size_t profondeur)
{
    Quadtree arbre = {0};
    Grille grille = {0};
    size_t noeuds = 0;
    int *vus = calloc(nombre > 0 ? nombre : 1, sizeof(int));
    assert(vus);
    assert(construire_quadtree(&arbre, objets, nombre, capacite, profondeur));
    assert(construire_grille(&grille, objets, nombre, TAILLE_CELLULE_DEFAUT));
    assert(verifier_noeud(&arbre, arbre.racine, 0, vus, &noeuds) == nombre);
    assert(noeuds == arbre.nombre_noeuds);
    comparer_recherches(&arbre, &grille);
    comparer_collisions(&arbre, &grille);
    free(vus);
    liberer_grille(&grille);
    liberer_quadtree(&arbre);
    liberer_quadtree(&arbre);
}

static void tester_construction(void)
{
    Objet objets[] = {
        {100, 0, 0, 2, 0, 0}, {500, 500, 0, 5, 0, 0},
        {900, 0, 500, 0, 0, 0}, {700, 1000, 1000, 0, 0, 0}
    };
    Quadtree arbre = {0};
    assert(construire_quadtree(&arbre, objets, 4, 1, 8));
    assert(arbre.nombre_noeuds == 5 && arbre.rayon_max == 5);
    for (size_t q = 0; q < 4; q++) {
        assert(arbre.racine->enfants[q]->premier == q);
    }
    assert(!construire_quadtree(&arbre, objets, 4, 0, 8));
    assert(!construire_quadtree(&arbre, objets, 4, 1, QUADTREE_PROFONDEUR_LIMITE + 1));
    assert(!construire_quadtree(&arbre, NULL, 4, 1, 8));
    const Objet invalides[] = {
        {1, -1, 10, 1, 0, 0}, {1, 1001, 10, 1, 0, 0},
        {1, 10, NAN, 1, 0, 0}, {1, INFINITY, 10, 1, 0, 0},
        {1, 10, 10, -1, 0, 0}, {1, 10, 10, 1001, 0, 0}
    };
    NoeudQuadtree *racine = arbre.racine;
    for (size_t i = 0; i < sizeof(invalides) / sizeof(invalides[0]); i++) {
        assert(!construire_quadtree(&arbre, &invalides[i], 1, 1, 8));
        assert(arbre.racine == racine && arbre.nombre == 4);
    }
    objets[0].x = 750;
    objets[0].y = 250;
    assert(construire_quadtree(&arbre, objets, 4, 8, 8));
    assert(arbre.nombre_noeuds == 1 && arbre.racine->nombre == 4);
    Voisin voisin;
    assert(rechercher_voisins_quadtree(&arbre, 750, 250, 1, &voisin) == 1);
    assert(voisin.id == 100 && voisin.distance_carree == 0);
    assert(construire_quadtree(&arbre, NULL, 0, 8, 8));
    assert(arbre.nombre_noeuds == 1 && arbre.rayon_max == 0);
    assert(rechercher_rectangle_quadtree(&arbre, (Rectangle){0, 0, 1000, 1000}, NULL) == 0);
    liberer_quadtree(&arbre);
}

static void tester_cas_limites(void)
{
    const Objet objets[] = {
        {40, 0, 0, 0, 0, 0}, {5, 1000, 1000, 0, 0, 0},
        {90, 495, 500, 5, 0, 0}, {8, 505, 500, 5, 0, 0},
        {22, 400, 500, 40, 0, 0}, {2, 300, 500, 60, 0, 0},
        {31, 500, 500, 0, 0, 0}, {71, 500, 500, 0, 0, 0},
        {99, 497, 496, 5, 0, 0}, {63, 496, 496, 5, 0, 0},
        {12, 999, 999, 1, 0, 0}, {15, 10, 10, 600, 0, 0}
    };
    const size_t profondeurs[] = {0, 1, 8, QUADTREE_PROFONDEUR_LIMITE};
    for (size_t d = 0; d < sizeof(profondeurs) / sizeof(profondeurs[0]); d++) {
        comparer_scene(objets, sizeof(objets) / sizeof(objets[0]), 1, profondeurs[d]);
        comparer_scene(NULL, 0, 8, profondeurs[d]);
        comparer_scene(objets, 1, 8, profondeurs[d]);
    }
    /* La distance au quadrant voisin égale le meilleur résultat déjà trouvé.
     * Il faut visiter ce quadrant pour obtenir le plus petit identifiant. */
    const Objet egalites[] = {{90, 0, 250, 0, 0, 0}, {1, 500, 250, 0, 0, 0}};
    comparer_scene(egalites, 2, 1, 8);

    Objet superposes[32];
    Quadtree arbre = {0};
    for (size_t i = 0; i < 32; i++) {
        superposes[i] = (Objet){100 - i, 500, 500, 5, 0, 0};
    }
    assert(construire_quadtree(&arbre, superposes, 32, 8, 8));
    assert(arbre.nombre_noeuds == 33); /* Un chemin de 8 divisions en 4. */
    assert(detecter_collisions_quadtree(&arbre, NULL, 0) == 496);
    liberer_quadtree(&arbre);
    comparer_scene(superposes, 32, 8, 8);
}

static void tester_scenes_generees(void)
{
    Objet objets[256];
    const size_t reglages[][2] = {{1, 8}, {8, 8}, {32, 8}, {8, 2}};
    for (int repartition = 0; repartition < 2; repartition++) {
        for (int rayons = 0; rayons < 2; rayons++) {
            for (uint32_t graine = 0; graine < 4; graine++) {
                generer_scene(objets, 256, graine, (Repartition)repartition, (Tailles)rayons);
                for (size_t r = 0; r < sizeof(reglages) / sizeof(reglages[0]); r++) {
                    comparer_scene(objets, 256, reglages[r][0], reglages[r][1]);
                }
            }
        }
    }
}

int main(void)
{
    tester_construction();
    puts("OK : construction, validation, reconstruction et libération du quadtree");
    tester_cas_limites();
    puts("OK : séparations, grands rayons, égalités et profondeur limitée");
    tester_scenes_generees();
    puts("OK : quadtree, grille et naïf identiques sur 64 configurations générées");
    return 0;
}
