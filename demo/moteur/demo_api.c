/* Pont entre la page de démonstration et le code C du projet.
 *
 * Ce fichier n'est utilisé que par la démonstration interactive. Il appelle
 * les fonctions du projet sans les modifier : generer_scene, deplacer_scene,
 * construire_index, collisions_index, rectangle_index, voisins_index et
 * memoire_index.
 *
 * Pour compter les tests géométriques exacts, recherche.c est compilé avec
 * ses deux tests renommés (option -D de construire_demo.sh). Les fonctions
 * ci-dessous portent les noms d'origine, incrémentent un compteur, puis
 * appellent le vrai test du projet. Le code source du projet est inchangé. */

#include "index_spatial.h"

#define EXPORT(nom) __attribute__((export_name(nom)))

#define MAX_OBJETS 20000
#define MAX_PAIRES 600000
#define MAX_FEUILLES 120000
#define MAX_VOISINS 64

static Objet objets[MAX_OBJETS];
static size_t nombre_objets = 0;
static IndexSpatial index_courant;

static PaireCollision paires[MAX_PAIRES];
static size_t paires_stockees = 0;
static size_t ids_rectangle[MAX_OBJETS];
static Voisin voisins[MAX_VOISINS];
static double voisins_plats[2 * MAX_VOISINS];
static double positions[3 * MAX_OBJETS];
static double feuilles[5 * MAX_FEUILLES];

static uint64_t tests_collision = 0;
static uint64_t tests_rectangle = 0;

/* ---- Compteurs autour des tests exacts du projet ---- */

int projet_cercles_en_collision(const Objet *a, const Objet *b);
int projet_cercle_intersecte_rectangle(const Objet *objet, Rectangle zone);

int cercles_en_collision(const Objet *a, const Objet *b)
{
    tests_collision++;
    return projet_cercles_en_collision(a, b);
}

int cercle_intersecte_rectangle(const Objet *objet, Rectangle zone)
{
    tests_rectangle++;
    return projet_cercle_intersecte_rectangle(objet, zone);
}

/* ---- Scène ---- */

EXPORT("demo_generer")
int demo_generer(int nombre, int graine, int amas, int variables)
{
    liberer_index(&index_courant);
    if (nombre < 0) {
        nombre = 0;
    }
    if (nombre > MAX_OBJETS) {
        nombre = MAX_OBJETS;
    }
    nombre_objets = (size_t)nombre;
    generer_scene(objets, nombre_objets, (uint32_t)graine,
                  amas ? REPARTITION_AMAS : REPARTITION_UNIFORME,
                  variables ? RAYONS_VARIABLES : RAYONS_HOMOGENES);
    paires_stockees = 0;
    return nombre;
}

EXPORT("demo_deplacer")
void demo_deplacer(double duree)
{
    deplacer_scene(objets, nombre_objets, duree);
}

EXPORT("demo_placer")
void demo_placer(int i, double x, double y)
{
    if (i < 0 || (size_t)i >= nombre_objets) {
        return;
    }
    double r = objets[i].rayon;
    if (x < r) x = r;
    if (y < r) y = r;
    if (x > TAILLE_MONDE - r) x = TAILLE_MONDE - r;
    if (y > TAILLE_MONDE - r) y = TAILLE_MONDE - r;
    objets[i].x = x;
    objets[i].y = y;
}

EXPORT("demo_positions")
double *demo_positions(void)
{
    for (size_t i = 0; i < nombre_objets; i++) {
        positions[3 * i] = objets[i].x;
        positions[3 * i + 1] = objets[i].y;
        positions[3 * i + 2] = objets[i].rayon;
    }
    return positions;
}

EXPORT("demo_vitesse_x")
double demo_vitesse_x(int i) { return objets[i].vitesse_x; }

EXPORT("demo_vitesse_y")
double demo_vitesse_y(int i) { return objets[i].vitesse_y; }

/* ---- Index spatial du projet ---- */

EXPORT("demo_liberer")
void demo_liberer(void)
{
    liberer_index(&index_courant);
}

EXPORT("demo_construire")
int demo_construire(int methode)
{
    return construire_index(&index_courant, (Methode)methode, objets, nombre_objets);
}

EXPORT("demo_memoire")
double demo_memoire(void)
{
    return (double)memoire_index(&index_courant);
}

EXPORT("demo_noeuds")
double demo_noeuds(void)
{
    return (double)index_courant.arbre.nombre_noeuds;
}

EXPORT("demo_cote_grille")
double demo_cote_grille(void)
{
    return (double)index_courant.grille.cote;
}

EXPORT("demo_taille_cellule")
double demo_taille_cellule(void)
{
    return index_courant.grille.taille_cellule;
}

EXPORT("demo_seuil_quadtree")
int demo_seuil_quadtree(void) { return QUADTREE_CAPACITE_DEFAUT; }

EXPORT("demo_profondeur_quadtree")
int demo_profondeur_quadtree(void) { return QUADTREE_PROFONDEUR_DEFAUT; }

static size_t nombre_feuilles;

static void collecter_feuilles(const NoeudQuadtree *noeud, int profondeur)
{
    if (noeud == NULL) {
        return;
    }
    if (noeud->enfants[0] == NULL) {
        if (nombre_feuilles < MAX_FEUILLES) {
            double *f = &feuilles[5 * nombre_feuilles++];
            f[0] = noeud->zone.x_min;
            f[1] = noeud->zone.y_min;
            f[2] = noeud->zone.x_max;
            f[3] = noeud->zone.y_max;
            f[4] = profondeur;
        }
        return;
    }
    for (int q = 0; q < 4; q++) {
        collecter_feuilles(noeud->enfants[q], profondeur + 1);
    }
}

EXPORT("demo_feuilles")
int demo_feuilles(void)
{
    nombre_feuilles = 0;
    collecter_feuilles(index_courant.arbre.racine, 0);
    return (int)nombre_feuilles;
}

EXPORT("demo_ptr_feuilles")
double *demo_ptr_feuilles(void) { return feuilles; }

/* ---- Requêtes ---- */

EXPORT("demo_collisions")
double demo_collisions(void)
{
    tests_collision = 0;
    uint64_t total = collisions_index(&index_courant, paires, MAX_PAIRES);
    paires_stockees = total < MAX_PAIRES ? (size_t)total : MAX_PAIRES;
    return (double)total;
}

EXPORT("demo_tests_collision")
double demo_tests_collision(void) { return (double)tests_collision; }

EXPORT("demo_paires_stockees")
int demo_paires_stockees(void) { return (int)paires_stockees; }

EXPORT("demo_ptr_paires")
PaireCollision *demo_ptr_paires(void) { return paires; }

EXPORT("demo_rectangle")
int demo_rectangle(double x_min, double y_min, double x_max, double y_max)
{
    Rectangle zone = { x_min, y_min, x_max, y_max };
    tests_rectangle = 0;
    return (int)rectangle_index(&index_courant, zone, ids_rectangle);
}

EXPORT("demo_tests_rectangle")
double demo_tests_rectangle(void) { return (double)tests_rectangle; }

EXPORT("demo_ptr_rectangle")
size_t *demo_ptr_rectangle(void) { return ids_rectangle; }

EXPORT("demo_voisins")
int demo_voisins(double x, double y, int k)
{
    if (k < 0) k = 0;
    if (k > MAX_VOISINS) k = MAX_VOISINS;
    size_t trouves = voisins_index(&index_courant, x, y, (size_t)k, voisins);
    for (size_t i = 0; i < trouves; i++) {
        voisins_plats[2 * i] = (double)voisins[i].id;
        voisins_plats[2 * i + 1] = voisins[i].distance_carree;
    }
    return (int)trouves;
}

EXPORT("demo_ptr_voisins")
double *demo_ptr_voisins(void) { return voisins_plats; }
