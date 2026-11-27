#include "naif.h"

#include <assert.h>
#include <stdio.h>

static void tester_rectangle(void)
{
    const Objet objets[] = {
        {42, 5, 5, 1, 0, 0},       /* Centre intérieur. */
        {7, -2, 5, 2, 0, 0},       /* Contact sur un côté. */
        {30, -3, -4, 5, 0, 0},     /* Contact au coin (0, 0). */
        {12, -4, -4, 5, 0, 0},     /* Proche du coin, mais sans contact. */
        {19, 20, 20, 1, 0, 0},     /* Extérieur. */
        {80, 5, 5, 20, 0, 0},      /* Cercle englobant le rectangle. */
        {91, 11, 10, 1, 0, 0}      /* Contact sur le côté droit. */
    };
    const size_t attendus[] = {42, 7, 30, 80, 91};
    size_t ids[7];
    Rectangle zone = {0, 0, 10, 10};

    assert(rechercher_rectangle_naif(objets, 7, zone, ids) == 5);
    for (size_t i = 0; i < 5; i++) {
        assert(ids[i] == attendus[i]);
    }

    zone = (Rectangle){0, 0, 0, 0};
    assert(rechercher_rectangle_naif(objets, 7, zone, ids) == 2);
    assert(ids[0] == 30 && ids[1] == 80);

    zone = (Rectangle){100, 100, 200, 200};
    assert(rechercher_rectangle_naif(objets, 7, zone, ids) == 0);
    assert(rechercher_rectangle_naif(NULL, 0, zone, NULL) == 0);
}

static void tester_voisins(void)
{
    const Objet objets[] = {
        {30, 3, 4, 100, 0, 0},
        {7, 0, -5, 1, 0, 0},
        {50, 0, 0, 1, 0, 0},
        {12, 1, 0, 0.1, 0, 0},
        {90, 9, 0, 1, 0, 0},
        {2, 0, 5, 1, 0, 0}
    };
    const size_t ids_attendus[] = {50, 12, 2, 7, 30, 90};
    const double distances_attendues[] = {0, 1, 25, 25, 25, 81};
    Voisin voisins[6];

    /* Le rayon ne change pas la distance aux centres.
     * À distance égale, les plus petits identifiants passent en premier. */
    voisins[4].id = 999;
    assert(rechercher_voisins_naif(objets, 6, 0, 0, 4, voisins) == 4);
    for (size_t i = 0; i < 4; i++) {
        assert(voisins[i].id == ids_attendus[i]);
        assert(voisins[i].distance_carree == distances_attendues[i]);
    }
    assert(voisins[4].id == 999);

    assert(rechercher_voisins_naif(objets, 6, 0, 0, 10, voisins) == 6);
    for (size_t i = 0; i < 6; i++) {
        assert(voisins[i].id == ids_attendus[i]);
        assert(voisins[i].distance_carree == distances_attendues[i]);
    }
    assert(rechercher_voisins_naif(objets, 6, 9, 0, 1, voisins) == 1);
    assert(voisins[0].id == 90 && voisins[0].distance_carree == 0);
    assert(rechercher_voisins_naif(objets, 6, 0, 0, 0, NULL) == 0);
    assert(rechercher_voisins_naif(NULL, 0, 0, 0, 3, NULL) == 0);

    assert(rechercher_voisins_naif(objets, 1, 0, 0, 3, voisins) == 1);
    assert(voisins[0].id == 30 && voisins[0].distance_carree == 25);
}

static void tester_collisions(void)
{
    const Objet objets[] = {
        {40, 0, 0, 2, 0, 0},
        {5, 4, 0, 2, 0, 0},        /* Tangent à l'objet 40. */
        {90, 0, 0, 1, 0, 0},       /* Même centre que l'objet 40. */
        {8, 100, 100, 1, 0, 0},
        {22, 103, 100, 1, 0, 0},   /* Séparé de l'objet 8. */
        {2, 100, 100, 0, 0, 0},    /* Rayon nul, à l'intérieur de 8. */
        {31, 400, 400, 20, 0, 0},
        {71, 425, 400, 5, 0, 0}    /* Rayons différents, contact. */
    };
    const PaireCollision attendues[] = {{40, 5}, {40, 90}, {8, 2}, {31, 71}};
    PaireCollision paires[4];

    assert(detecter_collisions_naif(objets, 8, paires, 4) == 4);
    for (size_t i = 0; i < 4; i++) {
        assert(paires[i].id_a == attendues[i].id_a);
        assert(paires[i].id_b == attendues[i].id_b);
    }
    assert(detecter_collisions_naif(objets, 8, NULL, 0) == 4);

    paires[1].id_a = 999;
    assert(detecter_collisions_naif(objets, 8, paires, 1) == 4);
    assert(paires[0].id_a == 40 && paires[0].id_b == 5);
    assert(paires[1].id_a == 999);
    assert(detecter_collisions_naif(objets, 1, paires, 4) == 0);
    assert(detecter_collisions_naif(NULL, 0, NULL, 0) == 0);

    /* Quatre objets superposés donnent 4 * 3 / 2 = 6 paires distinctes. */
    const Objet superposes[] = {
        {0, 10, 10, 1, 0, 0}, {1, 10, 10, 1, 0, 0},
        {2, 10, 10, 1, 0, 0}, {3, 10, 10, 1, 0, 0}
    };
    PaireCollision toutes[6];
    int vues[4][4] = {{0}};

    assert(detecter_collisions_naif(superposes, 4, toutes, 6) == 6);
    for (size_t i = 0; i < 6; i++) {
        assert(toutes[i].id_a < toutes[i].id_b && toutes[i].id_b < 4);
        assert(vues[toutes[i].id_a][toutes[i].id_b] == 0);
        vues[toutes[i].id_a][toutes[i].id_b] = 1;
    }
}

int main(void)
{
    tester_rectangle();
    puts("OK : intersections cercle / rectangle");
    tester_voisins();
    puts("OK : k plus proches voisins");
    tester_collisions();
    puts("OK : paires en collision");
    return 0;
}
