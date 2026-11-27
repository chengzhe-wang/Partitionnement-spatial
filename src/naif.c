#include "naif.h"

size_t rechercher_rectangle_naif(const Objet objets[], size_t nombre,
                                 Rectangle zone, size_t ids[])
{
    size_t trouves = 0;

    for (size_t i = 0; i < nombre; i++) {
        if (cercle_intersecte_rectangle(&objets[i], zone)) {
            ids[trouves] = objets[i].id;
            trouves++;
        }
    }
    return trouves;
}

size_t rechercher_voisins_naif(const Objet objets[], size_t nombre,
                               double x, double y, size_t k, Voisin voisins[])
{
    size_t trouves = 0;

    if (k > nombre) {
        k = nombre;
    }
    if (k == 0) {
        return 0;
    }

    for (size_t i = 0; i < nombre; i++) {
        Voisin candidat = {
            objets[i].id, distance_carree(objets[i].x, objets[i].y, x, y)
        };
        /* Une petite liste triée contient les k meilleurs objets rencontrés. */
        trouves = inserer_voisin(voisins, trouves, k, candidat);
    }
    return trouves;
}

uint64_t detecter_collisions_naif(const Objet objets[], size_t nombre,
                                 PaireCollision paires[], size_t capacite)
{
    uint64_t total = 0;

    for (size_t i = 0; i < nombre; i++) {
        /* j > i : chaque paire est testée exactement une fois. */
        for (size_t j = i + 1; j < nombre; j++) {
            if (cercles_en_collision(&objets[i], &objets[j])) {
                if (total < capacite) {
                    paires[(size_t)total].id_a = objets[i].id;
                    paires[(size_t)total].id_b = objets[j].id;
                }
                total++;
            }
        }
    }
    return total;
}
