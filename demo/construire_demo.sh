#!/bin/sh
# Recompile le moteur WebAssembly de la démonstration à partir du code C
# du projet, sans le modifier, puis l'intègre dans demo_interactive.html.
# Nécessite clang et wasm-ld (LLVM) avec la cible wasm32, et python3.
set -eu
ICI="$(cd "$(dirname "$0")" && pwd)"
PROJET="${1:-$ICI/..}"
SORTIE="$ICI/moteur/build"
CLANG="${CLANG:-clang}"
WASM_LD="${WASM_LD:-wasm-ld}"
PYTHON="${PYTHON:-python3}"
for outil in "$CLANG" "$WASM_LD" "$PYTHON"; do
  if ! command -v "$outil" >/dev/null 2>&1; then
    echo "Outil introuvable : $outil. Voir la section Démonstration du README." >&2
    exit 1
  fi
done
mkdir -p "$SORTIE"

compiler() {
  "$CLANG" --target=wasm32-unknown-unknown -O2 -std=c11 -ffreestanding -nostdlib \
    -Wall -Wextra -Wpedantic -isystem "$ICI/moteur/libc" -I"$PROJET/include" "$@"
}

for f in scene naif grille quadtree index_spatial; do
  compiler -c "$PROJET/src/$f.c" -o "$SORTIE/$f.o"
done
# Même fichier recherche.c, ses deux tests sont seulement renommés à la
# compilation pour que demo_api.c puisse compter les appels.
compiler -Dcercles_en_collision=projet_cercles_en_collision \
  -Dcercle_intersecte_rectangle=projet_cercle_intersecte_rectangle \
  -c "$PROJET/src/recherche.c" -o "$SORTIE/recherche.o"
compiler -c "$ICI/moteur/demo_api.c" -o "$SORTIE/demo_api.o"
compiler -fno-builtin -c "$ICI/moteur/libc/libc_minimale.c" -o "$SORTIE/libc.o"

"$WASM_LD" --no-entry --initial-memory=67108864 --max-memory=536870912 \
  -z stack-size=1048576 "$SORTIE/scene.o" "$SORTIE/naif.o" "$SORTIE/grille.o" \
  "$SORTIE/quadtree.o" "$SORTIE/index_spatial.o" "$SORTIE/recherche.o" \
  "$SORTIE/demo_api.o" "$SORTIE/libc.o" -o "$SORTIE/moteur.wasm"

"$PYTHON" "$ICI/moteur/integrer_wasm.py" "$SORTIE/moteur.wasm" \
  "$ICI/moteur/page_modele.html" "$ICI/demo_interactive.html"
echo "demo_interactive.html mis à jour."
