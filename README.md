# Partitionnement spatial en C

Projet d'algorithmique sur la recherche d'objets proches et la détection de collisions dans un monde 2D. Les étapes 1 à 3 sont implémentées : génération de scènes reproductibles, méthode naïve (force brute) et grille uniforme.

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
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -Iinclude src/main.c src/scene.c src/recherche.c src/naif.c src/grille.c -o scene.exe -lm
./scene.exe
```

## Utilisation

```text
scene [nombre] [graine] [uniforme|amas] [homogene|variable] [naif|grille] [requete]
```

Les paramètres sont facultatifs et se renseignent dans l'ordre. Par défaut, le programme génère 100 objets, avec la graine 42, une répartition uniforme et des rayons homogènes. La méthode de recherche par défaut reste `naif`, les commandes des étapes précédentes fonctionnent toujours.

```sh
./build/scene 5
./build/scene 1000 42 amas variable
./build/scene 20000 123 uniforme homogene
```

Le nombre d'objets doit être compris entre 1 et 1 000 000. La graine est un entier entre 0 et 4 294 967 295. Une même graine et les mêmes paramètres produisent la même scène.

Le monde mesure 1 000 × 1 000 unités. Chaque objet est un cercle identifié par un numéro, avec une position, un rayon et une vitesse. Les rayons homogènes valent 5 unités, les rayons variables sont compris entre 2 et 15 unités. Les amas sont répartis autour de quatre centres fixes. La vitesse est générée mais les objets ne se déplacent pas encore.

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

Les résultats utilisent les mêmes capacités de stockage que la méthode naïve. La grille est intéressante lorsque les objets sont répartis dans plusieurs cellules et que les recherches restent locales. Beaucoup d'objets dans une même cellule, ou un très grand rayon maximal, peuvent réduire son intérêt. Avec des cellules très petites, le coût de parcours des cellules augmente également. Les mesures de performance arriveront à l'étape 5.

## Tester le programme

Sur macOS et Linux :

```sh
make test
```

Les tests utilisent de petites scènes dont les réponses sont connues à l'avance. Ils vérifient les contacts avec les côtés et les coins, les rayons variables, les distances égales, les scènes vides, un seul objet, k nul ou supérieur au nombre d'objets, ainsi que l'absence de paires en double et le comptage au-delà de la capacité de l'aperçu.

Les tests de la grille comparent les listes complètes avec la méthode naïve, et pas seulement leurs totaux. Ils couvrent les frontières des cellules et du monde, les objets superposés, les grands rayons, la reconstruction de l'index et 64 configurations générées combinant graines, répartitions, rayons et tailles de cellule.

Sous Windows avec GCC :

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -Iinclude tests/test_naif.c src/naif.c src/recherche.c -o test_naif.exe -lm
./test_naif.exe
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -Iinclude tests/test_grille.c src/scene.c src/recherche.c src/naif.c src/grille.c -o test_grille.exe -lm
./test_grille.exe
```

Pour un premier essai facile à vérifier, ce rectangle couvre tout le monde et doit trouver les cinq objets :

```sh
./build/scene 5 42 uniforme homogene rectangle 0 0 1000 1000
```

## Organisation

- `include/scene.h` : types et déclaration de la génération de scène
- `src/scene.c` : génération des objets
- `include/recherche.h` et `src/recherche.c` : types de résultats, calculs géométriques et insertion des voisins, communs aux méthodes
- `include/naif.h` et `src/naif.c` : recherches et collisions par force brute
- `include/grille.h` et `src/grille.c` : construction, recherches et libération de la grille
- `src/main.c` : lecture des paramètres, lancement des requêtes et affichage
- `tests/test_naif.c` : tests sur des scènes connues
- `tests/test_grille.c` : tests de la grille et comparaison avec le naïf

Les prochaines étapes ajouteront le quadtree, les mouvements, les mesures et une visualisation SVG. Pour le moment, le rendu reste uniquement textuel.
