/* Node.js suffit : aucune dépendance npm et aucun compilateur WebAssembly.
 * Le moteur embarqué est comparé au programme C natif, pas à une copie JS
 * des algorithmes. */
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { execFileSync } = require('node:child_process');

const demo = path.resolve(__dirname, '..');
const reference = path.resolve(process.argv[2] || 'build/test_demo_reference');
const html = fs.readFileSync(path.join(demo, 'demo_interactive.html'), 'utf8');
const modele = fs.readFileSync(path.join(demo, 'moteur/page_modele.html'), 'utf8');
const base64 = html.match(/const MOTEUR = "([A-Za-z0-9+/=]+)";/)[1];
assert.equal(html, modele.replace('__MOTEUR_WASM__', base64), 'Page générée différente du modèle');
const moduleWasm = new WebAssembly.Module(Buffer.from(base64, 'base64'));
assert.deepEqual(WebAssembly.Module.imports(moduleWasm), [], 'Le moteur doit être autonome');
const ex = new WebAssembly.Instance(moduleWasm, {}).exports;
const doubles = (ptr, n) => Array.from(new Float64Array(ex.memory.buffer, ptr, n));
const entiers = (ptr, n) => Array.from(new Uint32Array(ex.memory.buffer, ptr, n));
const trierPaires = paires => paires.map(([a, b]) => a * 20001 + b).sort((a, b) => a - b);
function proche(a, b) {
  assert.ok(Math.abs(a - b) <= 1e-10 * Math.max(1, Math.abs(b)), `${a} différent de ${b}`);
}
function construire(m) {
  ex.demo_liberer();
  assert.equal(ex.demo_construire(m), 1);
}

const scenes = [[0, 42, 0, 0, 0], [1, 42, 0, 0, 20], [1000, 42, 1, 1, 0]];
for (const graine of [42, 4294967295]) {
  for (const amas of [0, 1]) for (const variables of [0, 1]) {
    for (const pas of [0, 20]) scenes.push([256, graine, amas, variables, pas]);
  }
}
for (const parametres of scenes) {
  const [n, graine, amas, variables, pas] = parametres;
  const attendu = JSON.parse(execFileSync(reference, parametres.map(String), {encoding: 'utf8'}));
  ex.demo_generer(n, graine, amas, variables);
  for (let i = 0; i < pas; i++) ex.demo_deplacer(1);
  doubles(ex.demo_positions(), n * 3).forEach((v, i) => proche(v, attendu.positions[i]));
  for (const m of [0, 1, 2]) {
    construire(m);
    assert.equal(ex.demo_collisions(), attendu.total);
    assert.equal(ex.demo_paires_stockees(), attendu.total);
    const plats = entiers(ex.demo_ptr_paires(), attendu.total * 2);
    const paires = [];
    for (let i = 0; i < plats.length; i += 2) paires.push([plats[i], plats[i + 1]]);
    assert.deepEqual(trierPaires(paires), trierPaires(attendu.paires));
    if (m === 0) assert.equal(ex.demo_tests_collision(), Math.max(0, n * (n - 1) / 2));
    const nb = ex.demo_rectangle(150, 150, 350, 350);
    assert.deepEqual(entiers(ex.demo_ptr_rectangle(), nb).sort((a, b) => a - b), attendu.rectangle);
    if (m === 0) assert.equal(ex.demo_tests_rectangle(), n);
    const nv = ex.demo_voisins(250, 250, 5);
    assert.equal(nv, attendu.voisins.length);
    const voisins = doubles(ex.demo_ptr_voisins(), 2 * nv);
    attendu.voisins.forEach(([id, d], i) => {
      assert.equal(voisins[2 * i], id);
      proche(voisins[2 * i + 1], d);
    });
    assert.equal(ex.demo_voisins(250, 250, 0), 0);
    assert.equal(ex.demo_voisins(250, 250, 1000), Math.min(n, 64));
  }
}
console.log(`OK : ${scenes.length} scènes, 3 méthodes, résultats complets identiques au C natif`);

// Tous les cercles se touchent : vérifier le total au-delà du buffer d'affichage.
ex.demo_generer(1100, 42, 0, 0);
for (let i = 0; i < 1100; i++) ex.demo_placer(i, 500, 500);
for (const m of [0, 1, 2]) {
  construire(m);
  assert.equal(ex.demo_collisions(), 604450);
  assert.equal(ex.demo_paires_stockees(), 600000);
}
console.log('OK : total complet de 604 450 collisions, aperçu limité à 600 000 paires');

ex.demo_generer(1000, 42, 1, 1);
construire(2);
const memoire = ex.memory.buffer.byteLength;
for (let i = 0; i < 500; i++) construire(1 + i % 2);
assert.equal(ex.memory.buffer.byteLength, memoire, 'La mémoire ne doit pas croître à chaque reconstruction');
ex.demo_placer(0, -100, 2000);
const [x, y, rayon] = doubles(ex.demo_positions(), 3);
assert.equal(x, rayon);
assert.equal(y, 1000 - rayon);
ex.demo_liberer();
console.log('OK : 500 reconstructions sans croissance mémoire et déplacement manuel borné');
