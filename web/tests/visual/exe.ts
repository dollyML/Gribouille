// Fabrique un fichier d'essai avec un sommeil rapproché :
// /tests/visual/exe.html?who=anime-kiro, et &file pour un .gribouille au lieu d'un .exe
import '@fontsource-variable/shantell-sans';
import { findCharacter } from '../../src/data/characters';
import { buildFile } from '../../src/exe/build';
import { t } from '../../src/i18n';

const params = new URLSearchParams(location.search);
const base = params.has('file') ? null : new Uint8Array(await (await fetch('/gribouille-base.bin')).arrayBuffer());
const character = findCharacter(params.get('who') ?? 'anime-kiro')!;
const start = performance.now();
const sleep = { afterMs: Number(params.get('sleep') ?? 300) * 1000, forMs: 6000 };
const bytes = await buildFile(base, character, { ...t.bubble, hello: t.bubble.hello(character.name) }, undefined, { sleep });
console.log(`${bytes.length} octets en ${Math.round(performance.now() - start)} ms`);
const link = document.createElement('a');
link.href = URL.createObjectURL(new Blob([bytes]));
link.download = base ? 'essai.exe' : 'essai.gribouille';
link.textContent = 'Télécharger';
document.body.append(link);
document.title = 'ok';
