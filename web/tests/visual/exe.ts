// Fabrique un fichier d'essai : /tests/visual/exe.html?who=anime-kiro, et &file pour un .gribouille au lieu d'un .exe
import { findCharacter } from '../../src/data/characters';
import { type Nature, startEngine } from '../../src/engine/engine';
import { buildFile } from '../../src/exe/build';

const params = new URLSearchParams(location.search);
await startEngine();
const base = params.has('file') ? null : new Uint8Array(await (await fetch('/gribouille-base.bin')).arrayBuffer());
const character = findCharacter(params.get('who') ?? 'anime-kiro')!;
const bytes = await buildFile(base, { ...character, nature: (params.get('nature') ?? 'lively') as Nature, lang: params.get('lang') === 'en' ? 'en' : 'fr' });
const link = document.createElement('a');
link.href = URL.createObjectURL(new Blob([bytes]));
link.download = base ? 'essai.exe' : 'essai.gribouille';
link.textContent = 'Télécharger';
document.body.append(link);
document.title = 'ok';
