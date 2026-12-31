/** Éclaircit (amount > 0) ou assombrit (amount < 0) une couleur #rrggbb. */
export function shade(hex: string, amount: number): string {
  const target = amount > 0 ? 255 : 0;
  const p = Math.abs(amount);
  const channel = (at: number) => {
    const v = parseInt(hex.slice(at, at + 2), 16);
    return Math.round(v + (target - v) * p).toString(16).padStart(2, '0');
  };
  return `#${channel(1)}${channel(3)}${channel(5)}`;
}

export const toHex = (r: number, g: number, b: number): string =>
  '#' + [r, g, b].map((v) => Math.round(Math.min(255, Math.max(0, v))).toString(16).padStart(2, '0')).join('');
