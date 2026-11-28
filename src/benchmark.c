#include "benchmark.h"
#include "index_spatial.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define NB_CONSTRUCTIONS 20
#define NB_REQUETES 16
#define K_VOISINS 5
#define DUREE_MIN_US 5000.0

enum { MESURE_RECTANGLE, MESURE_VOISINS, MESURE_COLLISIONS };

typedef struct {
    double construction;
    double requetes[3];
    double deplacement;
    double mise_a_jour;
    size_t appels[3];
    size_t memoire;
    uint64_t controles[3];
} Mesures;

/* Rend les résultats observables, même avec une compilation très optimisée. */
static volatile uint64_t temoin = 0;

static double ecart_us(clock_t debut, clock_t fin)
{
    if (debut == (clock_t)-1 || fin == (clock_t)-1 || fin < debut) {
        return -1.0;
    }
    return ((double)fin - (double)debut) * 1000000.0 / CLOCKS_PER_SEC;
}

static int mesurer_construction(const Objet objets[], size_t nombre, Methode methode,
                                double *temps)
{
    *temps = 0.0;
    if (methode == METHODE_NAIVE) {
        return 1; /* Pas d'index à construire. */
    }
    for (size_t i = 0; i < NB_CONSTRUCTIONS; i++) {
        IndexSpatial index = {0};
        clock_t debut = clock();
        int succes = construire_index(&index, methode, objets, nombre);
        clock_t fin = clock();
        double duree = ecart_us(debut, fin);
        liberer_index(&index); /* Destruction exclue de la construction initiale. */
        if (!succes || duree < 0.0) {
            return 0;
        }
        *temps += duree / NB_CONSTRUCTIONS;
    }
    return 1;
}

static int mesurer_requete(const IndexSpatial *index, int operation, size_t ids[],
                           double *temps, size_t *appels, uint64_t *controle)
{
    Voisin voisins[K_VOISINS];
    size_t lot = operation == MESURE_COLLISIONS ? 1 : NB_REQUETES;
    clock_t debut = clock();
    double duree;
    *appels = 0;

    /* Répéter des lots pendant au moins 5 ms pour les requêtes très courtes.
     * Les 16 mêmes zones/points sont utilisés pour toutes les méthodes. */
    do {
        *controle = 0;
        for (size_t q = 0; q < lot; q++) {
            double x = 125.0 + 250.0 * (q % 4);
            double y = 125.0 + 250.0 * (q / 4);
            if (operation == MESURE_RECTANGLE) {
                Rectangle zone = {x - 100, y - 100, x + 100, y + 100};
                *controle += rectangle_index(index, zone, ids);
            } else if (operation == MESURE_VOISINS) {
                size_t n = voisins_index(index, x, y, K_VOISINS, voisins);
                for (size_t i = 0; i < n; i++) {
                    *controle += voisins[i].id + 1;
                }
            } else {
                *controle = collisions_index(index, NULL, 0);
            }
        }
        temoin += *controle;
        *appels += lot;
        duree = ecart_us(debut, clock());
        if (duree < 0.0 || (*appels >= 10000000 && duree < DUREE_MIN_US)) {
            return 0;
        }
    } while (duree < DUREE_MIN_US);
    *temps = duree / *appels;
    return 1;
}

static int mesurer_scene(size_t nombre, uint32_t graine, Repartition repartition,
                         Tailles tailles, Methode methode, int dynamique,
                         size_t etapes, Mesures *mesures)
{
    Objet *objets = malloc(nombre * sizeof(*objets));
    size_t *ids = malloc(nombre * sizeof(*ids));
    IndexSpatial index = {0};
    int succes = 0;
    *mesures = (Mesures){0};
    if (objets == NULL || ids == NULL) {
        goto nettoyage;
    }
    generer_scene(objets, nombre, graine, repartition, tailles);
    if (!mesurer_construction(objets, nombre, methode, &mesures->construction) ||
        !construire_index(&index, methode, objets, nombre)) {
        goto nettoyage;
    }
    mesures->memoire = memoire_index(&index);
    for (size_t etape = 0; etape < etapes; etape++) {
        if (dynamique) {
            clock_t debut = clock();
            deplacer_scene(objets, nombre, 1.0);
            double duree = ecart_us(debut, clock());
            if (duree < 0.0) {
                goto nettoyage;
            }
            mesures->deplacement += duree / etapes;
            if (methode != METHODE_NAIVE) {
                debut = clock();
                int construit = construire_index(&index, methode, objets, nombre);
                duree = ecart_us(debut, clock());
                if (!construit || duree < 0.0) {
                    goto nettoyage;
                }
                mesures->mise_a_jour += duree / etapes;
            }
        }
        if (memoire_index(&index) > mesures->memoire) {
            mesures->memoire = memoire_index(&index);
        }
        for (int operation = 0; operation < 3; operation++) {
            double temps;
            size_t appels;
            if (!mesurer_requete(&index, operation, ids, &temps, &appels,
                                 &mesures->controles[operation])) {
                goto nettoyage;
            }
            mesures->requetes[operation] += temps / etapes;
            mesures->appels[operation] += appels;
        }
    }
    succes = 1;

nettoyage:
    liberer_index(&index);
    free(ids);
    free(objets);
    return succes;
}

int lancer_benchmark(const char *chemin, int complet)
{
    const size_t nombres[] = {100, 1000, 5000, 20000};
    size_t nb_nombres = complet ? 4 : 2;
    size_t repetitions = complet ? 3 : 1;
    size_t pas_dynamiques = complet ? 10 : 3;
    size_t lignes = 0;
    size_t total_lignes = nb_nombres * 2 * 2 * 2 * repetitions * 3;
    /* Le mode x de C11 empêche d'écraser une campagne précédente. */
    FILE *fichier = fopen(chemin, "wx");
    if (fichier == NULL) {
        fprintf(stderr, "Impossible de créer %s. Choisir un nouveau nom dans un dossier existant.\n", chemin);
        return 0;
    }
    fprintf(fichier,
            "profil,n,repartition,tailles,scene,repetition,graine,methode,etapes,constructions,"
            "k,requetes_distinctes,construction_us,rectangle_us,voisins_us,collisions_us,"
            "deplacement_us,mise_a_jour_us,memoire_objets_octets,memoire_index_octets,"
            "memoire_resultats_octets,appels_rectangle,appels_voisins,appels_collisions,"
            "collisions_fin,clock_ticks_par_seconde\n");

    for (size_t t = 0; t < nb_nombres; t++) {
        for (int repartition = 0; repartition < 2; repartition++) {
            for (int tailles = 0; tailles < 2; tailles++) {
                for (int dynamique = 0; dynamique < 2; dynamique++) {
                    for (size_t repetition = 0; repetition < repetitions; repetition++) {
                        uint64_t reference[3] = {0};
                        for (int ordre = 0; ordre < 3; ordre++) {
                            /* Alterner l'ordre des méthodes entre les répétitions. */
                            Methode methode = (Methode)((ordre + repetition) % 3);
                            Mesures mesures;
                            uint32_t graine = (uint32_t)(42 + repetition);
                            size_t etapes = dynamique ? pas_dynamiques : 1;
                            printf("Mesure %zu/%zu : n=%zu, %s, %s, %s, %s\n",
                                   lignes + 1, total_lignes, nombres[t],
                                   repartition ? "amas" : "uniforme", tailles ? "variable" : "homogene",
                                   dynamique ? "dynamique" : "statique", nom_methode(methode));
                            fflush(stdout);
                            if (!mesurer_scene(nombres[t], graine, (Repartition)repartition,
                                                (Tailles)tailles, methode, dynamique, etapes, &mesures)) {
                                goto echec;
                            }
                            /* Contrôles simples hors chronométrage. Les tests C comparent
                             * en plus les listes complètes sur de petites scènes. */
                            for (size_t c = 0; c < 3; c++) {
                                if (ordre == 0) {
                                    reference[c] = mesures.controles[c];
                                } else if (reference[c] != mesures.controles[c]) {
                                    fprintf(stderr, "Résultats différents entre les méthodes.\n");
                                    goto echec;
                                }
                            }
                            fprintf(fichier,
                                    "%s,%zu,%s,%s,%s,%zu,%" PRIu32 ",%s,%zu,%d,%d,%d,"
                                    "%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%zu,%zu,%zu,"
                                    "%zu,%zu,%zu,%" PRIu64 ",%ld\n",
                                    complet ? "complet" : "rapide", nombres[t],
                                    repartition ? "amas" : "uniforme", tailles ? "variable" : "homogene",
                                    dynamique ? "dynamique" : "statique", repetition + 1, graine,
                                    nom_methode(methode), etapes,
                                    methode == METHODE_NAIVE ? 0 : NB_CONSTRUCTIONS, K_VOISINS, NB_REQUETES,
                                    mesures.construction, mesures.requetes[0], mesures.requetes[1],
                                    mesures.requetes[2], mesures.deplacement, mesures.mise_a_jour,
                                    nombres[t] * sizeof(Objet), mesures.memoire,
                                    nombres[t] * sizeof(size_t) + K_VOISINS * sizeof(Voisin),
                                    mesures.appels[0], mesures.appels[1], mesures.appels[2],
                                    mesures.controles[2], (long)CLOCKS_PER_SEC);
                            if (fflush(fichier) != 0 || ferror(fichier)) {
                                goto echec;
                            }
                            lignes++;
                        }
                    }
                }
            }
        }
    }
    if (fclose(fichier) != 0) {
        fprintf(stderr, "Erreur lors de la fermeture du CSV.\n");
        return 0;
    }
    printf("Terminé : %zu lignes écrites dans %s\n", lignes, chemin);
    return 1;

echec:
    fclose(fichier);
    fprintf(stderr, "Mesures interrompues. Le fichier %s est partiel.\n", chemin);
    return 0;
}
