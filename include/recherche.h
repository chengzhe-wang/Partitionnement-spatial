#ifndef RECHERCHE_H
#define RECHERCHE_H

#include "scene.h"

/* Types et calculs communs aux différentes méthodes de recherche. */
typedef struct {
    double x_min;
    double y_min;
    double x_max;
    double y_max;
} Rectangle;

typedef struct {
    size_t id;
    double distance_carree;
} Voisin;

typedef struct {
    size_t id_a;
    size_t id_b;
} PaireCollision;

double distance_carree(double x1, double y1, double x2, double y2);
double distance_rectangle_carree(double x, double y, Rectangle zone);
int cercle_intersecte_rectangle(const Objet *objet, Rectangle zone);
int cercles_en_collision(const Objet *a, const Objet *b);

/* Insère un candidat dans une liste triée par distance puis identifiant.
 * Ne conserve que les capacite meilleurs voisins et renvoie le nouveau nombre.
 * Le tableau doit contenir capacite éléments et trouves <= capacite. */
size_t inserer_voisin(Voisin voisins[], size_t trouves, size_t capacite,
                      Voisin candidat);

#endif
