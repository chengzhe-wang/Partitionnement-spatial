#include "scene.h"

#include <math.h>

/* Générateur simple et identique sur les plateformes disposant de uint32_t. */
static double aleatoire(uint32_t *etat)
{
    *etat = *etat * UINT32_C(1664525) + UINT32_C(1013904223);
    return (double)*etat / 4294967296.0;
}

static void deplacer_axe(double *position, double *vitesse, double rayon, double duree)
{
    double minimum = rayon;
    double maximum = TAILLE_MONDE - rayon;
    if (minimum == maximum) {
        *position = minimum;
        *vitesse = 0.0;
        return;
    }
    *position += *vitesse * duree;
    /* Conserver la distance parcourue après un rebond, même si plusieurs
     * traversées du monde ont lieu pendant le même pas de temps. */
    while (*position < minimum || *position > maximum) {
        if (*position < minimum) {
            *position = 2.0 * minimum - *position;
            *vitesse = -*vitesse;
        }
        if (*position > maximum) {
            *position = 2.0 * maximum - *position;
            *vitesse = -*vitesse;
        }
    }
    if (*position == minimum) {
        *vitesse = fabs(*vitesse);
    } else if (*position == maximum) {
        *vitesse = -fabs(*vitesse);
    }
}

void deplacer_scene(Objet objets[], size_t nombre, double duree)
{
    if (duree == 0.0) {
        return;
    }
    for (size_t i = 0; i < nombre; i++) {
        deplacer_axe(&objets[i].x, &objets[i].vitesse_x, objets[i].rayon, duree);
        deplacer_axe(&objets[i].y, &objets[i].vitesse_y, objets[i].rayon, duree);
    }
}

void generer_scene(Objet objets[], size_t nombre, uint32_t graine,
                   Repartition repartition, Tailles tailles)
{
    /* Quatre centres fixes facilitent la comparaison entre différentes scènes. */
    const double centres[4][2] = {
        {250.0, 250.0}, {750.0, 250.0}, {250.0, 750.0}, {750.0, 750.0}
    };
    uint32_t etat = graine;

    for (size_t i = 0; i < nombre; i++) {
        Objet *objet = &objets[i];
        double x;
        double y;

        objet->id = i;
        objet->rayon = tailles == RAYONS_VARIABLES
                           ? 2.0 + 13.0 * aleatoire(&etat)
                           : 5.0;

        if (repartition == REPARTITION_AMAS) {
            size_t centre = i % 4;
            x = centres[centre][0] + 200.0 * (aleatoire(&etat) - 0.5);
            y = centres[centre][1] + 200.0 * (aleatoire(&etat) - 0.5);
        } else {
            double espace = TAILLE_MONDE - 2.0 * objet->rayon;
            x = objet->rayon + espace * aleatoire(&etat);
            y = objet->rayon + espace * aleatoire(&etat);
        }

        /* Le cercle entier reste à l'intérieur du monde. */
        objet->x = x;
        objet->y = y;
        objet->vitesse_x = 4.0 * aleatoire(&etat) - 2.0;
        objet->vitesse_y = 4.0 * aleatoire(&etat) - 2.0;
    }
}
