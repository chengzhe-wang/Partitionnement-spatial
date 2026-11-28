#include "svg.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *chemin = "build/test_export.svg";

static char *lire_fichier(void)
{
    FILE *fichier = fopen(chemin, "rb");
    assert(fichier);
    assert(fseek(fichier, 0, SEEK_END) == 0);
    long longueur = ftell(fichier);
    assert(longueur >= 0);
    rewind(fichier);
    char *texte = malloc((size_t)longueur + 1);
    assert(texte);
    assert(fread(texte, 1, (size_t)longueur, fichier) == (size_t)longueur);
    texte[longueur] = '\0';
    assert(fclose(fichier) == 0);
    return texte;
}

static size_t compter(const char *debut, const char *fin, const char *motif)
{
    size_t n = 0;
    const char *position = debut;
    while ((position = strstr(position, motif)) != NULL && position < fin) {
        n++;
        position += strlen(motif);
    }
    return n;
}

static void tester_methodes(void)
{
    const Objet objets[] = {
        {42, 100, 100, 10, 0, 0}, {7, 120, 100, 10, 0, 0},
        {100, 900, 900, 1, 0, 0}, {33, 100, 100, 1, 0, 0},
        {91, 500, 500, 200, 0, 0}, {2, 710, 500, 10, 0, 0},
        {77, 800, 500, 10, 0, 0}, {88, 500, 500, 0, 0, 0},
        {199, 50, 950, 1, 0, 0}, {200, 950, 50, 1, 0, 0}
    };
    const int attendus[] = {1, 1, 0, 1, 1, 1, 0, 1, 0, 0};
    for (int m = 0; m < 3; m++) {
        IndexSpatial index = {0};
        remove(chemin);
        assert(construire_index(&index, (Methode)m, objets, 10));
        assert(collisions_index(&index, NULL, 0) == 4);
        assert(exporter_svg(&index, chemin, 42, REPARTITION_UNIFORME, RAYONS_VARIABLES, 0));
        char *texte = lire_fichier();
        assert(strstr(texte, "data-collisions=\"4\""));
        assert(strstr(texte, "data-etapes=\"0\""));
        assert(compter(texte, texte + strlen(texte), "data-id=") == 10);
        for (size_t i = 0; i < 10; i++) {
            char motif[100];
            snprintf(motif, sizeof(motif), "data-id=\"%zu\" data-collision=\"%s\"",
                     objets[i].id, attendus[i] ? "true" : "false");
            assert(strstr(texte, motif));
        }
        const char *partitions = strstr(texte, "<g id=\"partitions\"");
        assert(partitions);
        const char *fin = strstr(partitions, "</g>");
        assert(fin);
        assert(compter(partitions, fin, "<path") == (m == METHODE_GRILLE ? 19 : 0));
        assert(compter(partitions, fin, "<rect") == (m == METHODE_QUADTREE ? 4 : 0));
        /* Un second export ne doit pas écraser le fichier déjà présent. */
        assert(!exporter_svg(&index, chemin, 99, REPARTITION_AMAS, RAYONS_HOMOGENES, 10));
        char *apres = lire_fichier();
        assert(strcmp(texte, apres) == 0);
        free(apres);
        free(texte);
        liberer_index(&index);
        assert(remove(chemin) == 0);
    }
}

static void tester_export_complet(void)
{
    Objet objets[50];
    IndexSpatial index = {0};
    for (size_t i = 0; i < 50; i++) {
        objets[i] = (Objet){100 - i, 500, 500, 5, 1, 1};
    }
    assert(construire_index(&index, METHODE_QUADTREE, objets, 50));
    assert(exporter_svg(&index, chemin, 42, REPARTITION_AMAS, RAYONS_HOMOGENES, 0));
    char *texte = lire_fichier();
    assert(strstr(texte, "data-collisions=\"1225\""));
    assert(compter(texte, texte + strlen(texte), "data-collision=\"true\"") == 50);
    free(texte);
    assert(remove(chemin) == 0);
    deplacer_scene(objets, 50, 10);
    assert(construire_index(&index, METHODE_QUADTREE, objets, 50));
    assert(exporter_svg(&index, chemin, 42, REPARTITION_AMAS, RAYONS_HOMOGENES, 10));
    texte = lire_fichier();
    assert(strstr(texte, "data-etapes=\"10\""));
    assert(strstr(texte, "cx=\"510.000000\" cy=\"510.000000\""));
    free(texte);
    assert(remove(chemin) == 0);
    assert(construire_index(&index, METHODE_GRILLE, NULL, 0));
    assert(exporter_svg(&index, chemin, 42, REPARTITION_UNIFORME, RAYONS_HOMOGENES, 0));
    texte = lire_fichier();
    assert(strstr(texte, "data-collisions=\"0\""));
    assert(strstr(texte, "data-id=") == NULL);
    free(texte);
    assert(remove(chemin) == 0);
    liberer_index(&index);
}

int main(void)
{
    tester_methodes();
    puts("OK : géométrie, collisions et partitions SVG des trois méthodes");
    tester_export_complet();
    puts("OK : toutes les collisions affichées, déplacements, scène vide et fichiers préservés");
    return 0;
}
