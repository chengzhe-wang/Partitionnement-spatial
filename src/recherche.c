#include "recherche.h"

double distance_carree(double x1, double y1, double x2, double y2)
{
    double dx = x1 - x2;
    double dy = y1 - y2;
    return dx * dx + dy * dy;
}

double distance_rectangle_carree(double x, double y, Rectangle zone)
{
    /* Point du rectangle le plus proche du point demandé. */
    double proche_x = x;
    double proche_y = y;

    if (proche_x < zone.x_min) {
        proche_x = zone.x_min;
    } else if (proche_x > zone.x_max) {
        proche_x = zone.x_max;
    }
    if (proche_y < zone.y_min) {
        proche_y = zone.y_min;
    } else if (proche_y > zone.y_max) {
        proche_y = zone.y_max;
    }
    return distance_carree(x, y, proche_x, proche_y);
}

int cercle_intersecte_rectangle(const Objet *objet, Rectangle zone)
{
    return distance_rectangle_carree(objet->x, objet->y, zone)
           <= objet->rayon * objet->rayon;
}

int cercles_en_collision(const Objet *a, const Objet *b)
{
    double somme_rayons = a->rayon + b->rayon;
    return distance_carree(a->x, a->y, b->x, b->y) <= somme_rayons * somme_rayons;
}

size_t inserer_voisin(Voisin voisins[], size_t trouves, size_t capacite,
                      Voisin candidat)
{
    size_t position = 0;

    while (position < trouves &&
           (voisins[position].distance_carree < candidat.distance_carree ||
            (voisins[position].distance_carree == candidat.distance_carree &&
             voisins[position].id < candidat.id))) {
        position++;
    }
    if (position < capacite) {
        if (trouves < capacite) {
            trouves++;
        }
        for (size_t j = trouves - 1; j > position; j--) {
            voisins[j] = voisins[j - 1];
        }
        voisins[position] = candidat;
    }
    return trouves;
}
