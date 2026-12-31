// Remplace l'icône provisoire du .exe (voir companion/res/make_icon.py) par le visage du compagnon.

export const ICON_SIZES = [256, 64, 48, 32, 16];

/** Position du bitmap provisoire de cette taille, ou -1. */
export function findIcon(exe: Uint8Array, size: number): number {
  const marker = [0x47, 0x52, 0x49, size & 0xff];
  const matches = (at: number) => {
    // Trois lignes de motif d'affilée : impossible à confondre avec du code.
    for (let i = 0; i < size * 4 * 3; i++) if (exe[at + i] !== marker[i % 4]) return false;
    return true;
  };
  for (let at = exe.indexOf(0x47); at !== -1; at = exe.indexOf(0x47, at + 1)) if (matches(at)) return at;
  return -1;
}

/** `rgba` : pixels de haut en bas, comme ImageData. Modifie `exe` sur place. */
export function writeIcon(exe: Uint8Array, size: number, rgba: Uint8ClampedArray): boolean {
  const at = findIcon(exe, size);
  if (at === -1) return false;
  for (let y = 0; y < size; y++) {
    for (let x = 0; x < size; x++) {
      const from = (y * size + x) * 4;
      const to = at + ((size - 1 - y) * size + x) * 4; // un bitmap Windows commence par la ligne du bas
      exe[to] = rgba[from + 2]!;
      exe[to + 1] = rgba[from + 1]!;
      exe[to + 2] = rgba[from]!;
      exe[to + 3] = rgba[from + 3]!;
    }
  }
  return true;
}

/** La somme de contrôle du fichier ne vaut plus rien une fois l'icône changée : zéro veut dire « non calculée ». */
export function clearChecksum(exe: Uint8Array): void {
  const view = new DataView(exe.buffer, exe.byteOffset, exe.byteLength);
  view.setUint32(view.getUint32(0x3c, true) + 24 + 64, 0, true);
}
