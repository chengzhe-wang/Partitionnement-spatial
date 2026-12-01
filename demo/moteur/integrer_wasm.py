"""Insère le moteur WebAssembly (en base64) dans la page HTML.
La page obtenue fonctionne seule, sans serveur ni connexion."""
import base64
import sys

wasm, modele, sortie = sys.argv[1:4]
with open(wasm, "rb") as f:
    code = base64.b64encode(f.read()).decode("ascii")
with open(modele, encoding="utf-8") as f:
    page = f.read()
if "__MOTEUR_WASM__" not in page:
    sys.exit("Marqueur __MOTEUR_WASM__ absent du modèle.")
with open(sortie, "w", encoding="utf-8") as f:
    f.write(page.replace("__MOTEUR_WASM__", code))
