// À quoi ressemble un compagnon : une ligne de texte, la même que dans engine/look.h.
// « skin=fbdcc4;hair=spiky,3f3566;hat=band,e5243b »

export const SLOTS = ['body', 'skin', 'face', 'eyes', 'brows', 'mouth', 'hair', 'beard', 'hat', 'glasses', 'mark', 'ears', 'top', 'pattern', 'number', 'gloves', 'bottom', 'shoes', 'neck', 'back', 'hand'] as const;
export type Slot = (typeof SLOTS)[number];

/** Un morceau : son style, puis une ou deux couleurs sans « # ». */
export type Part = [style: string, main?: string, second?: string];
export type Parts = Partial<Record<Exclude<Slot, 'mark'>, Part>> & { mark?: Part[] };

/** La tête découpée dans une photo. Les positions sont en fraction de l'image. */
export interface PhotoHead {
  image: HTMLCanvasElement;
  skin: string;
  eyes: { x: number; y: number }[];
}

export interface Look {
  text: string;
  photo?: PhotoHead;
}

export function readParts(text: string): Parts {
  const parts: Parts = {};
  for (const piece of text.split(';')) {
    const [slot = '', value = ''] = piece.split('=');
    if (!SLOTS.includes(slot as Slot) || !/^[a-z0-9]+(,[0-9a-f]{6}){0,2}$/i.test(value)) continue;
    const part = value.split(',') as Part;
    if (slot === 'mark') (parts.mark ??= []).length < 3 && parts.mark!.push(part);
    else parts[slot as Exclude<Slot, 'mark'>] = part;
  }
  return parts;
}

export function writeParts(parts: Parts): string {
  return SLOTS.flatMap((slot) => {
    const all = slot === 'mark' ? (parts.mark ?? []) : parts[slot] ? [parts[slot]] : [];
    return all.map((part) => `${slot}=${part.filter(Boolean).join(',')}`);
  }).join(';');
}

/** Le texte complet, avec la place des yeux quand c'est une photo. */
export function engineText({ text, photo }: Look): string {
  if (!photo) return text;
  const at = (v: number) => String(Math.round(Math.min(1, Math.max(0, v)) * 9999)).padStart(4, '0');
  const eyes = photo.eyes.length === 2 ? photo.eyes.flatMap((e) => [at(e.x), at(e.y)]).join(',') : '';
  return `${text};photo=${eyes}`;
}
