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

#endif
