#include "scene.h"

/* Générateur simple et identique sur les plateformes disposant de uint32_t. */
static double aleatoire(uint32_t *etat)
{
    *etat = *etat * UINT32_C(1664525) + UINT32_C(1013904223);
    return (double)*etat / 4294967296.0;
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
