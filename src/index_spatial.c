#include "index_spatial.h"

const char *nom_methode(Methode methode)
{
    switch (methode) {
        case METHODE_NAIVE: return "naif";
        case METHODE_GRILLE: return "grille";
        case METHODE_QUADTREE: return "quadtree";
    }
    return "inconnue";
}

void liberer_index(IndexSpatial *index)
{
    liberer_grille(&index->grille);
    liberer_quadtree(&index->arbre);
    *index = (IndexSpatial){0};
}

int construire_index(IndexSpatial *index, Methode methode, const Objet objets[], size_t nombre)
{
    IndexSpatial nouveau = {0};
    nouveau.methode = methode;
    nouveau.objets = objets;
    nouveau.nombre = nombre;
    if (nombre > 0 && objets == NULL) {
        return 0;
    }
    switch (methode) {
        case METHODE_NAIVE:
            break;
        case METHODE_GRILLE:
            if (!construire_grille(&nouveau.grille, objets, nombre, TAILLE_CELLULE_DEFAUT)) {
                return 0;
            }
            break;
        case METHODE_QUADTREE:
            if (!construire_quadtree(&nouveau.arbre, objets, nombre,
                                     QUADTREE_CAPACITE_DEFAUT, QUADTREE_PROFONDEUR_DEFAUT)) {
                return 0;
            }
            break;
        default:
            return 0;
    }
    liberer_index(index);
    *index = nouveau;
    return 1;
}

size_t rectangle_index(const IndexSpatial *index, Rectangle zone, size_t ids[])
{
    if (index->methode == METHODE_GRILLE) {
        return rechercher_rectangle_grille(&index->grille, zone, ids);
    }
    if (index->methode == METHODE_QUADTREE) {
        return rechercher_rectangle_quadtree(&index->arbre, zone, ids);
    }
    return rechercher_rectangle_naif(index->objets, index->nombre, zone, ids);
}

size_t voisins_index(const IndexSpatial *index, double x, double y, size_t k, Voisin voisins[])
{
    if (index->methode == METHODE_GRILLE) {
        return rechercher_voisins_grille(&index->grille, x, y, k, voisins);
    }
    if (index->methode == METHODE_QUADTREE) {
        return rechercher_voisins_quadtree(&index->arbre, x, y, k, voisins);
    }
    return rechercher_voisins_naif(index->objets, index->nombre, x, y, k, voisins);
}

uint64_t collisions_index(const IndexSpatial *index, PaireCollision paires[], size_t capacite)
{
    if (index->methode == METHODE_GRILLE) {
        return detecter_collisions_grille(&index->grille, paires, capacite);
    }
    if (index->methode == METHODE_QUADTREE) {
        return detecter_collisions_quadtree(&index->arbre, paires, capacite);
    }
    return detecter_collisions_naif(index->objets, index->nombre, paires, capacite);
}

size_t memoire_index(const IndexSpatial *index)
{
    if (index->methode == METHODE_GRILLE) {
        return sizeof(Grille) + (index->nombre + index->grille.cote * index->grille.cote)
                                * sizeof(size_t);
    }
    if (index->methode == METHODE_QUADTREE) {
        return sizeof(Quadtree) + index->nombre * sizeof(size_t)
               + index->arbre.nombre_noeuds * sizeof(NoeudQuadtree);
    }
    return 0;
}
