// Où sont gardées les tenues de la garde-robe.
import { inApp, sendOutfits } from './app';
import { readOutfits } from './outfits';
import { state } from './state';

const KEY = 'gribouille-tenues';

/** Dans l'application, c'est elle qui les garde, et son menu les montre aussi. Sur le site, c'est le navigateur. */
export function loadOutfits(): void {
  if (inApp) return;
  try {
    state.outfits = readOutfits((localStorage.getItem(KEY) ?? '').split('\n'));
  } catch {
    // Stockage bloqué : la garde-robe durera le temps de la visite.
  }
}
export function saveOutfits(outfits: string[]): void {
  state.outfits = outfits;
  if (inApp) return sendOutfits(outfits);
  try {
    localStorage.setItem(KEY, outfits.join('\n'));
  } catch {
    // Tant pis.
  }
}
