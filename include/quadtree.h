#ifndef QUADTREE_H
#define QUADTREE_H

#include "recherche.h"

#define QUADTREE_CAPACITE_DEFAUT 8
#define QUADTREE_PROFONDEUR_DEFAUT 8
#define QUADTREE_PROFONDEUR_LIMITE 16

typedef struct NoeudQuadtree {
    Rectangle zone;
    size_t nombre;              /* Nombre d'objets dans tout ce sous-arbre. */
    size_t premier;             /* Premier indice d'une feuille, ou SIZE_MAX. */
    struct NoeudQuadtree *enfants[4]; /* NULL pour une feuille. */
} NoeudQuadtree;

typedef struct {
    const Objet *objets;
    size_t nombre;
    size_t capacite;
    size_t profondeur_max;
    size_t nombre_noeuds;
    double rayon_max;
    size_t *suivants;           /* Indices des objets, comme dans la grille. */
    NoeudQuadtree *racine;
} Quadtree;

/* Initialiser l'arbre avec {0} avant le premier appel.
 * capacite >= 1, profondeur_max entre 0 et QUADTREE_PROFONDEUR_LIMITE.
 * Centres dans le monde, rayons entre 0 et TAILLE_MONDE, valeurs finies.
 * Renvoie 1 en cas de succès, 0 sinon (ancien arbre conservé).
 * Les identifiants doivent être uniques. Le tableau d'objets est emprunté,
 * il doit rester valide et inchangé pendant les recherches.
 * Reconstruire l'arbre après une modification des positions ou des rayons. */
int construire_quadtree(Quadtree *arbre, const Objet objets[], size_t nombre,
                        size_t capacite, size_t profondeur_max);
void liberer_quadtree(Quadtree *arbre);

/* Même géométrie que le naïf. ids doit contenir arbre->nombre éléments.
 * Les résultats suivent l'ordre de parcours de l'arbre. */
size_t rechercher_rectangle_quadtree(const Quadtree *arbre, Rectangle zone,
                                     size_t ids[]);

/* voisins doit contenir min(k, arbre->nombre) éléments.
 * Résultat trié par distance aux centres puis par identifiant. */
size_t rechercher_voisins_quadtree(const Quadtree *arbre, double x, double y,
                                   size_t k, Voisin voisins[]);

/* Compte toutes les collisions, stocke au plus capacite paires sans doublon.
 * NULL et 0 permettent de compter sans stocker. Ordre propre à l'arbre. */
uint64_t detecter_collisions_quadtree(const Quadtree *arbre,
                                     PaireCollision paires[], size_t capacite);

#endif
