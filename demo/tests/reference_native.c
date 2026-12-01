/* Référence C native pour vérifier le moteur intégré à la page HTML.
 * Utilisée seulement par make test-demo. */
#include "naif.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc != 6) return EXIT_FAILURE;
    size_t n = (size_t)strtoul(argv[1], NULL, 10);
    if (n > 1000) return EXIT_FAILURE;
    Objet *objets = malloc((n ? n : 1) * sizeof(*objets));
    size_t *ids = malloc((n ? n : 1) * sizeof(*ids));
    if (!objets || !ids) { free(objets); free(ids); return EXIT_FAILURE; }
    generer_scene(objets, n, (uint32_t)strtoul(argv[2], NULL, 10),
                  (Repartition)atoi(argv[3]), (Tailles)atoi(argv[4]));
    for (int i = 0; i < atoi(argv[5]); i++) deplacer_scene(objets, n, 1.0);

    printf("{\"positions\":[");
    for (size_t i = 0; i < n; i++) {
        printf("%s%.17g,%.17g,%.17g", i ? "," : "", objets[i].x, objets[i].y, objets[i].rayon);
    }
    size_t trouves = rechercher_rectangle_naif(objets, n, (Rectangle){150,150,350,350}, ids);
    printf("],\"rectangle\":[");
    for (size_t i = 0; i < trouves; i++) printf("%s%zu", i ? "," : "", ids[i]);
    Voisin voisins[5];
    trouves = rechercher_voisins_naif(objets, n, 250, 250, 5, voisins);
    printf("],\"voisins\":[");
    for (size_t i = 0; i < trouves; i++) {
        printf("%s[%zu,%.17g]", i ? "," : "", voisins[i].id, voisins[i].distance_carree);
    }
    uint64_t total = detecter_collisions_naif(objets, n, NULL, 0);
    PaireCollision *paires = malloc((total ? (size_t)total : 1) * sizeof(*paires));
    if (!paires) { free(ids); free(objets); return EXIT_FAILURE; }
    detecter_collisions_naif(objets, n, paires, (size_t)total);
    printf("],\"total\":%" PRIu64 ",\"paires\":[", total);
    for (size_t i = 0; i < (size_t)total; i++) {
        printf("%s[%zu,%zu]", i ? "," : "", paires[i].id_a, paires[i].id_b);
    }
    puts("]}");
    free(paires); free(ids); free(objets);
    return EXIT_SUCCESS;
}
