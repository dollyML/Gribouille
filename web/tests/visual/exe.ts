// Fabrique un .exe d'essai avec un sommeil rapproché : /tests/visual/exe.html?who=anime-kiro
import '@fontsource-variable/shantell-sans';
import { findCharacter } from '../../src/data/characters';
import { buildExe } from '../../src/exe/build';

const params = new URLSearchParams(location.search);
const base = new Uint8Array(await (await fetch('/gribouille-base.bin')).arrayBuffer());
const character = findCharacter(params.get('who') ?? 'anime-kiro')!;
const start = performance.now();
const exe = await buildExe(
  base,
  { look: character.look, name: character.name },
  { hello: `Salut, moi c’est ${character.name} !`, question: 'Je reviens quand tu allumes l’ordinateur ?', yes: 'Oui', no: 'Non', bye: 'Au revoir', auto: 'Revenir avec Windows' },
  undefined,
  { afterMs: Number(params.get('sleep') ?? 300) * 1000, forMs: 6000 },
);
console.log(`${exe.length} octets en ${Math.round(performance.now() - start)} ms`);
const link = document.createElement('a');
link.href = URL.createObjectURL(new Blob([exe]));
link.download = 'essai.exe';
link.textContent = 'Télécharger';
document.body.append(link);
document.title = 'ok';
