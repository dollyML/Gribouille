// Le moteur C++ de engine/, compilé en WebAssembly : le même dessin et la même vie que dans l'application Windows.
import { type Look, type PhotoHead, engineText } from '../look';
import wasmUrl from './engine.wasm?url';

// Dans l'ordre de engine/brain.h : les tests comparent les listes.
export const ASKS = ['hug', 'compliment', 'console', 'scold', 'ball', 'dance', 'juggle', 'read', 'draw', 'highfive', 'flip', 'nap', 'wake', 'blanket', 'hello', 'music', 'climb', 'praise',
  'bubbles', 'moonwalk', 'magic', 'spin', 'float', 'jig', 'unwrap', 'inspect', 'tidy', 'hush', 'wipe', 'study', 'petlove', 'petfeed', 'petplay', 'pettrick'] as const;
const SNACKS = ['cookie', 'coffee', 'apple', 'melon', 'icecream', 'candy'] as const;
export const NATURES = ['shy', 'lively', 'lazy', 'drama'] as const;
const SKIES = ['unknown', 'clear', 'cloudy', 'rain', 'snow'] as const;
export const MOODS = ['fine', 'happy', 'sad', 'angry', 'shy'] as const;
const STILLS = ['sitting', 'standing', 'happy', 'head'] as const;
export const APPS = ['none', 'code', 'film', 'game', 'draw', 'write', 'call'] as const;
/** Dans l'ordre de engine/critter.h. */
export const SPECIES = ['cat', 'dog', 'rabbit', 'hamster', 'fox', 'panda', 'penguin', 'owl', 'turtle', 'axolotl', 'unicorn', 'dragon'] as const;
export const ACTS = ['sit', 'swing', 'look', 'yawn', 'hum', 'wave', 'annoyed', 'sulk', 'petted', 'hug', 'shy', 'sad', 'scolded', 'happy', 'cheer', 'eat', 'drink', 'refuse', 'read', 'draw', 'juggle',
  'ball', 'battery', 'relief', 'shiver', 'hot', 'startle', 'blanket', 'nap', 'bed', 'wakeup', 'stand', 'stretch', 'dance', 'highfive', 'flip', 'walk', 'run', 'show', 'find',
  'popup', 'faint', 'held', 'air', 'dizzy', 'grumble', 'butterfly', 'gasp', 'bye', 'music', 'groove', 'work', 'climb', 'leap', 'glide', 'cling',
  'bubbles', 'moonwalk', 'magic', 'spin', 'float', 'ring', 'cuddle', 'habit', 'habitup', 'jig', 'beckon', 'duo', 'duoup'] as const;
const GESTURES = ['rest', 'look', 'groom', 'nap', 'eat', 'love', 'play', 'trick', 'bigtrick'] as const;
export type Ask = (typeof ASKS)[number];
export type Snack = (typeof SNACKS)[number];
export type Nature = (typeof NATURES)[number];
export type Still = (typeof STILLS)[number];
export type App = (typeof APPS)[number];
export type Act = (typeof ACTS)[number];
export type Species = (typeof SPECIES)[number];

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
  /** Le dessus d'une fenêtre, au-dessus du bord. `wall` : elle descend jusqu'à la barre, il peut l'escalader. */
  ledge?: { left: number; right: number; height: number; wall: boolean } | undefined;
  /** La musique de l'ordinateur : combien de temps ont été battus, et la durée d'un temps. */
  music?: { beat: number; tempo: number } | undefined;
  app?: App | undefined;
  ringing?: boolean | undefined;
  studying?: boolean | undefined;
}
/** Un jour comme un autre, sans souris ni musique. */
export const calmWorld = (): World => ({
  now: performance.now() / 1000, left: 0, right: 1000, home: 500, cursor: null, idle: 0, date: new Date(), battery: -1, charging: false, sky: 'unknown', celsius: null, seasonal: false,
});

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
  doing: Act;
  /** Son animal, par rapport à lui. */
  pet: { x: number; y: number } | null;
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
  puppet_adopt(p: number, species: number): void;
  puppet_dress_pet(p: number): void;
  puppet_draw(p: number, width: number, height: number, scale: number, ox: number, oy: number): number;
  puppet_still(p: number, kind: number, width: number, height: number, scale: number, ox: number, oy: number, reveal: number, boil: number): number;
  beast_new(species: number, seed: number): number;
  beast_free(b: number): void;
  beast_dress(b: number): void;
  beast_play(b: number, what: number, seconds: number): void;
  beast_draw(b: number, step: number, width: number, height: number, scale: number, ox: number, oy: number): number;
  beast_name(species: number, french: number): number;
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
    w.date.getHours() * 60 + w.date.getMinutes(), w.date.getMonth() + 1, w.date.getDate(), w.battery, w.charging ? 1 : 0, SKIES.indexOf(w.sky), w.celsius ?? 1000, w.seasonal ? 1 : 0,
    w.ledge ? 1 : 0, w.ledge?.left ?? 0, w.ledge?.right ?? 0, w.ledge?.height ?? 0, w.ledge?.wall ? 1 : 0,
    w.music ? 1 : 0, w.music?.beat ?? 0, w.music?.tempo ?? 0.5, APPS.indexOf(w.app ?? 'none'), w.ringing ? 1 : 0, w.studying ? 1 : 0]);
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
      doing: ACTS[s[10]!]!, pet: s[14] === 1 ? { x: s[15]!, y: s[16]! } : null,
    };
  }
  press = (x: number, y: number): void => engine.puppet_press(this.handle, x, y);
  move = (x: number, y: number): void => engine.puppet_move(this.handle, x, y);
  release = (): void => engine.puppet_release(this.handle);
  ask = (what: Ask): void => engine.puppet_ask(this.handle, ASKS.indexOf(what));
  feed = (snack: Snack): void => engine.puppet_feed(this.handle, SNACKS.indexOf(snack));
  leave = (): void => engine.puppet_leave(this.handle);
  adopt = (species: Species): void => engine.puppet_adopt(this.handle, SPECIES.indexOf(species) + 1);
  dressPet = (): void => engine.puppet_dress_pet(this.handle);

  /** L'origine du dessin (le bord de la barre des tâches) est en (ox, oy), en pixels. */
  draw(width: number, height: number, scale: number, ox: number, oy: number): ImageData {
    return pixels(engine.puppet_draw(this.handle, width, height, scale, ox, oy), width, height);
  }
  still(kind: Still, width: number, height: number, scale: number, ox: number, oy: number, reveal = 1, boil = 0): ImageData {
    return pixels(engine.puppet_still(this.handle, STILLS.indexOf(kind), width, height, scale, ox, oy, reveal, boil), width, height);
  }
}

const lostBeasts = new FinalizationRegistry<number>((handle) => engine.beast_free(handle));

/** Un animal tout seul, comme ceux qu'on adopte dans l'application. */
export class Beast {
  private readonly handle: number;

  constructor(species: Species, seed: number) {
    this.handle = engine.beast_new(SPECIES.indexOf(species) + 1, seed);
    lostBeasts.register(this, this.handle);
  }
  /** Un look tiré au hasard. */
  dress = (): void => engine.beast_dress(this.handle);
  play = (what: (typeof GESTURES)[number], seconds: number): void => engine.beast_play(this.handle, GESTURES.indexOf(what), seconds);
  /** `step` : les secondes passées depuis le dessin d'avant. */
  draw(step: number, width: number, height: number, scale: number, ox: number, oy: number): ImageData {
    return pixels(engine.beast_draw(this.handle, step, width, height, scale, ox, oy), width, height);
  }
}

function pixels(at: number, width: number, height: number): ImageData {
  const image = new ImageData(width, height);
  image.data.set(new Uint8Array(engine.memory.buffer, at, width * height * 4));
  return image;
}

function read(at: number): string {
  const bytes = new Uint8Array(engine.memory.buffer, at);
  return new TextDecoder().decode(bytes.subarray(0, bytes.indexOf(0)));
}
/** Ce qu'il dit. `turn` choisit une variante. */
export const phrase = (says: number, french: boolean, turn: number): string => read(engine.say(says, french ? 1 : 0, turn));
export const speciesName = (species: Species, french: boolean): string => read(engine.beast_name(SPECIES.indexOf(species) + 1, french ? 1 : 0));
