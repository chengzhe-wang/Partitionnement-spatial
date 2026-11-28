#ifndef INDEX_SPATIAL_H
#define INDEX_SPATIAL_H

#include "naif.h"
#include "grille.h"
#include "quadtree.h"

typedef enum { METHODE_NAIVE, METHODE_GRILLE, METHODE_QUADTREE } Methode;

/* Une interface commune pour les commandes, la simulation et les mesures. */
typedef struct {
    Methode methode;
    const Objet *objets;
    size_t nombre;
    Grille grille;
    Quadtree arbre;
} IndexSpatial;

const char *nom_methode(Methode methode);
/* Initialiser index avec {0}. Remplace l'ancien index seulement en cas de succès.
 * Appeler aussi après chaque déplacement, avec les mêmes objets.
 * Les résultats suivent les mêmes contrats que les fonctions des trois méthodes. */
int construire_index(IndexSpatial *index, Methode methode, const Objet objets[], size_t nombre);
void liberer_index(IndexSpatial *index);
size_t rectangle_index(const IndexSpatial *index, Rectangle zone, size_t ids[]);
size_t voisins_index(const IndexSpatial *index, double x, double y, size_t k, Voisin voisins[]);
uint64_t collisions_index(const IndexSpatial *index, PaireCollision paires[], size_t capacite);

/* Octets demandés pour la structure choisie et ses tableaux/nœuds vivants.
 * Hors objets, résultats, pile, surcoût de malloc et pic de reconstruction. */
size_t memoire_index(const IndexSpatial *index);

#endif
