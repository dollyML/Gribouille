// Ce que la personne a choisi. Un personnage ou un avatar se retrouve par son adresse ; une photo reste en mémoire seulement.
<<<<<<< HEAD
=======
import type { Mine } from './app';
>>>>>>> ancien-compagnon
import { findCharacter } from './data/characters';
import { OUTFITS, outfitIn } from './data/wardrobe';
import type { Look, PhotoHead } from './look';
import type { Face, Framing } from './photo/vision';

export interface PhotoState {
  canvas: HTMLCanvasElement;
  face: Face | null;
  head: PhotoHead | null;
  framing: Framing | null;
  /** Ses vêtements, au format de look.ts. */
  clothes: string;
<<<<<<< HEAD
}

export const state: { photo: PhotoState | null; name: string; nature: string } = { photo: null, name: '', nature: '' };
=======
  /** La tête d'un compagnon déjà fait : la photo entière n'est plus là, on ne peut plus la recadrer. */
  cut?: boolean;
}

interface State {
  photo: PhotoState | null;
  name: string;
  nature: string;
  /** Dans l'application : celui qui est assis sur la barre des tâches. */
  mine: Mine | null;
  /** On change celui-là, au lieu d'en faire un nouveau. */
  editing: boolean;
  outfits: string[];
}
export const state: State = { photo: null, name: '', nature: '', mine: null, editing: false, outfits: [] };
>>>>>>> ancien-compagnon

export const FIRST_CLOTHES = outfitIn(OUTFITS[0]!, '3f8ae0');

export function photoLook(): Look | null {
  const { photo } = state;
  if (!photo?.head) return null;
  return { text: `skin=${photo.head.skin.slice(1)};${photo.clothes}`, photo: photo.head };
}

<<<<<<< HEAD
=======
export function restorePhoto(image: ImageBitmap, skin: string, eyes: PhotoHead['eyes']): PhotoHead {
  const canvas = document.createElement('canvas');
  Object.assign(canvas, { width: image.width, height: image.height });
  canvas.getContext('2d')!.drawImage(image, 0, 0);
  return { image: canvas, skin: `#${skin}`, eyes };
}

/** Ouvre l'atelier sur le compagnon qu'on a déjà. Renvoie l'adresse de la page. */
export function edit(mine: Mine): string {
  Object.assign(state, { editing: true, name: mine.name, nature: mine.nature });
  const { text, photo } = mine.look;
  if (!photo) return `atelier/${text}`;
  const clothes = text.split(';').filter((part) => !part.startsWith('skin=')).join(';');
  state.photo = { canvas: photo.image, face: null, head: photo, framing: null, clothes, cut: true };
  return 'atelier/photo';
}

>>>>>>> ancien-compagnon
/** `who` vaut « photo », l'identifiant d'un personnage, ou l'apparence complète d'un avatar de l'atelier. */
export function lookOf(who: string): Look | null {
  if (who === 'photo') return photoLook();
  if (who.includes('=')) return { text: who };
  return findCharacter(who)?.look ?? null;
}
