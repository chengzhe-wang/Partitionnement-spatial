#ifndef NAIF_H
#define NAIF_H

#include "scene.h"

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

/* Les objets ont des identifiants uniques et des rayons positifs ou nuls.
 * Le rectangle est valide (min <= max). Un simple contact compte aussi.
 * Le tableau ids doit pouvoir contenir nombre éléments. */
size_t rechercher_rectangle_naif(const Objet objets[], size_t nombre,
                                 Rectangle zone, size_t ids[]);

/* Distance aux centres. Résultat trié par distance puis par identifiant.
 * Le tableau voisins doit contenir au moins min(k, nombre) éléments.
 * Si k vaut 0 ou si la scène est vide, aucun résultat n'est écrit. */
size_t rechercher_voisins_naif(const Objet objets[], size_t nombre,
                               double x, double y, size_t k, Voisin voisins[]);

/* Détecte et compte TOUTES les paires, sans doublon ni collision avec soi-même.
 * Stocke seulement les capacite premières paires dans le tableau fourni.
 * Passer NULL et 0 permet de compter sans stocker. Pour tout récupérer, on peut
 * compter, allouer le tableau nécessaire, puis rappeler la fonction.
 * Le compteur sur 64 bits permet de dépasser 4 milliards de paires. */
uint64_t detecter_collisions_naif(const Objet objets[], size_t nombre,
                                 PaireCollision paires[], size_t capacite);

#endif
