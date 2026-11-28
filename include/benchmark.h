#ifndef BENCHMARK_H
#define BENCHMARK_H

/* Crée un nouveau CSV. Renvoie 1 si toutes les mesures sont écrites, 0 sinon.
 * complet = 0 : essai rapide, complet = 1 : campagne jusqu'à 20 000 objets. */
int lancer_benchmark(const char *chemin, int complet);

#endif
