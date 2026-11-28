#include "svg.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    size_t id;
    size_t indice;
} ReferenceObjet;

static int comparer_references(const void *a, const void *b)
{
    const ReferenceObjet *x = a;
    const ReferenceObjet *y = b;
    return (x->id > y->id) - (x->id < y->id);
}

static int marquer_collisions(const IndexSpatial *index, unsigned char marques[], uint64_t *total)
{
    size_t n = index->nombre;
    if (n > SIZE_MAX / sizeof(ReferenceObjet)) {
        return 0;
    }
    size_t *ids = malloc((n > 0 ? n : 1) * sizeof(*ids));
    ReferenceObjet *references = malloc((n > 0 ? n : 1) * sizeof(*references));
    int succes = 0;
    *total = 0;
    if (ids == NULL || references == NULL) {
        goto nettoyage;
    }
    /* Les recherches renvoient des identifiants. Cette table triée permet
     * de retrouver leurs indices sans supposer que id == indice. */
    for (size_t i = 0; i < n; i++) {
        references[i] = (ReferenceObjet){index->objets[i].id, i};
    }
    qsort(references, n, sizeof(*references), comparer_references);
    for (size_t i = 1; i < n; i++) {
        if (references[i - 1].id == references[i].id) {
            goto nettoyage;
        }
    }
    for (size_t i = 0; i < n; i++) {
        const Objet *objet = &index->objets[i];
        Rectangle zone = {
            objet->x - objet->rayon, objet->y - objet->rayon,
            objet->x + objet->rayon, objet->y + objet->rayon
        };
        /* Tout cercle en collision touche aussi le rectangle qui entoure
         * l'objet. On filtre ensuite les candidats avec le test exact. */
        size_t trouves = rectangle_index(index, zone, ids);
        for (size_t c = 0; c < trouves; c++) {
            ReferenceObjet cle = {ids[c], 0};
            const ReferenceObjet *reference = bsearch(&cle, references, n,
                                                      sizeof(*references), comparer_references);
            if (reference == NULL) {
                goto nettoyage;
            }
            size_t j = reference->indice;
            if (j > i && cercles_en_collision(objet, &index->objets[j])) {
                marques[i] = 1;
                marques[j] = 1;
                (*total)++;
            }
        }
    }
    succes = 1;

nettoyage:
    free(ids);
    free(references);
    return succes;
}

static void dessiner_noeud(FILE *fichier, const NoeudQuadtree *noeud)
{
    if (noeud->enfants[0] == NULL) {
        fprintf(fichier, "<rect x=\"%.6f\" y=\"%.6f\" width=\"%.6f\" height=\"%.6f\"/>\n",
                noeud->zone.x_min, noeud->zone.y_min,
                noeud->zone.x_max - noeud->zone.x_min,
                noeud->zone.y_max - noeud->zone.y_min);
    } else {
        for (size_t q = 0; q < 4; q++) {
            dessiner_noeud(fichier, noeud->enfants[q]);
        }
    }
}

int exporter_svg(const IndexSpatial *index, const char *chemin, uint32_t graine,
                  Repartition repartition, Tailles tailles, size_t etapes)
{
    unsigned char *marques = calloc(index->nombre > 0 ? index->nombre : 1, sizeof(*marques));
    uint64_t collisions;
    size_t concernes = 0;
    FILE *fichier;
    if (marques == NULL) {
        return 0;
    }
    if (!marquer_collisions(index, marques, &collisions)) {
        free(marques);
        return 0;
    }
    fichier = fopen(chemin, "wx");
    if (fichier == NULL) {
        free(marques);
        return 0;
    }
    for (size_t i = 0; i < index->nombre; i++) {
        concernes += marques[i] != 0;
    }

    fprintf(fichier,
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 1120 1240\" "
            "width=\"1120\" height=\"1240\" font-family=\"sans-serif\" "
            "data-collisions=\"%" PRIu64 "\" data-etapes=\"%zu\">\n"
            "<title>Partitionnement spatial : %s</title>\n"
            "<desc>Les cercles rouges participent à au moins une collision. "
            "Les traits gris montrent les partitions de la structure.</desc>\n"
            "<rect width=\"1120\" height=\"1240\" fill=\"#f1f5f9\"/>\n"
            "<text x=\"60\" y=\"48\" font-size=\"32\" font-weight=\"bold\" fill=\"#0f172a\">"
            "Partitionnement spatial</text>\n"
            "<text x=\"60\" y=\"78\" font-size=\"17\" fill=\"#475569\">"
            "Méthode : %s, graine : %" PRIu32 ", répartition : %s, rayons : %s</text>\n"
            "<text x=\"60\" y=\"107\" font-size=\"18\" fill=\"#0f172a\">"
            "%zu objets, %" PRIu64 " paires en collision, %zu objets concernés, %zu pas</text>\n"
            "<circle cx=\"67\" cy=\"134\" r=\"6\" fill=\"#2563eb\"/>"
            "<text x=\"82\" y=\"140\" font-size=\"16\">Sans collision</text>\n"
            "<circle cx=\"270\" cy=\"134\" r=\"6\" fill=\"#dc2626\"/>"
            "<text x=\"285\" y=\"140\" font-size=\"16\">En collision</text>\n"
            "<path d=\"M 460 134 h 25\" stroke=\"#94a3b8\" stroke-width=\"2\"/>"
            "<text x=\"495\" y=\"140\" font-size=\"16\">Partitions (si présentes)</text>\n"
            "<defs><clipPath id=\"cadre\"><rect width=\"1000\" height=\"1000\"/></clipPath></defs>\n"
            "<g id=\"monde\" transform=\"translate(60 165)\">\n"
            "<rect width=\"1000\" height=\"1000\" fill=\"white\"/>\n"
            "<g id=\"partitions\" fill=\"none\" stroke=\"#94a3b8\" stroke-width=\"0.8\">\n",
            collisions, etapes, nom_methode(index->methode), nom_methode(index->methode), graine,
            repartition == REPARTITION_AMAS ? "amas" : "uniforme",
            tailles == RAYONS_VARIABLES ? "variables" : "homogènes",
            index->nombre, collisions, concernes, etapes);
    if (index->methode == METHODE_GRILLE) {
        for (size_t i = 1; i < index->grille.cote; i++) {
            double position = i * index->grille.taille_cellule;
            fprintf(fichier, "<path d=\"M %.6f 0 V 1000 M 0 %.6f H 1000\"/>\n", position, position);
        }
    } else if (index->methode == METHODE_QUADTREE) {
        dessiner_noeud(fichier, index->arbre.racine);
    }
    fprintf(fichier, "</g>\n<g id=\"objets\" clip-path=\"url(#cadre)\">\n");
    for (size_t i = 0; i < index->nombre; i++) {
        const Objet *objet = &index->objets[i];
        const char *couleur = marques[i] ? "#dc2626" : "#2563eb";
        fprintf(fichier,
                "<circle data-id=\"%zu\" data-collision=\"%s\" cx=\"%.6f\" cy=\"%.6f\" r=\"%.6f\" "
                "fill=\"%s\" fill-opacity=\"0.30\" stroke=\"%s\" stroke-width=\"1.3\">"
                "<title>Objet %zu, rayon %.2f, %s</title></circle>\n",
                objet->id, marques[i] ? "true" : "false", objet->x, objet->y, objet->rayon,
                couleur, couleur, objet->id, objet->rayon, marques[i] ? "en collision" : "sans collision");
    }
    fprintf(fichier,
            "</g><rect width=\"1000\" height=\"1000\" fill=\"none\" stroke=\"#334155\" stroke-width=\"2\"/>\n"
            "</g>\n<text x=\"60\" y=\"1197\" font-size=\"16\" fill=\"#475569\">"
            "Monde 1000 × 1000. Origine en haut à gauche, x vers la droite, y vers le bas.</text>\n"
            "<text x=\"60\" y=\"1223\" font-size=\"15\" fill=\"#475569\">"
            "Un contact compte comme une collision. Survoler un cercle pour voir son identifiant.</text>\n</svg>\n");
    free(marques);
    int succes = !ferror(fichier);
    if (fclose(fichier) != 0) {
        succes = 0;
    }
    return succes;
}
