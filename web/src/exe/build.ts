import { CELL } from '../draw/figure';
import type { Look } from '../draw/look';
import { ANIM_NAMES, animInfo } from '../draw/pose';
import { ICON_SIZES, clearChecksum, writeIcon } from './icon';
import { type Entries, appendPayload } from './payload';
import { type BubbleTexts, type PanelImage, SCALE, renderIcon, renderPanels, renderSheet, toPng } from './render';

export interface Companion {
  look: Look;
  name: string;
}

export const SLEEP = { afterMs: 5 * 60_000, forMs: 30_000 };

/** `.exe` marche tout seul ; `.gribouille` s'ouvre avec l'application du Microsoft Store. */
export type Extension = '.exe' | '.gribouille';

/** Un nom de fichier que Windows et tous les navigateurs acceptent : sans accents ni signes spéciaux. */
export function fileName(name: string, extension: Extension): string {
  const clean = name
    .normalize('NFD')
    .replace(/[^\x20-\x7e]|[<>:"/\\|?*%]/g, '')
    .replace(/\s+/g, ' ')
    .replace(/[. ]+$/, '')
    .trim();
  const reserved = /^(con|prn|aux|nul|com\d|lpt\d)$/i.test(clean);
  return `${clean && !reserved ? clean : 'Gribouille'}${extension}`;
}

function newId(): string {
  return [...crypto.getRandomValues(new Uint8Array(8))].map((b) => b.toString(16).padStart(2, '0')).join('');
}

/** Dessine toutes les images d'un compagnon et sa description. */
export async function drawCompanion(
  { look, name }: Companion,
  panels: () => PanelImage[],
  onProgress: (done: number) => void = () => {},
  { sleep = SLEEP, id = newId() } = {},
): Promise<Entries> {
  await document.fonts.load('750 20px "Shantell Sans Variable"');
  const entries: Entries = new Map();
  const manifest = [
    `id=${id}`,
    `name=${name.replace(/[\r\n]/g, ' ')}`,
    `cell=${CELL.width},${CELL.height},${SCALE}`,
    `sleep=${sleep.afterMs},${sleep.forMs}`,
  ];
  let done = 0;
  for (const anim of ANIM_NAMES) {
    const { canvas, box, columns } = renderSheet(look, anim);
    const { frames, fps } = animInfo(anim);
    manifest.push(`anim=${[anim, frames, columns, fps, box.x, box.y, box.w, box.h].join(',')}`);
    entries.set(`anim:${anim}`, await toPng(canvas));
    onProgress(++done / (ANIM_NAMES.length + 1));
    await new Promise((resolve) => setTimeout(resolve)); // laisse la page s'animer entre deux planches
  }
  for (const panel of panels()) {
    manifest.push(`panel=${panel.name},${panel.width},${panel.height}`);
    for (const b of panel.buttons) manifest.push(`button=${b.name},${b.x},${b.y},${b.w},${b.h}`);
    for (const [hot, canvas] of panel.images) entries.set(`panel:${panel.name}${hot && `:${hot}`}`, await toPng(canvas));
  }
  entries.set('manifest', new TextEncoder().encode(manifest.join('\n')));
  onProgress(1);
  return entries;
}

/** Met le visage du compagnon à la place de l'icône provisoire du programme. */
export function withIcon(base: Uint8Array, look: Look): Uint8Array {
  const exe = base.slice();
  for (const size of ICON_SIZES) writeIcon(exe, size, renderIcon(look, size));
  clearChecksum(exe);
  return exe;
}

/**
 * Fabrique le fichier dans le navigateur, sans rien envoyer nulle part.
 * Avec `base`, le programme commun à tous, c'est un .exe ; sans, un fichier .gribouille.
 */
export async function buildFile(
  base: Uint8Array | null,
  companion: Companion,
  texts: BubbleTexts,
  onProgress?: (done: number) => void,
  options?: { sleep?: typeof SLEEP },
): Promise<Uint8Array<ArrayBuffer>> {
  const entries = await drawCompanion(companion, () => renderPanels(companion.name, texts), onProgress, options);
  return appendPayload(base ? withIcon(base, companion.look) : new Uint8Array(), entries);
}
