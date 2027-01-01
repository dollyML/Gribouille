// Ce que la personne a choisi. Un personnage ou un avatar se retrouve par son adresse ; une photo reste en mémoire seulement.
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
}

export const state: { photo: PhotoState | null; name: string; nature: string } = { photo: null, name: '', nature: '' };

export const FIRST_CLOTHES = outfitIn(OUTFITS[0]!, '3f8ae0');

export function photoLook(): Look | null {
  const { photo } = state;
  if (!photo?.head) return null;
  return { text: `skin=${photo.head.skin.slice(1)};${photo.clothes}`, photo: photo.head };
}

/** `who` vaut « photo », l'identifiant d'un personnage, ou l'apparence complète d'un avatar de l'atelier. */
export function lookOf(who: string): Look | null {
  if (who === 'photo') return photoLook();
  if (who.includes('=')) return { text: who };
  return findCharacter(who)?.look ?? null;
}
