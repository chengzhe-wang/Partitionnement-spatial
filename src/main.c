#include "scene.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NOMBRE_MAX 1000000UL

static void afficher_utilisation(const char *programme)
{
    fprintf(stderr,
            "Utilisation : %s [nombre] [graine] [uniforme|amas] "
            "[homogene|variable]\n", programme);
}

static int lire_entier(const char *texte, unsigned long maximum,
                       unsigned long *resultat)
{
    char *fin;
    unsigned long valeur;

    if (*texte < '0' || *texte > '9') {
        return 0;
    }
    errno = 0;
    valeur = strtoul(texte, &fin, 10);
    if (errno == ERANGE || *fin != '\0' || valeur > maximum) {
        return 0;
    }
    *resultat = valeur;
    return 1;
}

int main(int argc, char *argv[])
{
    unsigned long nombre = 100;
    unsigned long graine = 42;
    Repartition repartition = REPARTITION_UNIFORME;
    Tailles tailles = RAYONS_HOMOGENES;
    Objet *objets;

    if (argc > 5 ||
        (argc > 1 && (!lire_entier(argv[1], NOMBRE_MAX, &nombre) || nombre == 0)) ||
        (argc > 2 && !lire_entier(argv[2], UINT32_MAX, &graine))) {
        afficher_utilisation(argv[0]);
        return EXIT_FAILURE;
    }
    if (argc > 3) {
        if (strcmp(argv[3], "amas") == 0) {
            repartition = REPARTITION_AMAS;
        } else if (strcmp(argv[3], "uniforme") != 0) {
            afficher_utilisation(argv[0]);
            return EXIT_FAILURE;
        }
    }
    if (argc > 4) {
        if (strcmp(argv[4], "variable") == 0) {
            tailles = RAYONS_VARIABLES;
        } else if (strcmp(argv[4], "homogene") != 0) {
            afficher_utilisation(argv[0]);
            return EXIT_FAILURE;
        }
    }

    objets = malloc((size_t)nombre * sizeof(*objets));
    if (objets == NULL) {
        fprintf(stderr, "Impossible d'allouer la mémoire pour les objets.\n");
        return EXIT_FAILURE;
    }
    generer_scene(objets, (size_t)nombre, (uint32_t)graine, repartition, tailles);

    printf("Monde : %.0f x %.0f\n", TAILLE_MONDE, TAILLE_MONDE);
    printf("Objets : %lu | Graine : %" PRIu32 " | Répartition : %s | Tailles : %s\n",
           nombre, (uint32_t)graine,
           repartition == REPARTITION_AMAS ? "amas" : "uniforme",
           tailles == RAYONS_VARIABLES ? "variables" : "homogènes");
    printf("Aperçu des objets (au maximum 5) :\n");
    for (size_t i = 0; i < (size_t)nombre && i < 5; i++) {
        printf("  %zu : position (%.2f, %.2f), rayon %.2f, vitesse (%.2f, %.2f)\n",
               objets[i].id, objets[i].x, objets[i].y, objets[i].rayon,
               objets[i].vitesse_x, objets[i].vitesse_y);
    }

    free(objets);
    return EXIT_SUCCESS;
}
