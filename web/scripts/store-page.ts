// Dessine ce que contient l'application du Store. Ouverte par store.mjs dans un vrai navigateur.
import '@fontsource-variable/shantell-sans/full.css';
import { MASCOT } from '../src/data/mascot';
import { findCharacter } from '../src/data/characters';
import { startEngine } from '../src/engine/engine';
import { buildFile, toPng } from '../src/exe/build';
import { ICON_SIZES, clearChecksum, writeIcon } from '../src/exe/icon';
import type { Lang } from '../src/i18n';

await startEngine();

const face = new Image();
face.src = '/favicon.svg';
await face.decode();

/** Le visage de l'icône au milieu d'une image. `part` : la part de la hauteur qu'il occupe. */
function logo(width: number, height: number, part: number, sheet = false): HTMLCanvasElement {
  const canvas = document.createElement('canvas');
  Object.assign(canvas, { width, height });
  const ctx = canvas.getContext('2d')!;
  const size = Math.round(Math.min(width, height) * part);
  if (sheet) {
    // L'icône d'un fichier : une feuille au coin plié, avec le visage dessus.
    const k = height / 64;
    ctx.scale(k, k);
    ctx.lineWidth = 3;
    ctx.lineJoin = 'round';
    ctx.strokeStyle = '#2c2a35';
    ctx.fillStyle = '#ffffff';
    ctx.fill(new Path2D('M10 3h30l14 14v44H10z'));
    ctx.stroke(new Path2D('M10 3h30l14 14v44H10zM40 3v14h14'));
    ctx.setTransform(1, 0, 0, 1, 0, 0);
    ctx.drawImage(face, (width - size) / 2, height * 0.36, size, size);
  } else ctx.drawImage(face, (width - size) / 2, (height - size) / 2, size, size);
  return canvas;
}

const files: Record<string, Uint8Array> = {};
const image = async (name: string, canvas: HTMLCanvasElement) => (files[`images/${name}.png`] = await toPng(canvas));

for (const scale of [100, 125, 150, 200, 400]) {
  const px = (n: number) => Math.round((n * scale) / 100);
  await image(`Square44x44Logo.scale-${scale}`, logo(px(44), px(44), 0.9));
  await image(`Square150x150Logo.scale-${scale}`, logo(px(150), px(150), 0.6));
  await image(`StoreLogo.scale-${scale}`, logo(px(50), px(50), 0.9));
}
for (const size of [16, 24, 32, 48, 256]) {
  // « unplated » : sans le carré de couleur que Windows ajoute sinon dans la barre des tâches.
  for (const form of ['', '_altform-unplated', '_altform-lightunplated']) await image(`Square44x44Logo.targetsize-${size}${form}`, logo(size, size, 1));
  await image(`File.targetsize-${size}`, logo(size, size, 0.56, true));
}
files['essai/logo-300.png'] = await toPng(logo(300, 300, 0.8)); // pour la fiche du Store

// Son identifiant dit à l'application que c'est la mascotte : elle accueille et propose d'aller choisir un compagnon.
for (const lang of ['fr', 'en'] satisfies Lang[]) files[`accueil-${lang}.gribouille`] = await buildFile(null, { look: MASCOT, name: 'Gribouille', nature: 'lively', lang }, 'mascotte');

const exe = new Uint8Array(await (await fetch('/gribouille-base.bin')).arrayBuffer());
for (const size of ICON_SIZES) {
  const canvas = logo(size, size, 1);
  if (!writeIcon(exe, size, canvas.getContext('2d')!.getImageData(0, 0, size, size).data)) throw new Error(`icône ${size} introuvable`);
}
clearChecksum(exe);
files['Gribouille.exe'] = exe;

// De quoi essayer l'application : un compagnon comme le site en fabrique.
const kiro = { ...findCharacter('anime-kiro')!, nature: 'lively', lang: 'fr' } as const;
files['essai/Kiro.gribouille'] = await buildFile(null, kiro);
files['essai/Kiro.exe'] = await buildFile(new Uint8Array(await (await fetch('/gribouille-base.bin')).arrayBuffer()), kiro);

const base64 = async (bytes: Uint8Array): Promise<string> => {
  const url = await new Promise<string>((resolve) => {
    const reader = new FileReader();
    reader.onload = () => resolve(reader.result as string);
    reader.readAsDataURL(new Blob([bytes as Uint8Array<ArrayBuffer>]));
  });
  return url.split(',')[1]!;
};
const out: Record<string, string> = {};
for (const [name, bytes] of Object.entries(files)) out[name] = await base64(bytes);
Object.assign(window, { files: out });
