// La garde-robe : des tenues gardées, la dernière portée en premier. Les mêmes règles que companion/src/core/outfit.cpp.
import { WORN } from './data/wardrobe';
import { type Parts, readParts, writeParts } from './look';

export const MOST = 60;

/** Ce qu'il porte, sans son corps, son visage ni ses cheveux. */
export function outfitOf(parts: Parts): string {
  const worn: Parts = {};
  for (const slot of WORN) if (parts[slot]) Object.assign(worn, { [slot]: parts[slot] });
  return writeParts(worn);
}

export const readOutfits = (lines: string[]): string[] => [...new Set(lines.map((line) => outfitOf(readParts(line))).filter(Boolean))].slice(0, MOST);

/** La range en premier, sans doublon. */
export const keepOutfit = (outfits: string[], outfit: string): string[] => (outfit ? [outfit, ...outfits.filter((one) => one !== outfit)].slice(0, MOST) : outfits);
