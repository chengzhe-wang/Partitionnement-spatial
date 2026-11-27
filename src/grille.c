#include "grille.h"

#include <math.h>
#include <stdlib.h>

/* Limiter l'indice aux cellules du monde, y compris pour la coordonnée 1000. */
static size_t coordonnee_cellule(const Grille *grille, double coordonnee)
{
    if (coordonnee <= 0.0) {
        return 0;
    }
    if (coordonnee >= TAILLE_MONDE) {
        return grille->cote - 1;
    }
    return (size_t)(coordonnee / grille->taille_cellule);
}

void liberer_grille(Grille *grille)
{
    free(grille->premiers);
    free(grille->suivants);
    *grille = (Grille){0};
}

int construire_grille(Grille *grille, const Objet objets[], size_t nombre,
                       double taille_cellule)
{
    Grille nouvelle = {0};

    if (!isfinite(taille_cellule) || taille_cellule < 1.0 ||
        taille_cellule > TAILLE_MONDE ||
        (nombre > 0 && objets == NULL) || nombre > SIZE_MAX / sizeof(size_t)) {
        return 0;
    }
    nouvelle.objets = objets;
    nouvelle.nombre = nombre;
    nouvelle.taille_cellule = taille_cellule;
    nouvelle.cote = (size_t)ceil(TAILLE_MONDE / taille_cellule);
    nouvelle.premiers = malloc(nouvelle.cote * nouvelle.cote * sizeof(size_t));
    if (nombre > 0) {
        nouvelle.suivants = malloc(nombre * sizeof(size_t));
    }
    if (nouvelle.premiers == NULL || (nombre > 0 && nouvelle.suivants == NULL)) {
        liberer_grille(&nouvelle);
        return 0;
    }

    for (size_t cellule = 0; cellule < nouvelle.cote * nouvelle.cote; cellule++) {
        nouvelle.premiers[cellule] = SIZE_MAX;
    }
    for (size_t i = 0; i < nombre; i++) {
        const Objet *objet = &objets[i];
        size_t colonne;
        size_t ligne;
        size_t cellule;

        if (!isfinite(objet->x) || !isfinite(objet->y) || !isfinite(objet->rayon) ||
            objet->x < 0.0 || objet->x > TAILLE_MONDE ||
            objet->y < 0.0 || objet->y > TAILLE_MONDE ||
            objet->rayon < 0.0 || objet->rayon > TAILLE_MONDE) {
            liberer_grille(&nouvelle);
            return 0;
        }
        colonne = coordonnee_cellule(&nouvelle, objet->x);
        ligne = coordonnee_cellule(&nouvelle, objet->y);
        cellule = ligne * nouvelle.cote + colonne;

        /* Ajouter l'objet en tête de la liste de sa cellule. */
        nouvelle.suivants[i] = nouvelle.premiers[cellule];
        nouvelle.premiers[cellule] = i;
        if (objet->rayon > nouvelle.rayon_max) {
            nouvelle.rayon_max = objet->rayon;
        }
    }

    liberer_grille(grille);
    *grille = nouvelle;
    return 1;
}

size_t rechercher_rectangle_grille(const Grille *grille, Rectangle zone,
                                   size_t ids[])
{
    size_t trouves = 0;
    /* Un centre extérieur à la zone peut appartenir à un cercle qui la touche. */
    size_t x_min = coordonnee_cellule(grille, zone.x_min - grille->rayon_max);
    size_t x_max = coordonnee_cellule(grille, zone.x_max + grille->rayon_max);
    size_t y_min = coordonnee_cellule(grille, zone.y_min - grille->rayon_max);
    size_t y_max = coordonnee_cellule(grille, zone.y_max + grille->rayon_max);

    for (size_t y = y_min; y <= y_max; y++) {
        for (size_t x = x_min; x <= x_max; x++) {
            size_t i = grille->premiers[y * grille->cote + x];
            while (i != SIZE_MAX) {
                if (cercle_intersecte_rectangle(&grille->objets[i], zone)) {
                    ids[trouves] = grille->objets[i].id;
                    trouves++;
                }
                i = grille->suivants[i];
            }
        }
    }
    return trouves;
}

static size_t examiner_voisins_cellule(const Grille *grille, size_t cellule,
                                       double x, double y, size_t k,
                                       Voisin voisins[], size_t trouves)
{
    size_t i = grille->premiers[cellule];
    while (i != SIZE_MAX) {
        Voisin candidat = {
            grille->objets[i].id,
            distance_carree(grille->objets[i].x, grille->objets[i].y, x, y)
        };
        trouves = inserer_voisin(voisins, trouves, k, candidat);
        i = grille->suivants[i];
    }
    return trouves;
}

size_t rechercher_voisins_grille(const Grille *grille, double x, double y,
                                 size_t k, Voisin voisins[])
{
    size_t trouves;
    size_t depart;

    if (k > grille->nombre) {
        k = grille->nombre;
    }
    if (k == 0) {
        return 0;
    }
    depart = coordonnee_cellule(grille, y) * grille->cote
             + coordonnee_cellule(grille, x);
    trouves = examiner_voisins_cellule(grille, depart, x, y, k, voisins, 0);

    /* Parcourir les cellules, mais ignorer leurs objets si aucun ne peut
     * améliorer les k meilleurs voisins déjà trouvés. */
    for (size_t cellule = 0; cellule < grille->cote * grille->cote; cellule++) {
        Rectangle zone;
        if (cellule == depart || grille->premiers[cellule] == SIZE_MAX) {
            continue;
        }
        zone.x_min = (cellule % grille->cote) * grille->taille_cellule;
        zone.y_min = (cellule / grille->cote) * grille->taille_cellule;
        zone.x_max = fmin(zone.x_min + grille->taille_cellule, TAILLE_MONDE);
        zone.y_max = fmin(zone.y_min + grille->taille_cellule, TAILLE_MONDE);

        /* Garder l'égalité pour départager les identifiants à distance égale. */
        if (trouves == k &&
            distance_rectangle_carree(x, y, zone) > voisins[k - 1].distance_carree) {
            continue;
        }
        trouves = examiner_voisins_cellule(grille, cellule, x, y, k, voisins, trouves);
    }
    return trouves;
}

uint64_t detecter_collisions_grille(const Grille *grille, PaireCollision paires[],
                                   size_t capacite)
{
    uint64_t total = 0;

    for (size_t i = 0; i < grille->nombre; i++) {
        const Objet *objet = &grille->objets[i];
        double portee = objet->rayon + grille->rayon_max;
        size_t x_min = coordonnee_cellule(grille, objet->x - portee);
        size_t x_max = coordonnee_cellule(grille, objet->x + portee);
        size_t y_min = coordonnee_cellule(grille, objet->y - portee);
        size_t y_max = coordonnee_cellule(grille, objet->y + portee);

        for (size_t y = y_min; y <= y_max; y++) {
            for (size_t x = x_min; x <= x_max; x++) {
                size_t j = grille->premiers[y * grille->cote + x];
                while (j != SIZE_MAX) {
                    /* Chaque objet appartient à une seule cellule.
                     * j > i évite les doublons et les comparaisons à soi-même. */
                    if (j > i && cercles_en_collision(objet, &grille->objets[j])) {
                        if (total < capacite) {
                            paires[(size_t)total].id_a = objet->id;
                            paires[(size_t)total].id_b = grille->objets[j].id;
                        }
                        total++;
                    }
                    j = grille->suivants[j];
                }
            }
        }
    }
    return total;
}
