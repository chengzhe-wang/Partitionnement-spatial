# Partitionnement spatial en C

Projet d'algorithmique sur la recherche d'objets proches et la détection de collisions dans un monde 2D. Les six étapes sont implémentées : scènes reproductibles, méthode naïve, grille uniforme, quadtree, mouvements, mesures de performance, export SVG et analyse des résultats.

Une [démonstration interactive](demo/demo_interactive.html) permet aussi d'explorer ces trois méthodes dans un navigateur. Les calculs utilisent les mêmes sources C, compilées en WebAssembly. Le fichier HTML fourni fonctionne hors ligne, sans compilation ni serveur.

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
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -Iinclude src/main.c src/scene.c src/recherche.c src/naif.c src/grille.c src/quadtree.c src/index_spatial.c src/benchmark.c src/svg.c -o scene.exe -lm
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

Cette commande décrit la structure dans le terminal. La commande `svg`, décrite à l'étape 6, dessine les zones dans une image.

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

Les cercles rebondissent sur les limites du monde en conservant la valeur absolue de leur vitesse. Le rayon est pris en compte pour garder le cercle entier à l'intérieur. Les collisions entre objets sont détectées mais ne modifient pas leur trajectoire. Dans le terminal, un pas correspond à une unité de temps simulée, sans attente réelle ni animation. La démonstration interactive décrite ci-dessous affiche les déplacements dans le navigateur.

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

Le tableau des objets occupe 960 000 octets pour les trois méthodes, en plus de l'index. Dans cette même configuration statique, la construction médiane coûte environ 36 µs pour la grille et 291 µs pour le quadtree. Dans la configuration dynamique correspondante, la mise à jour médiane coûte environ 39 µs et 345 µs par pas. Cet extrait montre le compromis entre coût de préparation, mémoire et requêtes. Il ne suffit pas à désigner un gagnant pour toutes les scènes. L'analyse des deux campagnes figure ci-dessous.

## Visualisation SVG (étape 6)

Le programme génère une image ouvrable dans un navigateur, sans bibliothèque graphique à installer :

```sh
./build/scene 400 42 amas variable quadtree svg ma_scene.svg

# Image du même monde après quarante pas de déplacement
./build/scene 400 42 amas variable quadtree svg ma_scene_apres_40_pas.svg 40
```

Sur Mac, `open ma_scene.svg` ouvre l'image. Sur les autres systèmes, ouvrir le fichier avec un navigateur. Remplacer `quadtree` par `grille` ou `naif` permet de comparer les partitions sur les mêmes objets. Le fichier de destination doit être nouveau et son dossier doit exister. Le nombre de pas est facultatif, entre 0 et 1 000, avec 0 par défaut.

- Les cercles bleus n'ont aucune collision. Les cercles rouges participent à au moins une collision, y compris un simple contact.
- Le compteur indique toutes les paires détectées. L'affichage des collisions n'est pas limité aux dix premières paires du terminal.
- Les traits gris représentent les cellules de la grille ou les feuilles du quadtree. La méthode naïve n'a pas de partitions.
- Le titre rappelle la méthode, la graine, la répartition, les rayons et le nombre de pas. Survoler un cercle affiche son identifiant.

Entre 200 et 500 objets donnent une image facile à lire. L'export produit un instantané fixe. Après plusieurs pas, les structures sont reconstruites avant de dessiner l'état final.

Les exemples fournis utilisent 400 objets et la graine 42 :

| Image | Ce qu'elle montre |
| --- | --- |
| [Amas, méthode naïve](visualisations/amas_naif.svg) | Les objets et leurs collisions |
| [Amas, grille](visualisations/amas_grille.svg) | Le découpage régulier en cellules |
| [Amas, quadtree](visualisations/amas_quadtree.svg) | Des zones plus petites dans les régions denses |
| [Quadtree après 40 pas](visualisations/amas_quadtree_apres_40_pas.svg) | Le déplacement des objets et les nouvelles partitions |
| [Répartition uniforme, grille](visualisations/uniforme_grille.svg) | Une autre distribution avec les mêmes réglages |

![Exemple de quadtree et de collisions](visualisations/amas_quadtree.svg)

L'export réutilise les recherches par rectangle de l'index pour trouver les candidats, puis applique le test exact entre cercles. Il marque les objets avec un tableau de booléens au lieu de stocker toutes les paires. Une table triée relie les identifiants aux indices, même s'ils sont différents. La mémoire temporaire est donc O(n), et non O(nombre de paires). Le temps d'export inclut ces recherches et l'écriture du dessin. Il n'entre pas dans les mesures du benchmark.

## Démonstration interactive dans le navigateur

Ouvrir [demo/demo_interactive.html](demo/demo_interactive.html) avec un navigateur compatible WebAssembly. Le fichier contient déjà le moteur C compilé, donc il fonctionne sans connexion, sans serveur et sans installation supplémentaire. Sur GitHub, récupérer le fichier ou le dépôt pour l'ouvrir localement, la vue du code HTML n'exécute pas la démo.

Sur macOS, depuis le dossier du projet :

```sh
open demo/demo_interactive.html
```

Sous Windows ou Linux, ouvrir ce même fichier depuis l'explorateur de fichiers. La page démarre avec 400 objets en amas, de rayons variables, et la graine 42. Les objets s'animent jusqu'à un clic sur **Pause**.

### Manipulations disponibles

| Commande | Utilisation |
| --- | --- |
| Force brute, grille uniforme, quadtree | Changer la méthode en conservant la scène actuelle |
| Collisions | Cliquer sur un cercle pour afficher ses partenaires, ou le déplacer par glisser-déposer |
| Rectangle | Tracer une zone avec la souris pour trouver les cercles qui la touchent |
| Voisins | Cliquer pour placer le point de recherche et régler k de 1 à 20 |
| Pause / Reprendre | Arrêter ou reprendre les déplacements |
| Pas suivant | Mettre en pause et avancer d'un seul pas |
| Nouvelle scène | Régénérer la scène initiale avec les paramètres et la graine affichés |
| Scène de la soutenance | Revenir à 400 objets, graine 42, amas et rayons variables |
| Grande scène | Passer à 5 000 objets uniformes de rayon 5, graine 42 |
| Comparer sur cette scène | Mettre en pause et mesurer les trois méthodes sur le même état |

Le nombre d'objets peut varier de 10 à 10 000. On peut aussi changer la graine, la répartition, les rayons, la vitesse et l'affichage des partitions. Une nouvelle scène conserve le choix pause ou animation.

Les cercles rouges participent à des collisions entre objets. Les contours verts indiquent les résultats de la recherche par rectangle ou de voisins, indépendamment de la couleur du cercle. Les traits gris montrent les partitions. Il faut distinguer la recherche des objets qui touchent un rectangle de la détection des collisions entre les cercles.

### Exemple rapide pour la soutenance

1. Cliquer sur **Pause**, puis sur **Scène de la soutenance** pour revenir au pas zéro.
2. Choisir successivement les trois méthodes. Sur cet état, chacune trouve **441 paires en collision**. Observer le changement de partitions et de nombre de tests exacts.
3. Cliquer sur **Comparer sur cette scène**, puis essayer les onglets **Rectangle** et **Voisins**.
4. Utiliser **Pas suivant** ou déplacer un cercle pour montrer la mise à jour des résultats.

En mode collisions, la comparaison vérifie le **total des paires**, sans comparer leurs listes dans l'interface. Pour les rectangles, elle compare les listes triées d'identifiants. Pour les voisins, elle compare les identifiants et les distances au carré. Les tests automatisés décrits plus bas comparent aussi les listes complètes des paires avec le C natif. Une comparaison est effacée lorsque la scène ou la requête change.

### Interpréter les mesures de la page

- Les « tests exacts » comptent les appels aux tests cercle/cercle ou cercle/rectangle. Ils n'incluent pas le parcours des cellules et des nœuds. Les calculs de distance des voisins ne sont pas comptés.
- Les durées sont indicatives, mesurées avec l'horloge du navigateur. La préparation inclut la libération de l'ancien index. Les compteurs et le stockage des paires ajoutent aussi du travail. Ces durées ne remplacent pas le benchmark C ni l'analyse de `mesures_completes.csv`.
- Les index utilisent des adresses de 32 bits dans cette démo, contre 64 bits dans les campagnes fournies. Leur taille diffère donc. La mémoire affichée exclut notamment le moteur WebAssembly, les buffers d'affichage et le navigateur.
- Toutes les collisions sont comptées, mais seuls les **600 000 premières paires** sont stockées pour les couleurs et les liens. Si la limite est dépassée, la page le signale. Les partenaires sont partiels, et les cercles dont aucune paire n'est connue sont gris, avec un état inconnu.
- Le mouvement suit les images du navigateur. Ce n'est pas une simulation en temps réel à durée fixe ni une mesure de fréquence d'affichage du moteur C.

### Vérifier ou reconstruire la démo

Les tests optionnels demandent Node.js, en plus du compilateur C déjà utilisé pour le projet :

```sh
make test-demo
```

Ils lisent le moteur réellement embarqué dans la page et comparent les trois méthodes à la référence C native sur 19 scènes, y compris après déplacement. Ils vérifient les positions, les rectangles, les voisins et les listes complètes de collisions, ainsi que la limite d'aperçu et la réutilisation de la mémoire. Aucune installation npm ni compilation WebAssembly n'est nécessaire pour ces tests. `make test` reste consacré aux cinq suites C habituelles.

La reconstruction est utile uniquement après une modification des sources C ou du modèle HTML. Elle nécessite Python 3, Clang avec la cible `wasm32` et l'éditeur de liens `wasm-ld` de LLVM :

```sh
make demo
# Équivalent, utilisable depuis le dossier du projet :
sh demo/construire_demo.sh
```

Le Clang système du Mac utilisé pour les vérifications ne prend pas en charge cette cible. Si les outils LLVM sont installés ailleurs, fournir leurs chemins, par exemple :

```sh
CLANG="/chemin/llvm/bin/clang" WASM_LD="/chemin/llvm/bin/wasm-ld" sh demo/construire_demo.sh
```

Le script accepte les chemins contenant des espaces. Il compile dans `demo/moteur/build/`, qui est ignoré par Git, puis régénère `demo/demo_interactive.html`. Modifier `demo/moteur/page_modele.html` pour changer l'interface. Le HTML autonome et ses sources doivent être conservés ensemble dans le dépôt. La compilation du programme principal avec `make` ne dépend pas de ces outils WebAssembly.

La démo a été vérifiée hors ligne dans Chrome sur macOS, avec les trois modes, les déplacements manuels, les contrôles de pause, les comparaisons et un affichage étroit. Les autres navigateurs et systèmes n'ont pas été testés directement.

## Analyse des résultats

### Sources et méthode de lecture

Cette analyse utilise comme source principale [mesures_completes.csv](mesures_completes.csv), soit 288 lignes couvrant 32 conditions de scène, trois méthodes et trois graines. Pour une condition et une méthode données, on prend la **médiane des trois répétitions**, sans mélanger les tailles, les distributions ou les scènes statiques et dynamiques.

La campagne [mesures_complet_20261128.csv](resultats/mesures_complet_20261128.csv), présentée à l'étape 5, sert de comparaison indépendante. Ses mesures ne sont pas fusionnées avec celles de la campagne principale. Les deux fichiers ont les mêmes paramètres et les mêmes totaux de collisions pour chaque essai correspondant. La source principale a pour empreinte SHA-256 `b9b51ca4a285e9a09f2e2eadd54b1cfa9f7aed07f857b812a39ca7b3be2fac78`.

Les graphiques utilisent les médianes, avec le minimum et le maximum des trois graines pour montrer leur étendue. Ces étendues ne sont pas des intervalles de confiance. Les petites différences ne suffisent pas à établir une supériorité générale. Sur les deux campagnes, la méthode la plus rapide est la même dans 32 conditions sur 32 pour les voisins et les collisions, et dans 31 sur 32 pour les rectangles.

### Effet du nombre d'objets et comparaison avec la théorie

![Temps de détection des collisions](resultats/graphiques/collisions.png)

Entre 1 000 et 20 000 objets, n est multiplié par 20. Pour une scène statique uniforme à rayons homogènes :

| Opération naïve | Complexité de notre code | Facteur théorique lié à n | Facteur de temps observé |
| --- | --- | --- | --- |
| Rectangle | O(n) | ×20 | ×36,1 |
| 5 voisins | O(n × k), avec k fixé à 5 | ×20 | ×17,9 |
| Toutes les collisions | O(n²) | Environ ×400 | ×407,6 |

La croissance des collisions naïves correspond bien au nombre de paires `n × (n - 1) / 2`. Les recherches linéaires ne suivent pas exactement le facteur 20. Les branchements, le cache, le nombre de résultats écrits et la résolution du chronomètre influencent les constantes. Une complexité décrit une tendance, pas un temps exact.

Dans cette même comparaison, les collisions de la grille sont multipliées par environ 498 et celles du quadtree par 122. Les deux structures restent beaucoup plus rapides que le naïf à 20 000 objets. Elles ne rendent cependant pas la détection linéaire dans toutes les scènes. Le monde conserve la même surface, donc ajouter des objets augmente la densité et le nombre de candidats. Dans notre code, les cas défavorables restent quadratiques pour une profondeur et un découpage fixés.

La recherche de voisins dans la grille n'augmente pas toujours avec n. Dans cette configuration, elle devient même plus rapide entre 1 000 et 20 000 objets. Le code commence dans la cellule du point demandé. Une cellule plus remplie peut fournir rapidement cinq bons candidats et permettre d'écarter davantage de cellules. C'est une explication possible tirée du fonctionnement de l'algorithme, pas une conclusion issue d'un profilage détaillé.

### Répartition et taille des objets

Temps médians d'une détection de toutes les collisions à **20 000 objets statiques**, en millisecondes :

| Répartition | Rayons | Naïf | Grille | Quadtree |
| --- | --- | --- | --- | --- |
| Uniforme | Homogènes | 137,94 | 4,61 | 5,63 |
| Uniforme | Variables | 137,58 | 9,54 | 12,18 |
| Amas | Homogènes | 139,58 | 23,47 | 13,35 |
| Amas | Variables | 147,57 | 45,75 | 41,15 |

La grille est très efficace sur les scènes uniformes. En amas, certaines cellules contiennent beaucoup plus d'objets. Le quadtree peut subdiviser ces zones denses et devient ici plus rapide pour les collisions à 20 000 objets. Ce résultat ne vaut pas automatiquement pour tous les effectifs : sur l'ensemble des 32 conditions mesurées, la grille est la plus rapide pour les collisions dans 28 cas, le quadtree dans 4.

Les grands rayons élargissent les recherches de candidats et augmentent les collisions réelles. En uniforme à 20 000 objets, passer des rayons homogènes aux variables fait notamment passer le temps de la grille de 4,61 à 9,54 ms. Ce test ne mesure pas uniquement l'effet de l'hétérogénéité : les rayons homogènes valent 5, alors que la distribution variable entre 2 et 15 a une moyenne théorique de 8,5. Les deux scènes sont également générées séparément.

### Requêtes locales et coût de construction

![Temps des requêtes locales](resultats/graphiques/requetes.png)

Le quadtree obtient le meilleur temps médian pour les cinq voisins dans les 32 conditions testées. À 20 000 objets statiques de rayons variables en amas, il prend environ **0,147 µs** par requête, contre **14,0 µs** pour la grille et **50,8 µs** pour le naïf. Pour les rectangles, le quadtree est le plus rapide dans 20 conditions et la grille dans 12.

Ces résultats doivent être mis en regard de la préparation de l'index. À 20 000 objets uniformes de rayons variables, la construction médiane coûte **37,45 µs** pour la grille et **303,65 µs** pour le quadtree. Une structure plus chère à construire peut être intéressante si la scène reste statique et si l'on effectue beaucoup de recherches. Pour très peu de requêtes, le coût de construction peut dominer.

### Scènes dynamiques et mémoire

![Temps d'un pas dynamique et mémoire](resultats/graphiques/dynamique_memoire.png)

À 20 000 objets de rayons variables, la reconstruction médiane par pas vaut **38,2 µs** pour la grille et **350,8 µs** pour le quadtree en uniforme. En amas, elle vaut **38,8 µs** et **418,4 µs**. Le naïf n'a aucun index à reconstruire.

Pour estimer un pas qui effectue une détection de toutes les collisions, on additionne, **pour chaque répétition**, `deplacement_us + mise_a_jour_us + collisions_us`, puis on prend la médiane des trois sommes. Ce total est une estimation à partir de mesures séparées, pas le chronométrage d'une image complète de jeu. Il exclut notamment rendu, entrées, autres requêtes et construction initiale.

| Répartition, rayons variables | Naïf (ms/pas) | Grille (ms/pas) | Quadtree (ms/pas) |
| --- | --- | --- | --- |
| Uniforme, 20 000 objets | 138,87 | 9,63 | 12,50 |
| Amas, 20 000 objets | 147,49 | 45,24 | 41,09 |

Dans les petites scènes, il faut aussi tenir compte de cette mise à jour. Pour 100 objets uniformes de rayon 5, l'estimation est de **4,21 µs** pour le naïf, **2,68 µs** pour la grille et **6,30 µs** pour le quadtree. Le quadtree a de bonnes requêtes mais sa reconstruction n'est pas amortie dans ce scénario précis. Ces très petites durées sont particulièrement sensibles au chronométrage.

La mémoire additionnelle de la grille reste de **163 256 octets** à 20 000 objets avec les réglages actuels. Pour le quadtree dynamique de rayons variables, la médiane des maxima observés vaut **689 744 octets** en uniforme et **794 384 octets** en amas. Le tableau des objets ajoute **960 000 octets** à chacune des méthodes. Zéro octet d'index pour le naïf ne signifie donc pas zéro mémoire utilisée. Le pic temporaire de reconstruction et le surcoût de l'allocateur restent exclus.

### Choix selon le type de scène

| Besoin | Choix suggéré par nos mesures | Justification et limite |
| --- | --- | --- |
| Référence de correction, prototype avec très peu d'objets | Naïf | Code simple, pas de préparation. Les collisions deviennent rapidement coûteuses lorsque n augmente. |
| Nombreuses particules bien réparties, mouvements fréquents et collisions | Grille | Construction et mise à jour peu coûteuses, bonne détection locale, mémoire prévisible. Les amas réduisent son intérêt. |
| Beaucoup de recherches d'ennemis proches ou de zones visibles dans une scène surtout statique | Quadtree | Bon temps de requête, découpage adapté aux régions denses. Il faut amortir sa construction et accepter davantage de mémoire. |
| Amas denses à 20 000 objets | Quadtree à comparer à la grille | Meilleur temps de collision ici, mais la grille gagne encore dans plusieurs scènes en amas plus petites. |

Les résultats ne désignent donc pas un algorithme gagnant pour tous les jeux. Il faut comparer le coût total correspondant au nombre réel de déplacements, de recherches et de détections de collisions.

Limites de l'étude : quatre tailles de scène, trois graines, un monde de taille fixe, quatre amas prédéfinis, une grille de 50 unités, un quadtree de seuil 8 et de profondeur 8, k = 5 et seize requêtes fixes. Le test dynamique ne couvre que dix pas. Les temps sont des temps CPU de ce programme, pas une garantie de fréquence d'affichage. Les chronomètres, la consommation des résultats, le compilateur et le matériel influencent particulièrement les requêtes très courtes. Des objets géants, d'autres tailles de cellules, des distributions très différentes ou de longs déplacements demanderaient d'autres mesures.

Les trois graphiques sont également disponibles en SVG dans [resultats/graphiques](resultats/graphiques). Ils sont des exports fixes des CSV cités, pas des graphiques qui se mettent à jour automatiquement lors d'une nouvelle campagne.

## Tester le programme

Sur macOS et Linux :

```sh
make test
```

Les tests utilisent de petites scènes dont les réponses sont connues à l'avance. Ils vérifient les contacts avec les côtés et les coins, les rayons variables, les distances égales, les scènes vides, un seul objet, k nul ou supérieur au nombre d'objets, ainsi que l'absence de paires en double et le comptage au-delà de la capacité de l'aperçu.

Les tests de la grille comparent les listes complètes avec la méthode naïve, et pas seulement leurs totaux. Ils couvrent les frontières des cellules et du monde, les objets superposés, les grands rayons, la reconstruction de l'index et 64 configurations générées combinant graines, répartitions, rayons et tailles de cellule.

Les tests du quadtree comparent les résultats complets des trois méthodes sur 64 configurations générées, avec différents seuils et profondeurs. Ils vérifient aussi le découpage des zones, la présence de chaque objet dans une seule feuille, les contacts sur les séparations, les grandes tailles, les positions identiques, les scènes vides et le respect de la profondeur maximale.

Les tests des mouvements vérifient les rebonds, les contacts exacts avec les bords et la conservation des vitesses. Les résultats complets des trois méthodes sont comparés après 320 pas et reconstructions, avec des répartitions et rayons différents. Le comptage mémoire est également vérifié sur de petits index connus.

Les tests SVG vérifient les couleurs de collision pour les trois méthodes, les contacts et grands rayons, les identifiants non consécutifs, les partitions, les scènes vides, les déplacements et la préservation d'un fichier déjà présent. Un cas de 50 objets superposés vérifie que les 1 225 collisions sont bien comptées et les 50 objets marqués.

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

Pour compiler aussi le test SVG sous Windows, créer d'abord le dossier `build` s'il n'existe pas, puis lancer :

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -Iinclude tests/test_svg.c src/svg.c src/scene.c src/recherche.c src/naif.c src/grille.c src/quadtree.c src/index_spatial.c -o test_svg.exe -lm
./test_svg.exe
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
- `include/svg.h` et `src/svg.c` : export des objets, partitions et collisions en SVG
- `src/main.c` : lecture des paramètres, lancement des requêtes et affichage
- `tests/test_naif.c` : tests sur des scènes connues
- `tests/test_grille.c` : tests de la grille et comparaison avec le naïf
- `tests/test_quadtree.c` : tests de l'arbre et comparaison des trois méthodes
- `tests/test_mouvements.c` : rebonds, reconstruction et comparaison sur des scènes mobiles
- `tests/test_svg.c` : vérification des exports SVG
- `resultats/` : mesures CSV réellement exécutées
- `resultats/graphiques/` : graphiques de l'analyse en SVG et PNG
- `visualisations/` : exemples de scènes SVG générées par le programme C
- `demo/demo_interactive.html` : démonstration autonome, moteur WebAssembly intégré
- `demo/moteur/demo_api.c` : interface entre la page et les fonctions C du projet
- `demo/moteur/libc/` : fonctions minimales nécessaires à cette compilation WebAssembly
- `demo/moteur/page_modele.html` : interface de la démo et appels au moteur
- `demo/construire_demo.sh` et `demo/moteur/integrer_wasm.py` : reconstruction de la page autonome
- `demo/tests/` : comparaison du moteur embarqué avec une référence C native

Le programme en ligne de commande et l'export de scènes restent entièrement en C11, sans dépendance graphique. La démo utilise HTML et JavaScript pour l'affichage et les interactions, avec les algorithmes C compilés en WebAssembly. Les graphiques statistiques sont des fichiers d'analyse séparés et ne sont pas nécessaires à la compilation.
