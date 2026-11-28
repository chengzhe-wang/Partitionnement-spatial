#ifndef SCENE_H
#define SCENE_H

#include <stddef.h>
#include <stdint.h>

#define TAILLE_MONDE 1000.0

typedef struct {
    size_t id;
    double x;
    double y;
    double rayon;
    double vitesse_x;
    double vitesse_y;
} Objet;

typedef enum {
    REPARTITION_UNIFORME,
    REPARTITION_AMAS
} Repartition;

typedef enum {
    RAYONS_HOMOGENES,
    RAYONS_VARIABLES
} Tailles;

/* Remplit le tableau fourni avec une scène reproductible pour une graine donnée. */
void generer_scene(Objet objets[], size_t nombre, uint32_t graine,
                   Repartition repartition, Tailles tailles);

/* Déplace les centres et fait rebondir les cercles sur les bords du monde.
 * Les vitesses sont en unités par pas de temps. duree doit être finie et >= 0.
 * Les cercles doivent initialement tenir dans le monde (rayon <= 500).
 * Reconstruire les index spatiaux après cet appel. */
void deplacer_scene(Objet objets[], size_t nombre, double duree);

#endif
