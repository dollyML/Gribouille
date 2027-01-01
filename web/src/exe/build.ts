import { type Nature, Puppet, photoPixels } from '../engine/engine';
import { type Look, type PhotoHead, engineText } from '../look';
import type { Lang } from '../i18n';
import { ICON_SIZES, clearChecksum, writeIcon } from './icon';
import { type Entries, appendPayload } from './payload';

export interface Companion {
  look: Look;
  name: string;
  nature?: Nature | 'surprise';
  lang: Lang;
}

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

export async function toPng(canvas: HTMLCanvasElement): Promise<Uint8Array> {
  const blob = await new Promise<Blob | null>((resolve) => canvas.toBlob(resolve, 'image/png'));
  if (!blob) throw new Error('image impossible à enregistrer');
  return new Uint8Array(await blob.arrayBuffer());
}

function canvasOf(image: ImageData): HTMLCanvasElement {
  const canvas = document.createElement('canvas');
  Object.assign(canvas, { width: image.width, height: image.height });
  canvas.getContext('2d')!.putImageData(image, 0, 0);
  return canvas;
}

const headOf = (photo: PhotoHead): Promise<Uint8Array> => toPng(canvasOf(photoPixels(photo)));

/** La description du compagnon, que l'application Windows redessine elle-même. Voir companion/src/core/manifest.h. */
export function manifest({ look, name, nature = 'surprise', lang }: Companion, id: string): string {
  return ['version=2', `id=${id}`, `name=${name.replace(/[\r\n]/g, ' ')}`, `lang=${lang}`, `nature=${nature}`, `look=${engineText(look)}`].join('\n');
}

export async function entriesOf(companion: Companion, id = newId()): Promise<Entries> {
  const entries: Entries = new Map([['manifest', new TextEncoder().encode(manifest(companion, id))]]);
  if (companion.look.photo) entries.set('photo', await headOf(companion.look.photo));
  return entries;
}

/** Le visage seul, pour l'icône du fichier. */
export function renderIcon(look: Look, size: number): Uint8ClampedArray {
  const big = 512;
  const face = canvasOf(new Puppet(look).still('head', big, big, big / 118, big / 2, big * 0.57));
  const canvas = document.createElement('canvas');
  canvas.width = canvas.height = size;
  const ctx = canvas.getContext('2d')!;
  ctx.imageSmoothingQuality = 'high';
  ctx.drawImage(face, 0, 0, size, size);
  return ctx.getImageData(0, 0, size, size).data;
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
export async function buildFile(base: Uint8Array | null, companion: Companion, id?: string): Promise<Uint8Array<ArrayBuffer>> {
  return appendPayload(base ? withIcon(base, companion.look) : new Uint8Array(), await entriesOf(companion, id));
}
