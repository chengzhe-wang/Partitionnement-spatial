#ifndef GRILLE_H
#define GRILLE_H

#include "recherche.h"

#define TAILLE_CELLULE_DEFAUT 50.0

typedef struct {
    const Objet *objets;
    size_t nombre;
    double taille_cellule;
    size_t cote;
    double rayon_max;
    /* Indices dans le tableau d'objets, jamais leurs identifiants.
     * SIZE_MAX marque une cellule vide ou la fin d'une liste. */
    size_t *premiers;
    size_t *suivants;
} Grille;

/* Initialiser la grille avec {0} avant le premier appel.
 * Taille des cellules entre 1 et TAILLE_MONDE, centres dans le monde,
 * rayons entre 0 et TAILLE_MONDE, toutes les valeurs doivent être finies.
 * Renvoie 1 si la construction réussit, 0 sinon (ancienne grille conservée).
 * La grille emprunte le tableau d'objets, qui doit rester valide et inchangé
 * pendant les recherches. Reconstruire la grille après un déplacement. */
int construire_grille(Grille *grille, const Objet objets[], size_t nombre,
                       double taille_cellule);
void liberer_grille(Grille *grille);

/* Mêmes règles géométriques que la méthode naïve.
 * ids doit contenir grille->nombre éléments. Ordre de parcours des cellules. */
size_t rechercher_rectangle_grille(const Grille *grille, Rectangle zone,
                                   size_t ids[]);

/* voisins doit contenir min(k, grille->nombre) éléments.
 * Résultat trié par distance aux centres puis par identifiant. */
size_t rechercher_voisins_grille(const Grille *grille, double x, double y,
                                 size_t k, Voisin voisins[]);

/* Compte toutes les collisions, mais stocke au plus capacite paires.
 * NULL et 0 permettent de compter sans stocker. Pas de doublon.
 * L'ordre des paires peut différer de celui de la méthode naïve. */
uint64_t detecter_collisions_grille(const Grille *grille, PaireCollision paires[],
                                   size_t capacite);

#endif
