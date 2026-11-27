#include "naif.h"

static double distance_carree(double x1, double y1, double x2, double y2)
{
    double dx = x1 - x2;
    double dy = y1 - y2;
    return dx * dx + dy * dy;
}

static int cercle_intersecte_rectangle(const Objet *objet, Rectangle zone)
{
    /* Point du rectangle le plus proche du centre du cercle. */
    double x = objet->x;
    double y = objet->y;

    if (x < zone.x_min) {
        x = zone.x_min;
    } else if (x > zone.x_max) {
        x = zone.x_max;
    }
    if (y < zone.y_min) {
        y = zone.y_min;
    } else if (y > zone.y_max) {
        y = zone.y_max;
    }

    return distance_carree(objet->x, objet->y, x, y)
           <= objet->rayon * objet->rayon;
}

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
        size_t position = 0;

        /* Une petite liste triée contient les k meilleurs objets rencontrés. */
        while (position < trouves &&
               (voisins[position].distance_carree < candidat.distance_carree ||
                (voisins[position].distance_carree == candidat.distance_carree &&
                 voisins[position].id < candidat.id))) {
            position++;
        }
        if (position < k) {
            if (trouves < k) {
                trouves++;
            }
            for (size_t j = trouves - 1; j > position; j--) {
                voisins[j] = voisins[j - 1];
            }
            voisins[position] = candidat;
        }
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
            double somme_rayons = objets[i].rayon + objets[j].rayon;
            if (distance_carree(objets[i].x, objets[i].y, objets[j].x, objets[j].y)
                <= somme_rayons * somme_rayons) {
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
