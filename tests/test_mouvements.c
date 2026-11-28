#include "index_spatial.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define NOMBRE 64
#define PAIRES_MAX (NOMBRE * (NOMBRE - 1) / 2)

static void tester_rebonds(void)
{
    Objet objet = {7, 100, 200, 5, 3, -4};
    deplacer_scene(&objet, 1, 2.0);
    assert(objet.x == 106 && objet.y == 192);
    assert(objet.id == 7 && objet.rayon == 5);
    assert(objet.vitesse_x == 3 && objet.vitesse_y == -4);

    objet = (Objet){7, 994, 6, 5, 3, -4};
    deplacer_scene(&objet, 1, 1.0);
    assert(objet.x == 993 && objet.y == 8);
    assert(objet.vitesse_x == -3 && objet.vitesse_y == 4);

    objet = (Objet){7, 993, 7, 5, 2, -2};
    deplacer_scene(&objet, 1, 1.0);
    assert(objet.x == 995 && objet.y == 5);
    assert(objet.vitesse_x == -2 && objet.vitesse_y == 2);

    objet = (Objet){7, 500, 500, 0, 2500, -2500};
    deplacer_scene(&objet, 1, 1.0);
    assert(objet.x == 1000 && objet.y == 0);
    assert(objet.vitesse_x == -2500 && objet.vitesse_y == 2500);

    objet = (Objet){7, 500, 500, 500, 1, -1};
    deplacer_scene(&objet, 1, 1.0);
    assert(objet.x == 500 && objet.y == 500);
    assert(objet.vitesse_x == 0 && objet.vitesse_y == 0);

    objet = (Objet){7, 995, 5, 5, 2, -2};
    deplacer_scene(&objet, 1, 0.0);
    assert(objet.x == 995 && objet.y == 5);
    assert(objet.vitesse_x == 2 && objet.vitesse_y == -2);
    deplacer_scene(NULL, 0, 1.0);
}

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

static void comparer_etape(IndexSpatial index[3])
{
    size_t ids[3][NOMBRE];
    Voisin voisins[3][8];
    PaireCollision paires[3][PAIRES_MAX];
    Rectangle zone = {400, 400, 600, 600};
    size_t nombre_ids = rectangle_index(&index[0], zone, ids[0]);
    size_t nombre_voisins = voisins_index(&index[0], 500, 500, 8, voisins[0]);
    uint64_t nombre_paires = collisions_index(&index[0], paires[0], PAIRES_MAX);
    for (size_t m = 1; m < 3; m++) {
        assert(rectangle_index(&index[m], zone, ids[m]) == nombre_ids);
        assert(voisins_index(&index[m], 500, 500, 8, voisins[m]) == nombre_voisins);
        assert(collisions_index(&index[m], paires[m], PAIRES_MAX) == nombre_paires);
    }
    for (size_t m = 0; m < 3; m++) {
        qsort(ids[m], nombre_ids, sizeof(size_t), comparer_ids);
        qsort(paires[m], (size_t)nombre_paires, sizeof(PaireCollision), comparer_paires);
    }
    for (size_t m = 1; m < 3; m++) {
        for (size_t i = 0; i < nombre_ids; i++) {
            assert(ids[0][i] == ids[m][i]);
        }
        for (size_t i = 0; i < nombre_voisins; i++) {
            assert(voisins[0][i].id == voisins[m][i].id);
            assert(voisins[0][i].distance_carree == voisins[m][i].distance_carree);
        }
        for (size_t i = 0; i < (size_t)nombre_paires; i++) {
            assert(comparer_paires(&paires[0][i], &paires[m][i]) == 0);
        }
    }
}

static void tester_scenes_dynamiques(void)
{
    for (int repartition = 0; repartition < 2; repartition++) {
        for (int tailles = 0; tailles < 2; tailles++) {
            Objet objets[NOMBRE];
            double vitesses[NOMBRE][2];
            IndexSpatial index[3] = {0};
            generer_scene(objets, NOMBRE, 42, (Repartition)repartition, (Tailles)tailles);
            for (size_t i = 0; i < NOMBRE; i++) {
                objets[i].id = 1000 + 3 * i;
                vitesses[i][0] = fabs(objets[i].vitesse_x);
                vitesses[i][1] = fabs(objets[i].vitesse_y);
            }
            for (size_t m = 0; m < 3; m++) {
                assert(construire_index(&index[m], (Methode)m, objets, NOMBRE));
            }
            comparer_etape(index);
            for (size_t etape = 0; etape < 80; etape++) {
                deplacer_scene(objets, NOMBRE, 10.0);
                for (size_t i = 0; i < NOMBRE; i++) {
                    assert(objets[i].x >= objets[i].rayon && objets[i].x <= TAILLE_MONDE - objets[i].rayon);
                    assert(objets[i].y >= objets[i].rayon && objets[i].y <= TAILLE_MONDE - objets[i].rayon);
                    assert(fabs(objets[i].vitesse_x) == vitesses[i][0]);
                    assert(fabs(objets[i].vitesse_y) == vitesses[i][1]);
                    assert(objets[i].id == 1000 + 3 * i);
                }
                for (size_t m = 0; m < 3; m++) {
                    assert(construire_index(&index[m], (Methode)m, objets, NOMBRE));
                }
                comparer_etape(index);
            }
            for (size_t m = 0; m < 3; m++) {
                liberer_index(&index[m]);
            }
        }
    }
}

static void tester_memoire(void)
{
    Objet objet = {0, 100, 100, 5, 0, 0};
    IndexSpatial index = {0};
    assert(construire_index(&index, METHODE_NAIVE, &objet, 1));
    assert(memoire_index(&index) == 0);
    assert(construire_index(&index, METHODE_GRILLE, &objet, 1));
    assert(memoire_index(&index) == sizeof(Grille) + 401 * sizeof(size_t));
    assert(construire_index(&index, METHODE_QUADTREE, &objet, 1));
    assert(memoire_index(&index) == sizeof(Quadtree) + sizeof(size_t) + sizeof(NoeudQuadtree));
    assert(!construire_index(&index, (Methode)99, &objet, 1));
    assert(index.methode == METHODE_QUADTREE);
    assert(!construire_index(&index, METHODE_GRILLE, NULL, 1));
    assert(index.methode == METHODE_QUADTREE);
    liberer_index(&index);
    liberer_index(&index);
}

int main(void)
{
    tester_rebonds();
    puts("OK : déplacement, rebonds simples et multiples, contacts exacts");
    tester_scenes_dynamiques();
    puts("OK : résultats complets identiques après 320 pas et reconstructions");
    tester_memoire();
    puts("OK : comptage mémoire et remplacement des index");
    return 0;
}
