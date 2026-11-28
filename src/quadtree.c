#include "quadtree.h"

#include <math.h>
#include <stdlib.h>

static NoeudQuadtree *creer_noeud(Quadtree *arbre, Rectangle zone)
{
    NoeudQuadtree *noeud = malloc(sizeof(*noeud));
    if (noeud != NULL) {
        *noeud = (NoeudQuadtree){0};
        noeud->zone = zone;
        noeud->premier = SIZE_MAX;
        arbre->nombre_noeuds++;
    }
    return noeud;
}

static void liberer_noeud(NoeudQuadtree *noeud)
{
    if (noeud == NULL) {
        return;
    }
    for (size_t i = 0; i < 4; i++) {
        liberer_noeud(noeud->enfants[i]);
    }
    free(noeud);
}

void liberer_quadtree(Quadtree *arbre)
{
    liberer_noeud(arbre->racine);
    free(arbre->suivants);
    *arbre = (Quadtree){0};
}

static size_t choisir_quadrant(Rectangle zone, double x, double y)
{
    double milieu_x = (zone.x_min + zone.x_max) / 2.0;
    double milieu_y = (zone.y_min + zone.y_max) / 2.0;
    /* Sur une séparation, choisir la moitié aux coordonnées supérieures. */
    return (x >= milieu_x ? 1 : 0) + (y >= milieu_y ? 2 : 0);
}

static int subdiviser(Quadtree *arbre, NoeudQuadtree *noeud, size_t profondeur)
{
    double milieu_x;
    double milieu_y;
    size_t i;

    if (noeud->nombre <= arbre->capacite || profondeur >= arbre->profondeur_max) {
        return 1;
    }
    milieu_x = (noeud->zone.x_min + noeud->zone.x_max) / 2.0;
    milieu_y = (noeud->zone.y_min + noeud->zone.y_max) / 2.0;
    for (size_t q = 0; q < 4; q++) {
        Rectangle zone = noeud->zone;
        if (q % 2 == 0) {
            zone.x_max = milieu_x;
        } else {
            zone.x_min = milieu_x;
        }
        if (q < 2) {
            zone.y_max = milieu_y;
        } else {
            zone.y_min = milieu_y;
        }
        noeud->enfants[q] = creer_noeud(arbre, zone);
        if (noeud->enfants[q] == NULL) {
            return 0; /* Le constructeur libérera aussi les enfants déjà créés. */
        }
    }

    /* Répartir la liste du parent entre ses quatre enfants. Chaque objet
     * reste dans une seule feuille, même si son cercle déborde de la zone. */
    i = noeud->premier;
    while (i != SIZE_MAX) {
        size_t suivant = arbre->suivants[i];
        size_t q = choisir_quadrant(noeud->zone, arbre->objets[i].x, arbre->objets[i].y);
        NoeudQuadtree *enfant = noeud->enfants[q];
        arbre->suivants[i] = enfant->premier;
        enfant->premier = i;
        enfant->nombre++;
        i = suivant;
    }
    noeud->premier = SIZE_MAX;
    for (size_t q = 0; q < 4; q++) {
        if (!subdiviser(arbre, noeud->enfants[q], profondeur + 1)) {
            return 0;
        }
    }
    return 1;
}

int construire_quadtree(Quadtree *arbre, const Objet objets[], size_t nombre,
                        size_t capacite, size_t profondeur_max)
{
    Quadtree nouveau = {0};
    Rectangle monde = {0, 0, TAILLE_MONDE, TAILLE_MONDE};

    if (capacite == 0 || profondeur_max > QUADTREE_PROFONDEUR_LIMITE ||
        (nombre > 0 && objets == NULL) || nombre > SIZE_MAX / sizeof(size_t)) {
        return 0;
    }
    nouveau.objets = objets;
    nouveau.nombre = nombre;
    nouveau.capacite = capacite;
    nouveau.profondeur_max = profondeur_max;
    if (nombre > 0) {
        nouveau.suivants = malloc(nombre * sizeof(size_t));
        if (nouveau.suivants == NULL) {
            return 0;
        }
    }
    nouveau.racine = creer_noeud(&nouveau, monde);
    if (nouveau.racine == NULL) {
        liberer_quadtree(&nouveau);
        return 0;
    }
    nouveau.racine->nombre = nombre;
    nouveau.racine->premier = nombre > 0 ? 0 : SIZE_MAX;
    for (size_t i = 0; i < nombre; i++) {
        const Objet *objet = &objets[i];
        if (!isfinite(objet->x) || !isfinite(objet->y) || !isfinite(objet->rayon) ||
            objet->x < 0.0 || objet->x > TAILLE_MONDE ||
            objet->y < 0.0 || objet->y > TAILLE_MONDE ||
            objet->rayon < 0.0 || objet->rayon > TAILLE_MONDE) {
            liberer_quadtree(&nouveau);
            return 0;
        }
        nouveau.suivants[i] = i + 1 < nombre ? i + 1 : SIZE_MAX;
        if (objet->rayon > nouveau.rayon_max) {
            nouveau.rayon_max = objet->rayon;
        }
    }
    if (!subdiviser(&nouveau, nouveau.racine, 0)) {
        liberer_quadtree(&nouveau);
        return 0;
    }
    liberer_quadtree(arbre);
    *arbre = nouveau;
    return 1;
}

static void rectangle_noeud(const Quadtree *arbre, const NoeudQuadtree *noeud,
                            Rectangle zone, Rectangle etendue, size_t ids[], size_t *trouves)
{
    if (noeud->nombre == 0 || noeud->zone.x_max < etendue.x_min ||
        noeud->zone.x_min > etendue.x_max || noeud->zone.y_max < etendue.y_min ||
        noeud->zone.y_min > etendue.y_max) {
        return;
    }
    if (noeud->enfants[0] == NULL) {
        for (size_t i = noeud->premier; i != SIZE_MAX; i = arbre->suivants[i]) {
            if (cercle_intersecte_rectangle(&arbre->objets[i], zone)) {
                ids[*trouves] = arbre->objets[i].id;
                (*trouves)++;
            }
        }
    } else {
        for (size_t q = 0; q < 4; q++) {
            rectangle_noeud(arbre, noeud->enfants[q], zone, etendue, ids, trouves);
        }
    }
}

size_t rechercher_rectangle_quadtree(const Quadtree *arbre, Rectangle zone,
                                     size_t ids[])
{
    size_t trouves = 0;
    Rectangle etendue = {
        zone.x_min - arbre->rayon_max, zone.y_min - arbre->rayon_max,
        zone.x_max + arbre->rayon_max, zone.y_max + arbre->rayon_max
    };
    rectangle_noeud(arbre, arbre->racine, zone, etendue, ids, &trouves);
    return trouves;
}

static size_t voisins_noeud(const Quadtree *arbre, const NoeudQuadtree *noeud,
                            double x, double y, size_t k, Voisin voisins[], size_t trouves)
{
    if (noeud->nombre == 0 ||
        (trouves == k && distance_rectangle_carree(x, y, noeud->zone)
                        > voisins[k - 1].distance_carree)) {
        return trouves;
    }
    if (noeud->enfants[0] == NULL) {
        for (size_t i = noeud->premier; i != SIZE_MAX; i = arbre->suivants[i]) {
            Voisin candidat = {
                arbre->objets[i].id,
                distance_carree(arbre->objets[i].x, arbre->objets[i].y, x, y)
            };
            trouves = inserer_voisin(voisins, trouves, k, candidat);
        }
    } else {
        /* Visiter d'abord le quadrant du point, puis les autres s'ils peuvent
         * encore améliorer le résultat. L'égalité reste examinée. */
        size_t premier = choisir_quadrant(noeud->zone, x, y);
        trouves = voisins_noeud(arbre, noeud->enfants[premier], x, y, k, voisins, trouves);
        for (size_t q = 0; q < 4; q++) {
            if (q != premier) {
                trouves = voisins_noeud(arbre, noeud->enfants[q], x, y, k, voisins, trouves);
            }
        }
    }
    return trouves;
}

size_t rechercher_voisins_quadtree(const Quadtree *arbre, double x, double y,
                                   size_t k, Voisin voisins[])
{
    if (k > arbre->nombre) {
        k = arbre->nombre;
    }
    if (k == 0) {
        return 0;
    }
    return voisins_noeud(arbre, arbre->racine, x, y, k, voisins, 0);
}

static void collisions_noeud(const Quadtree *arbre, const NoeudQuadtree *noeud,
                             size_t i, double portee_carree, PaireCollision paires[],
                             size_t capacite, uint64_t *total)
{
    const Objet *objet = &arbre->objets[i];
    if (noeud->nombre == 0 ||
        distance_rectangle_carree(objet->x, objet->y, noeud->zone) > portee_carree) {
        return;
    }
    if (noeud->enfants[0] == NULL) {
        for (size_t j = noeud->premier; j != SIZE_MAX; j = arbre->suivants[j]) {
            if (j > i && cercles_en_collision(objet, &arbre->objets[j])) {
                if (*total < capacite) {
                    paires[(size_t)*total].id_a = objet->id;
                    paires[(size_t)*total].id_b = arbre->objets[j].id;
                }
                (*total)++;
            }
        }
    } else {
        for (size_t q = 0; q < 4; q++) {
            collisions_noeud(arbre, noeud->enfants[q], i, portee_carree, paires, capacite, total);
        }
    }
}

uint64_t detecter_collisions_quadtree(const Quadtree *arbre,
                                     PaireCollision paires[], size_t capacite)
{
    uint64_t total = 0;
    for (size_t i = 0; i < arbre->nombre; i++) {
        double portee = arbre->objets[i].rayon + arbre->rayon_max;
        collisions_noeud(arbre, arbre->racine, i, portee * portee, paires, capacite, &total);
    }
    return total;
}
