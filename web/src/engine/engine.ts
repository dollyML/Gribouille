// Le moteur C++ de engine/, compilé en WebAssembly : le même dessin et la même vie que dans l'application Windows.
import { type Look, type PhotoHead, engineText } from '../look';
import wasmUrl from './engine.wasm?url';

// Dans l'ordre de engine/brain.h et engine/words.h.
const ASKS = ['hug', 'compliment', 'console', 'scold', 'ball', 'dance', 'juggle', 'read', 'draw', 'highfive', 'flip', 'nap', 'wake', 'blanket', 'hello', 'music'] as const;
const SNACKS = ['cookie', 'coffee', 'apple', 'melon', 'icecream', 'candy'] as const;
export const NATURES = ['shy', 'lively', 'lazy', 'drama'] as const;
const SKIES = ['unknown', 'clear', 'cloudy', 'rain', 'snow'] as const;
export const MOODS = ['fine', 'happy', 'sad', 'angry', 'shy'] as const;
const STILLS = ['sitting', 'standing', 'happy', 'head'] as const;
export type Ask = (typeof ASKS)[number];
export type Snack = (typeof SNACKS)[number];
export type Nature = (typeof NATURES)[number];
export type Still = (typeof STILLS)[number];

export interface World {
  /** En secondes. */
  now: number;
  left: number;
  right: number;
  home: number;
  cursor: { x: number; y: number } | null;
  idle: number;
  date: Date;
  battery: number;
  charging: boolean;
  sky: (typeof SKIES)[number];
  celsius: number | null;
  seasonal: boolean;
}
export interface Life {
  x: number;
  height: number;
  sunk: number;
  says: number;
  gone: boolean;
  moved: boolean;
  level: number;
  mood: (typeof MOODS)[number];
  asleep: boolean;
  blanket: boolean;
  away: boolean;
}

interface Exports {
  memory: WebAssembly.Memory;
  _initialize(): void;
  shared(): number;
  text_buffer(size: number): number;
  puppet_new(): number;
  puppet_free(p: number): void;
  puppet_look(p: number): void;
  puppet_photo(p: number, width: number, height: number): number;
  puppet_wake(p: number, nature: number, seed: number): void;
  puppet_update(p: number): void;
  puppet_press(p: number, x: number, y: number): void;
  puppet_move(p: number, x: number, y: number): void;
  puppet_release(p: number): void;
  puppet_ask(p: number, what: number): void;
  puppet_feed(p: number, snack: number): void;
  puppet_leave(p: number): void;
  puppet_draw(p: number, width: number, height: number, scale: number, ox: number, oy: number): number;
  puppet_still(p: number, kind: number, width: number, height: number, scale: number, ox: number, oy: number, reveal: number, boil: number): number;
  say(what: number, french: number, turn: number): number;
}

let engine: Exports;

export async function startEngine(bytes?: BufferSource): Promise<void> {
  const source = bytes ?? (await fetch(wasmUrl).then((r) => (r.ok ? r.arrayBuffer() : Promise.reject(new Error(`moteur : ${r.status}`)))));
  // Le moteur n'écrit nulle part : ces trois fonctions de la bibliothèque C ne servent jamais.
  const unused = () => 0;
  const { instance } = await WebAssembly.instantiate(source as BufferSource, { wasi_snapshot_preview1: { fd_close: unused, fd_seek: unused, fd_write: unused } });
  engine = instance.exports as unknown as Exports;
  engine._initialize();
}

function give(text: string): void {
  const bytes = new TextEncoder().encode(text);
  new Uint8Array(engine.memory.buffer, engine.text_buffer(bytes.length), bytes.length).set(bytes);
}
const shared = (): Float32Array => new Float32Array(engine.memory.buffer, engine.shared(), 32);

function giveWorld(w: World): void {
  const days = Math.floor(w.now / 86400);
  shared().set([days, w.now - days * 86400, w.left, w.right, w.home, w.cursor?.x ?? 0, w.cursor?.y ?? 0, w.cursor ? 1 : 0, w.idle,
    w.date.getHours() * 60 + w.date.getMinutes(), w.date.getMonth() + 1, w.date.getDate(), w.battery, w.charging ? 1 : 0, SKIES.indexOf(w.sky), w.celsius ?? 1000, w.seasonal ? 1 : 0]);
}

/** La photo réduite à ce qu'il faut, pour ne pas la relire à chaque dessin. */
const reduced = new WeakMap<PhotoHead, ImageData>();
export const PHOTO_SIDE = 300;
export function photoPixels(photo: PhotoHead): ImageData {
  const known = reduced.get(photo);
  if (known) return known;
  const k = Math.min(1, PHOTO_SIDE / Math.max(photo.image.width, photo.image.height));
  const canvas = document.createElement('canvas');
  canvas.width = Math.round(photo.image.width * k);
  canvas.height = Math.round(photo.image.height * k);
  const ctx = canvas.getContext('2d')!;
  ctx.imageSmoothingQuality = 'high';
  ctx.drawImage(photo.image, 0, 0, canvas.width, canvas.height);
  const pixels = ctx.getImageData(0, 0, canvas.width, canvas.height);
  reduced.set(photo, pixels);
  return pixels;
}

const lost = new FinalizationRegistry<number>((handle) => engine.puppet_free(handle));

export class Puppet {
  private readonly handle = engine.puppet_new();

  constructor(look: Look) {
    lost.register(this, this.handle);
    this.setLook(look);
  }
  setLook(look: Look): void {
    if (look.photo) {
      const { data, width, height } = photoPixels(look.photo);
      const at = engine.puppet_photo(this.handle, width, height);
      new Uint8Array(engine.memory.buffer, at, data.length).set(data);
    }
    give(engineText(look));
    engine.puppet_look(this.handle);
  }
  wake(nature: Nature, seed: number, world: World, memory = ''): void {
    give(memory);
    giveWorld(world);
    engine.puppet_wake(this.handle, NATURES.indexOf(nature), seed);
  }
  update(world: World): Life {
    giveWorld(world);
    engine.puppet_update(this.handle);
    const s = shared();
    return {
      x: s[0]!, height: s[1]!, sunk: s[2]!, says: s[3]!, gone: s[4] === 1, moved: s[5] === 1, level: s[6]!, mood: MOODS[s[8]!]!, asleep: s[9] === 1, blanket: s[11]! > 0.5, away: s[12] === 1,
    };
  }
  press = (x: number, y: number): void => engine.puppet_press(this.handle, x, y);
  move = (x: number, y: number): void => engine.puppet_move(this.handle, x, y);
  release = (): void => engine.puppet_release(this.handle);
  ask = (what: Ask): void => engine.puppet_ask(this.handle, ASKS.indexOf(what));
  feed = (snack: Snack): void => engine.puppet_feed(this.handle, SNACKS.indexOf(snack));
  leave = (): void => engine.puppet_leave(this.handle);

  /** L'origine du dessin (le bord de la barre des tâches) est en (ox, oy), en pixels. */
  draw(width: number, height: number, scale: number, ox: number, oy: number): ImageData {
    return pixels(engine.puppet_draw(this.handle, width, height, scale, ox, oy), width, height);
  }
  still(kind: Still, width: number, height: number, scale: number, ox: number, oy: number, reveal = 1, boil = 0): ImageData {
    return pixels(engine.puppet_still(this.handle, STILLS.indexOf(kind), width, height, scale, ox, oy, reveal, boil), width, height);
  }
}

function pixels(at: number, width: number, height: number): ImageData {
  const image = new ImageData(width, height);
  image.data.set(new Uint8Array(engine.memory.buffer, at, width * height * 4));
  return image;
}

/** Ce qu'il dit. `turn` choisit une variante. */
export function phrase(says: number, french: boolean, turn: number): string {
  const at = engine.say(says, french ? 1 : 0, turn);
  const bytes = new Uint8Array(engine.memory.buffer, at);
  return new TextDecoder().decode(bytes.subarray(0, bytes.indexOf(0)));
}
