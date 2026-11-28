# Partitionnement spatial en C

Projet d'algorithmique sur la recherche d'objets proches et la détection de collisions dans un monde 2D. Les étapes 1 à 5 sont implémentées : scènes reproductibles, méthode naïve, grille uniforme, quadtree, mouvements et mesures de performance.

## Compilation

Il faut disposer d'un compilateur compatible C11, comme GCC ou Clang.

Sur macOS et Linux, depuis le dossier du projet :

```sh
make
./build/scene
```

Pour supprimer le programme compilé : `make clean`.

Sur Windows, dans un terminal où GCC est installé et accessible, par exemple avec MinGW-w64 :

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -Iinclude src/main.c src/scene.c src/recherche.c src/naif.c src/grille.c src/quadtree.c src/index_spatial.c src/benchmark.c -o scene.exe -lm
./scene.exe
```

## Utilisation

```text
scene [nombre] [graine] [uniforme|amas] [homogene|variable] [naif|grille|quadtree] [requete]
```

Les paramètres sont facultatifs et se renseignent dans l'ordre. Par défaut, le programme génère 100 objets, avec la graine 42, une répartition uniforme et des rayons homogènes. La méthode de recherche par défaut reste `naif`, les commandes des étapes précédentes fonctionnent toujours.

```sh
./build/scene 5
./build/scene 1000 42 amas variable
./build/scene 20000 123 uniforme homogene
```

Le nombre d'objets doit être compris entre 1 et 1 000 000. La graine est un entier entre 0 et 4 294 967 295. Une même graine et les mêmes paramètres produisent la même scène.

Le monde mesure 1 000 × 1 000 unités. Chaque objet est un cercle identifié par un numéro, avec une position, un rayon et une vitesse. Les rayons homogènes valent 5 unités, les rayons variables sont compris entre 2 et 15 unités. Les amas sont répartis autour de quatre centres fixes. Les requêtes habituelles portent sur la scène initiale. Les commandes `simulation` et `benchmark` permettent aussi de déplacer les objets.

## Recherches naïves (étape 2)

Pour effectuer une recherche, fournir les quatre paramètres de scène puis l'une des commandes ci-dessous. Sans commande de recherche, le programme génère seulement la scène, comme à l'étape 1. `./build/scene --help` rappelle la syntaxe.

Les coordonnées des requêtes du terminal doivent appartenir à l'intervalle [0, 1000]. Utiliser un point pour les décimales, par exemple `250.5`.

### Objets qui intersectent un rectangle

```sh
./build/scene 1000 42 amas variable rectangle 150 150 350 350
```

Les quatre coordonnées sont `x_min y_min x_max y_max`, avec les minima inférieurs ou égaux aux maxima. Chaque cercle est testé contre le rectangle. Un objet est trouvé dès qu'une partie du cercle touche ou traverse la zone, même si son centre est à l'extérieur. Un simple contact avec un côté ou un coin compte aussi. Un rectangle réduit à un point ou à une ligne est accepté.

Le programme affiche le nombre total d'objets trouvés et les identifiants des dix premiers au maximum.

### Les k objets les plus proches

```sh
./build/scene 1000 42 amas variable proches 250 250 3
```

Les paramètres sont `x y k`. Ici, on recherche les trois centres d'objets les plus proches du point (250, 250). Les rayons ne sont pas utilisés pour cette distance.

L'algorithme parcourt les objets et garde une liste triée des k meilleurs candidats. Les résultats sont classés par distance croissante. En cas d'égalité, le plus petit identifiant est placé en premier. Les comparaisons utilisent les distances au carré pour éviter de calculer une racine carrée à chaque test. La distance affichée utilise la racine carrée.

Si k dépasse le nombre d'objets, tous les objets sont renvoyés. Si k vaut 0, le résultat est vide. La console affiche dix voisins au maximum, mais la fonction calcule bien tous les voisins demandés.

### Toutes les paires en collision

```sh
./build/scene 1000 42 amas variable collisions
```

Deux cercles sont en collision si la distance entre leurs centres est inférieure ou égale à la somme de leurs rayons. L'algorithme teste chaque paire une seule fois. Il ne compare jamais un objet à lui-même.

Toutes les paires sont examinées et toutes les collisions sont comptées, mais la console ne conserve et n'affiche que les dix premières paires. Cela évite de réserver un immense tableau lorsqu'il y a beaucoup de collisions. La fonction C permet aussi de récupérer toutes les paires en fournissant un tableau de capacité suffisante, comme dans les tests.

Cette recherche peut devenir longue pour les grandes scènes : 20 000 objets nécessitent 199 990 000 tests de paires. C'est précisément ce coût que les futures structures spatiales chercheront à réduire.

### Complexités de cette implémentation

| Opération | Temps dans le pire cas | Mémoire des résultats |
| --- | --- | --- |
| Recherche dans un rectangle | O(n) | Tableau réservé de n identifiants |
| k plus proches, avec k ramené à min(k, n) | O(n × k) pour k > 0 | O(k) |
| Détection de toutes les collisions | O(n²) | O(1) pour l'aperçu de dix paires, O(p) pour stocker les p collisions |

La méthode naïve ne construit aucun index spatial. Elle parcourt directement le tableau des objets et servira de référence pour vérifier les réponses de la grille et du quadtree.

## Grille uniforme (étape 3)

Ajouter `grille` juste avant la requête pour utiliser cette méthode :

```sh
./build/scene 5 42 uniforme homogene grille rectangle 0 0 1000 1000
./build/scene 1000 42 amas variable grille proches 250 250 3
./build/scene 1000 42 amas variable grille collisions
```

Pour comparer les méthodes sur exactement la même scène :

```sh
./build/scene 1000 42 amas variable naif collisions
./build/scene 1000 42 amas variable grille collisions
```

Le total doit être identique. L'ordre des objets d'un rectangle et celui des paires peuvent différer, car la grille parcourt les objets par cellule. Les aperçus de dix résultats peuvent donc aussi différer. Les voisins sont toujours triés par distance puis par identifiant.

### Principe

Le monde est découpé en 20 × 20 cellules de 50 unités de côté. Un objet est rangé une seule fois, dans la cellule contenant son centre. Deux tableaux permettent de retrouver le premier objet d'une cellule, puis les suivants. Ils contiennent des indices dans le tableau d'objets, pas les identifiants des objets.

- **Rectangle** : visiter les cellules couvertes par le rectangle agrandi du rayon maximal, puis vérifier précisément chaque cercle candidat. L'agrandissement évite de manquer un cercle dont le centre est à l'extérieur de la zone.
- **Voisins** : examiner d'abord la cellule du point demandé, puis parcourir les autres cellules. Quand k voisins sont connus, ignorer les objets des cellules dont la distance minimale au point dépasse celle du dernier voisin retenu. Une égalité reste examinée pour départager les identifiants. Cette version simple parcourt encore les cellules, mais peut éviter de nombreux calculs de distance aux objets.
- **Collisions** : pour chaque objet, visiter les cellules à portée de son rayon plus le rayon maximal. Tester précisément les candidats en conservant uniquement les paires d'indices `j > i`, ce qui évite les doublons. Les grands cercles peuvent nécessiter une recherche au-delà des cellules immédiatement voisines.

La taille des cellules est fixée par `TAILLE_CELLULE_DEFAUT` dans `include/grille.h`. L'interface C permet aussi de fournir une autre taille entre 1 et 1000. Les tests couvrent plusieurs tailles, dont une qui ne divise pas exactement la largeur du monde. Il n'y a pas de paramètre supplémentaire à saisir dans le terminal pour l'instant.

### Coûts et limites

Avec n objets et C cellules, construire la grille coûte O(n + C) en temps et en mémoire supplémentaire. La grille conserve une référence au tableau des objets, sans le recopier. Si les positions ou les rayons changent, il faut la reconstruire avant de faire des recherches.

| Opération | Coût de cette implémentation |
| --- | --- |
| Rectangle | O(v + m), où v est le nombre de cellules visitées et m le nombre d'objets candidats |
| k voisins, avec k ramené à min(k, n) et k > 0 | O(C + m × k), avec m objets réellement examinés |
| Collisions | Somme des cellules et candidats parcourus pour chaque objet, jusqu'à O(n × C + n²) dans le pire cas |

Les résultats utilisent les mêmes capacités de stockage que la méthode naïve. La grille est intéressante lorsque les objets sont répartis dans plusieurs cellules et que les recherches restent locales. Beaucoup d'objets dans une même cellule, ou un très grand rayon maximal, peuvent réduire son intérêt. Avec des cellules très petites, le coût de parcours des cellules augmente également. Le mode de mesure est décrit à l'étape 5 ci-dessous.

## Quadtree (étape 4)

Choisir `quadtree` au même emplacement que `naif` ou `grille` :

```sh
./build/scene 5 42 uniforme homogene quadtree rectangle 0 0 1000 1000
./build/scene 1000 42 amas variable quadtree proches 250 250 3
./build/scene 1000 42 amas variable quadtree collisions
```

Le programme affiche aussi le nombre de nœuds construits, le seuil de subdivision et la profondeur maximale autorisée. Avec seulement cinq objets et le seuil par défaut de huit, l'arbre reste une seule zone. Pour voir une structure divisée, essayer au moins quelques centaines d'objets :

```sh
./build/scene 1000 42 amas variable quadtree
```

Cette commande décrit la structure dans le terminal. Le dessin des zones reste prévu à l'étape 6.

### Principe

La racine représente tout le monde. Une zone contenant plus de huit centres d'objets est divisée en quatre zones égales. Chaque enfant est ensuite divisé selon la même règle, jusqu'à une profondeur maximale de huit, la racine étant au niveau zéro.

Une zone sans enfants s'appelle une **feuille**. Chaque objet est rangé dans une seule feuille selon son centre. Sur une séparation, on choisit la moitié aux coordonnées supérieures. Le cercle peut déborder de sa feuille, donc les recherches doivent aussi tenir compte des rayons.

La limite de profondeur empêche des divisions sans fin lorsque plusieurs objets ont exactement la même position. Une feuille arrivée à cette limite peut contenir plus de huit objets.

- **Rectangle** : agrandir la zone demandée du rayon maximal, puis descendre seulement dans les nœuds qui touchent cette zone agrandie. Dans les feuilles retenues, tester chaque cercle contre le rectangle original.
- **Voisins** : visiter d'abord le quadrant du point demandé. Dès que k voisins sont connus, ignorer les sous-arbres trop éloignés pour améliorer le résultat. Une distance égale reste examinée pour départager les identifiants.
- **Collisions** : pour chaque objet, parcourir les nœuds à portée de son rayon plus le rayon maximal. Effectuer le test exact dans les feuilles et conserver uniquement les paires d'indices `j > i`.

Les trois méthodes utilisent les mêmes règles géométriques. Les objets trouvés et les paires détectées doivent être identiques, même si leur ordre de parcours et les aperçus diffèrent. Les voisins gardent le même ordre par distance puis identifiant.

Le seuil et la profondeur par défaut sont définis dans `include/quadtree.h`. L'interface C permet de les choisir à la construction, avec un seuil d'au moins un objet et une profondeur entre 0 et 16. Une profondeur de zéro désactive les subdivisions. Comme la grille, l'arbre emprunte le tableau d'objets et doit être reconstruit après un changement de positions ou de rayons.

### Coûts et limites

On note n le nombre d'objets, T le nombre de nœuds, D la profondeur maximale, v le nombre de nœuds visités et m le nombre d'objets candidats examinés.

| Opération | Coût de cette implémentation |
| --- | --- |
| Construction | O(n × (D + 1) + T) dans le pire cas, chaque centre étant redistribué au plus D fois |
| Rectangle | O(v + m), jusqu'à O(T + n) |
| k voisins, avec k ramené à min(k, n) et k > 0 | O(v + m × k), jusqu'à O(T + n × k) |
| Collisions | Somme des nœuds et candidats parcourus pour chaque objet, jusqu'à O(n × T + n²) |
| Mémoire supplémentaire de l'index | O(n + T), plus O(D + 1) pour les appels récursifs |

L'arbre adapte la taille des zones à la répartition des objets. Une grande zone peu remplie peut rester entière, alors qu'une zone dense est subdivisée. Cela peut réduire le nombre de candidats pour les recherches locales, mais ne garantit pas un gain dans toutes les scènes. Les objets superposés, les grands rayons et les requêtes couvrant presque tout le monde limitent l'intérêt du découpage. Les résultats utilisent les mêmes capacités de stockage que les autres méthodes.

## Mouvements et mesures (étape 5)

### Lancer une simulation

```sh
./build/scene 1000 42 amas variable grille simulation 10
./build/scene 1000 42 amas variable quadtree simulation 10
```

Ces commandes effectuent dix pas de temps. À chaque pas, le programme déplace les objets selon leurs vitesses, reconstruit l'index choisi puis compte les collisions. Il affiche la position du premier objet et le total des collisions. Remplacer la méthode par `naif` permet de comparer les résultats sur exactement les mêmes déplacements.

Les cercles rebondissent sur les limites du monde en conservant la valeur absolue de leur vitesse. Le rayon est pris en compte pour garder le cercle entier à l'intérieur. Les collisions entre objets sont détectées mais ne modifient pas leur trajectoire. Un pas correspond à une unité de temps simulée, sans attente réelle ni animation.

Déplacer les n objets coûte O(n) pour les vitesses générées et le pas de temps utilisé. La mise à jour se fait par reconstruction complète : O(n + C) pour la grille et O(n × (D + 1) + T) pour le quadtree. La méthode naïve lit directement les nouvelles positions et n'a aucun index à mettre à jour.

### Mesurer et exporter en CSV

```sh
# Essai rapide
./build/scene benchmark rapide mesures_rapides.csv

# Campagne complète
./build/scene benchmark complet mesures_completes.csv
```

Le nom de fichier doit être nouveau et son dossier doit déjà exister. Les campagnes précédentes ne sont pas écrasées. Sans paramètres, `./build/scene benchmark` choisit le profil rapide et crée `mesures.csv`.

| Paramètre | Rapide | Complet |
| --- | --- | --- |
| Nombre d'objets | 100 et 1 000 | 100, 1 000, 5 000 et 20 000 |
| Répartition | Uniforme et amas | Uniforme et amas |
| Rayons | Homogènes et variables | Homogènes et variables |
| Scènes | Statiques et dynamiques | Statiques et dynamiques |
| Répétitions par combinaison | 1, graine 42 | 3, graines 42, 43 et 44 |
| Pas par scène dynamique | 3 | 10 |
| Méthodes | Naïf, grille et quadtree | Naïf, grille et quadtree |
| Lignes de résultats | 48 | 288 |

### Protocole de mesure

- Les trois méthodes reçoivent les mêmes scènes, graines, déplacements et requêtes. Leur ordre d'exécution tourne entre les répétitions.
- La construction initiale est mesurée vingt fois sur la scène de départ, puis moyennée. La destruction après chaque essai est exclue de ce temps.
- Une scène statique est interrogée sans déplacement. Une scène dynamique avance d'un pas, reconstruit son index, puis exécute les requêtes, à chaque étape.
- Les recherches utilisent seize rectangles de 200 × 200 unités et seize points répartis régulièrement dans le monde. Chaque recherche de voisins demande k = 5. Une recherche de collisions examine toute la scène et compte les paires sans les stocker.
- Pour les requêtes, des lots sont répétés pendant au moins 5 ms avec `clock()` de la bibliothèque standard C. Le temps est divisé par le nombre d'appels. En dynamique, les moyennes de chaque étape sont ensuite moyennées avec le même poids.
- La génération des scènes, les allocations des buffers de résultats, les affichages et l'écriture du CSV sont hors chronométrage. Le temps d'une requête inclut l'appel de l'interface commune et une petite consommation de ses résultats pour empêcher leur suppression par le compilateur.

Les valeurs sont exprimées en **microsecondes**, avec 1 000 µs = 1 ms. Sur le Mac utilisé pour les essais, `clock()` mesure le temps CPU du processus. Sa précision dépend de la plateforme. La construction et les mises à jour très courtes peuvent être affectées par sa résolution et le coût du chronométrage. Un zéro peut donc signifier « trop court pour être distingué ». Pour le naïf, construction et mise à jour sont explicitement à zéro puisqu'il n'y a aucun index.

### Lire les colonnes du CSV

| Colonnes | Signification |
| --- | --- |
| `profil`, `n`, `repartition`, `tailles`, `scene`, `repetition`, `graine`, `methode` | Conditions de l'essai |
| `etapes`, `constructions`, `k`, `requetes_distinctes` | Paramètres du protocole |
| `construction_us` | Construction initiale moyenne, hors destruction finale |
| `rectangle_us`, `voisins_us`, `collisions_us` | Temps moyen d'un appel de chaque type |
| `deplacement_us` | Temps moyen pour déplacer toute la scène d'un pas |
| `mise_a_jour_us` | Reconstruction moyenne après un pas, incluant la libération de l'ancien index |
| `memoire_objets_octets` | Taille du tableau d'objets, commune aux méthodes |
| `memoire_index_octets` | Mémoire additionnelle de l'index, maximum des états stables observés |
| `memoire_resultats_octets` | Tableau des identifiants pour les rectangles et buffer de cinq voisins |
| `appels_rectangle`, `appels_voisins`, `appels_collisions` | Nombre réel d'appels chronométrés, tous les pas réunis |
| `collisions_fin` | Nombre de paires en collision au dernier état de la scène |
| `clock_ticks_par_seconde` | Valeur de `CLOCKS_PER_SEC` sur la plateforme |

La mémoire est comptée avec `sizeof` et le nombre de tableaux/nœuds effectivement alloués. Elle inclut la structure `Grille` ou `Quadtree` choisie, mais exclut l'enveloppe commune `IndexSpatial`, les surcoûts de l'allocateur, la pile et le reste du programme. Ce n'est pas une mesure de la RAM totale du processus. Le pic temporaire où l'ancien et le nouvel index coexistent pendant la reconstruction n'est pas compté. La méthode naïve a zéro octet d'index supplémentaire, mais conserve le même tableau d'objets.

La campagne compare hors chronométrage trois indicateurs du dernier état : la somme des nombres d'objets trouvés dans les rectangles, la somme des identifiants des voisins augmentés de un, et le total des collisions. Ces contrôles simples ne prouvent pas l'égalité des listes. Ils complètent les tests C, qui comparent les listes complètes après des déplacements. Les temps varieront d'une exécution et d'une machine à l'autre. Pour la comparaison finale, utiliser les trois répétitions du profil complet et tenir compte du coût de mise à jour en scène dynamique.

### Première campagne exécutée

Le fichier [mesures_complet_20261128.csv](resultats/mesures_complet_20261128.csv) contient les 288 lignes mesurées le 28 novembre 2026 sur un Mac ARM64, avec Apple Clang 17 et les options `-std=c11 -Wall -Wextra -Wpedantic -O2`. Les mesures ont été prises sur le programme normal, sans instrumentation de test. Les commandes de compilation Windows sont documentées mais n'ont pas été testées sur cette machine.

Extrait : médianes des trois répétitions pour 20 000 objets statiques, uniformément répartis, avec des rayons homogènes. Les temps des requêtes sont en microsecondes, sauf les collisions qui sont en millisecondes.

| Méthode | Rectangle (µs) | 5 voisins (µs) | Collisions (ms) | Index (octets) |
| --- | --- | --- | --- | --- |
| Naïf | 62,89 | 48,69 | 132,83 | 0 |
| Grille | 4,19 | 0,68 | 4,58 | 163 256 |
| Quadtree | 2,16 | 0,25 | 5,58 | 675 984 |

Le tableau des objets occupe 960 000 octets pour les trois méthodes, en plus de l'index. Dans cette même configuration statique, la construction médiane coûte environ 36 µs pour la grille et 291 µs pour le quadtree. Dans la configuration dynamique correspondante, la mise à jour médiane coûte environ 39 µs et 345 µs par pas. Cet extrait montre le compromis entre coût de préparation, mémoire et requêtes. Il ne suffit pas à désigner un gagnant pour toutes les scènes. L'étape 6 exploitera l'ensemble des résultats pour les conclusions de l'oral.

## Tester le programme

Sur macOS et Linux :

```sh
make test
```

Les tests utilisent de petites scènes dont les réponses sont connues à l'avance. Ils vérifient les contacts avec les côtés et les coins, les rayons variables, les distances égales, les scènes vides, un seul objet, k nul ou supérieur au nombre d'objets, ainsi que l'absence de paires en double et le comptage au-delà de la capacité de l'aperçu.

Les tests de la grille comparent les listes complètes avec la méthode naïve, et pas seulement leurs totaux. Ils couvrent les frontières des cellules et du monde, les objets superposés, les grands rayons, la reconstruction de l'index et 64 configurations générées combinant graines, répartitions, rayons et tailles de cellule.

Les tests du quadtree comparent les résultats complets des trois méthodes sur 64 configurations générées, avec différents seuils et profondeurs. Ils vérifient aussi le découpage des zones, la présence de chaque objet dans une seule feuille, les contacts sur les séparations, les grandes tailles, les positions identiques, les scènes vides et le respect de la profondeur maximale.

Les tests des mouvements vérifient les rebonds, les contacts exacts avec les bords et la conservation des vitesses. Les résultats complets des trois méthodes sont comparés après 320 pas et reconstructions, avec des répartitions et rayons différents. Le comptage mémoire est également vérifié sur de petits index connus.

Sous Windows avec GCC :

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -Iinclude tests/test_naif.c src/naif.c src/recherche.c -o test_naif.exe -lm
./test_naif.exe
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -Iinclude tests/test_grille.c src/scene.c src/recherche.c src/naif.c src/grille.c -o test_grille.exe -lm
./test_grille.exe
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -Iinclude tests/test_quadtree.c src/scene.c src/recherche.c src/naif.c src/grille.c src/quadtree.c -o test_quadtree.exe -lm
./test_quadtree.exe
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -Iinclude tests/test_mouvements.c src/scene.c src/recherche.c src/naif.c src/grille.c src/quadtree.c src/index_spatial.c -o test_mouvements.exe -lm
./test_mouvements.exe
```

Pour un premier essai facile à vérifier, ce rectangle couvre tout le monde et doit trouver les cinq objets :

```sh
./build/scene 5 42 uniforme homogene rectangle 0 0 1000 1000
```

## Organisation

- `include/scene.h` : types et déclaration de la génération de scène
- `src/scene.c` : génération, déplacements et rebonds des objets
- `include/recherche.h` et `src/recherche.c` : types de résultats, calculs géométriques et insertion des voisins, communs aux méthodes
- `include/naif.h` et `src/naif.c` : recherches et collisions par force brute
- `include/grille.h` et `src/grille.c` : construction, recherches et libération de la grille
- `include/quadtree.h` et `src/quadtree.c` : construction récursive, recherches et libération du quadtree
- `include/index_spatial.h` et `src/index_spatial.c` : interface commune des trois méthodes et comptage mémoire
- `include/benchmark.h` et `src/benchmark.c` : protocole de mesure et export CSV
- `src/main.c` : lecture des paramètres, lancement des requêtes et affichage
- `tests/test_naif.c` : tests sur des scènes connues
- `tests/test_grille.c` : tests de la grille et comparaison avec le naïf
- `tests/test_quadtree.c` : tests de l'arbre et comparaison des trois méthodes
- `tests/test_mouvements.c` : rebonds, reconstruction et comparaison sur des scènes mobiles
- `resultats/` : mesures CSV réellement exécutées

L'étape 6 ajoutera une visualisation SVG, l'analyse finale des résultats et la préparation de l'oral. Pour le moment, le rendu reste uniquement textuel.
