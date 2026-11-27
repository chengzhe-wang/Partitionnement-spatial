#include "naif.h"

#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NOMBRE_MAX 1000000UL
#define APERCU_RESULTATS 10

typedef enum {
    GENERATION,
    RECTANGLE,
    PROCHES,
    COLLISIONS
} Operation;

static void afficher_utilisation(const char *programme)
{
    fprintf(stderr,
            "Utilisation : %s [nombre] [graine] [uniforme|amas] "
            "[homogene|variable] [requete]\n"
            "Requêtes facultatives, après les quatre paramètres de scène :\n"
            "  rectangle x_min y_min x_max y_max\n"
            "  proches x y k\n"
            "  collisions\n"
            "Coordonnées entre 0 et 1000. Nombre entre 1 et 1000000.\n"
            "Graine entre 0 et 4294967295. k entre 0 et 1000000.\n", programme);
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

static int lire_coordonnee(const char *texte, double *resultat)
{
    char *fin;
    double valeur;

    errno = 0;
    valeur = strtod(texte, &fin);
    if (fin == texte || *fin != '\0' || errno == ERANGE ||
        !isfinite(valeur) || valeur < 0.0 || valeur > TAILLE_MONDE) {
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
    Operation operation = GENERATION;
    Rectangle zone = {0.0, 0.0, 0.0, 0.0};
    double point_x = 0.0;
    double point_y = 0.0;
    unsigned long k = 0;
    Objet *objets;

    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        afficher_utilisation(argv[0]);
        return EXIT_SUCCESS;
    }
    if ((argc > 1 && (!lire_entier(argv[1], NOMBRE_MAX, &nombre) || nombre == 0)) ||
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

    if (argc > 5) {
        if (strcmp(argv[5], "rectangle") == 0 && argc == 10 &&
            lire_coordonnee(argv[6], &zone.x_min) &&
            lire_coordonnee(argv[7], &zone.y_min) &&
            lire_coordonnee(argv[8], &zone.x_max) &&
            lire_coordonnee(argv[9], &zone.y_max) &&
            zone.x_min <= zone.x_max && zone.y_min <= zone.y_max) {
            operation = RECTANGLE;
        } else if (strcmp(argv[5], "proches") == 0 && argc == 9 &&
                   lire_coordonnee(argv[6], &point_x) &&
                   lire_coordonnee(argv[7], &point_y) &&
                   lire_entier(argv[8], NOMBRE_MAX, &k)) {
            operation = PROCHES;
        } else if (strcmp(argv[5], "collisions") == 0 && argc == 6) {
            operation = COLLISIONS;
        } else {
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

    if (operation == RECTANGLE) {
        size_t *ids = malloc((size_t)nombre * sizeof(*ids));
        size_t total;

        if (ids == NULL) {
            fprintf(stderr, "Impossible d'allouer les résultats.\n");
            free(objets);
            return EXIT_FAILURE;
        }
        total = rechercher_rectangle_naif(objets, (size_t)nombre, zone, ids);
        printf("\nRecherche naïve : rectangle (%.2f, %.2f) à (%.2f, %.2f)\n",
               zone.x_min, zone.y_min, zone.x_max, zone.y_max);
        printf("Objets intersectant le rectangle : %zu\n", total);
        printf("Identifiants (au maximum %d) :", APERCU_RESULTATS);
        for (size_t i = 0; i < total && i < APERCU_RESULTATS; i++) {
            printf(" %zu", ids[i]);
        }
        printf("\n");
        free(ids);
    } else if (operation == PROCHES) {
        size_t capacite = (size_t)(k < nombre ? k : nombre);
        Voisin *voisins = NULL;
        size_t total;

        if (capacite > 0) {
            voisins = malloc(capacite * sizeof(*voisins));
            if (voisins == NULL) {
                fprintf(stderr, "Impossible d'allouer les résultats.\n");
                free(objets);
                return EXIT_FAILURE;
            }
        }
        total = rechercher_voisins_naif(objets, (size_t)nombre, point_x, point_y,
                                        capacite, voisins);
        printf("\nRecherche naïve : %lu voisins de (%.2f, %.2f)\n", k, point_x, point_y);
        printf("Voisins trouvés : %zu (aperçu au maximum %d)\n", total, APERCU_RESULTATS);
        for (size_t i = 0; i < total && i < APERCU_RESULTATS; i++) {
            printf("  Objet %zu : distance %.2f\n", voisins[i].id,
                   sqrt(voisins[i].distance_carree));
        }
        free(voisins);
    } else if (operation == COLLISIONS) {
        PaireCollision paires[APERCU_RESULTATS];
        uint64_t total;

        printf("\nDétection naïve des collisions (%" PRIu64 " paires à tester)...\n",
               (uint64_t)nombre * (nombre - 1) / 2);
        fflush(stdout);
        total = detecter_collisions_naif(objets, (size_t)nombre, paires, APERCU_RESULTATS);
        printf("Paires en collision : %" PRIu64 " (aperçu au maximum %d)\n",
               total, APERCU_RESULTATS);
        for (size_t i = 0; i < total && i < APERCU_RESULTATS; i++) {
            printf("  Objets %zu et %zu\n", paires[i].id_a, paires[i].id_b);
        }
    } else {
        printf("\nPour lancer une recherche, voir : %s --help\n", argv[0]);
    }

    free(objets);
    return EXIT_SUCCESS;
}
