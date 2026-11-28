#ifndef SVG_H
#define SVG_H

#include "index_spatial.h"

/* Exporte les objets, les partitions et tous les objets en collision.
 * L'index doit être construit et à jour. Les identifiants sont uniques.
 * Le fichier ne doit pas exister. Renvoie 1 en cas de succès, 0 sinon.
 * Les paramètres de génération servent à documenter l'image. */
int exporter_svg(const IndexSpatial *index, const char *chemin, uint32_t graine,
                  Repartition repartition, Tailles tailles, size_t etapes);

#endif
