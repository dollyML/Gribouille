// Ce que la personne a choisi. Un personnage se retrouve par son adresse ; une photo reste en mémoire seulement.
import { findCharacter } from './data/characters';
import { CLOTHES, COLORS, dress } from './data/clothes';
import type { Look, PhotoHead } from './draw/look';
import type { Face, Framing } from './photo/vision';

export interface PhotoState {
  canvas: HTMLCanvasElement;
  face: Face | null;
  head: PhotoHead | null;
  framing: Framing | null;
  clothes: number;
  color: number;
}

export const state: { photo: PhotoState | null; name: string } = { photo: null, name: '' };

export function photoLook(): Look | null {
  const { photo } = state;
  if (!photo?.head) return null;
  const clothes = CLOTHES[photo.clothes]!;
  return { skin: photo.head.skin, photo: photo.head, ...dress(clothes, COLORS[photo.color]!.value) };
}

/** `who` vaut « photo » ou l'identifiant d'un personnage. */
export function lookOf(who: string): Look | null {
  return who === 'photo' ? photoLook() : (findCharacter(who)?.look ?? null);
}
