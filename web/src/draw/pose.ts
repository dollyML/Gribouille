// Les mouvements. Chaque animation est une fonction du temps (0 à 1) vers une pose ;
// le site et le .exe utilisent les mêmes, donc l'aperçu montre exactement ce qu'on reçoit.
import type { Pt } from './pen';

export type AnimName =
  | 'hello' | 'idle' | 'blink' | 'look' | 'annoyed' | 'sulk' | 'happy' | 'doze' | 'sleep' | 'wake' | 'held' | 'bye';

export interface Pose {
  /** Décalage de tout le corps, et écrasement par rapport au sol. */
  x: number;
  y: number;
  squash: number;
  lean: number;
  head: { x: number; y: number; rot: number; scale: number; behind: boolean };
  body: { height: number };
  hands: [Pt, Pt];
  feet: [Pt, Pt];
  footSize: number;
  eyes: { open: number; x: number; y: number };
  brow: number;
  mouth: 'smile' | 'happy' | 'flat' | 'grump' | 'o' | 'sleep' | 'yawn';
  puff: number;
  /** Yeux fermés de plaisir, et cœurs qui montent (-1 : aucun). */
  joy: number;
  hearts: number;
  zzz: number;
  anger: number;
  surprise: number;
  dust: number;
  hidden: boolean;
}

export const rest = (): Pose => ({
  x: 0,
  y: 0,
  squash: 1,
  lean: 0,
  head: { x: 70, y: 60, rot: 0, scale: 1, behind: false },
  body: { height: 1 },
  hands: [[43, 124], [97, 124]],
  feet: [[47, 136], [93, 136]],
  footSize: 1,
  eyes: { open: 1, x: 0, y: 0 },
  brow: 0,
  mouth: 'smile',
  puff: 0,
  joy: 0,
  hearts: -1,
  zzz: -1,
  anger: 0,
  surprise: 0,
  dust: -1,
  hidden: false,
});

const TAU = Math.PI * 2;
const clamp = (v: number) => Math.min(1, Math.max(0, v));
/** Avancement de `t` entre a et b, adouci. */
const ease = (t: number, a: number, b: number) => {
  const p = clamp((t - a) / (b - a));
  return p * p * (3 - 2 * p);
};
/** Monte entre a et b, redescend entre c et d. */
const pulse = (t: number, a: number, b: number, c: number, d: number) => ease(t, a, b) * (1 - ease(t, c, d));
const mix = (a: number, b: number, p: number) => a + (b - a) * p;
const mixPt = (a: Pt, b: Pt, p: number): Pt => [mix(a[0], b[0], p), mix(a[1], b[1], p)];
/** Dépasse la cible puis revient, comme un ressort. */
const spring = (t: number, a: number, b: number) => {
  const p = clamp((t - a) / (b - a));
  return p === 0 || p === 1 ? p : 1 - Math.exp(-6 * p) * Math.cos(p * 11);
};

function breathe(p: Pose, t: number, depth = 1): void {
  const b = Math.sin(t * TAU) * depth;
  p.squash = 1 + b * 0.012;
  p.head.y += b * -0.9;
  p.hands = [[p.hands[0][0] - b * 0.5, p.hands[0][1]], [p.hands[1][0] + b * 0.5, p.hands[1][1]]];
}

function asleep(p: Pose): void {
  p.head.y += 6;
  p.head.x -= 3;
  p.head.rot = -0.2;
  p.eyes.open = 0;
  p.mouth = 'sleep';
}

const anims: Record<AnimName, { frames: number; fps: number; pose: (t: number, p: Pose) => void }> = {
  // Il surgit de derrière la barre des tâches, puis salue de la main.
  hello: {
    frames: 48,
    fps: 24,
    pose(t, p) {
      const up = spring(t, 0.02, 0.36);
      p.y = 130 * (1 - up);
      p.squash = 1 + 0.5 * (up - 1) * (up > 0.8 ? 1 : 0);
      const wave = pulse(t, 0.3, 0.42, 0.86, 1);
      p.hands[1] = mixPt([97, 124], [112 + Math.sin(t * TAU * 5) * 6, 84], wave);
      p.head.rot = 0.07 * wave;
      p.mouth = t < 0.2 ? 'o' : 'happy';
      p.eyes.open = 1 - pulse(t, 0.5, 0.54, 0.58, 0.62);
    },
  },
  idle: { frames: 24, fps: 12, pose: (t, p) => breathe(p, t) },
  blink: {
    frames: 24,
    fps: 12,
    pose(t, p) {
      breathe(p, t);
      p.eyes.open = 1 - pulse(t, 0.4, 0.47, 0.5, 0.58);
    },
  },
  look: {
    frames: 36,
    fps: 12,
    pose(t, p) {
      breathe(p, t);
      const left = pulse(t, 0.08, 0.18, 0.4, 0.48);
      const right = pulse(t, 0.5, 0.6, 0.82, 0.94);
      p.eyes.x = right - left;
      p.head.rot = (right - left) * 0.06;
      p.head.x += (right - left) * 2;
      p.eyes.open = 1 - pulse(t, 0.44, 0.47, 0.49, 0.53);
    },
  },
  // Il sursaute, secoue la tête, les poings serrés.
  annoyed: {
    frames: 36,
    fps: 24,
    pose(t, p) {
      const on = pulse(t, 0, 0.12, 0.84, 1);
      p.squash = 1 + 0.1 * Math.sin(clamp(t / 0.25) * Math.PI);
      p.head.x += Math.sin(t * TAU * 4.5) * 4.5 * pulse(t, 0.14, 0.24, 0.55, 0.75);
      p.head.rot = Math.sin(t * TAU * 4.5) * 0.07 * pulse(t, 0.14, 0.24, 0.55, 0.75);
      p.brow = on;
      p.mouth = on > 0.3 ? 'grump' : 'flat';
      p.puff = on;
      p.anger = pulse(t, 0.1, 0.22, 0.8, 0.95);
      const shake = Math.sin(t * TAU * 9) * 1.6 * on;
      p.hands = [mixPt([43, 124], [36, 108 + shake], on), mixPt([97, 124], [104, 108 - shake], on)];
    },
  },
  // Il croise les bras et tourne la tête.
  sulk: {
    frames: 48,
    fps: 16,
    pose(t, p) {
      const on = pulse(t, 0, 0.1, 0.9, 1);
      breathe(p, t, 1.6 * on);
      p.brow = on;
      p.eyes.open = 1 - 0.95 * pulse(t, 0.04, 0.12, 0.62, 0.68) - 0.95 * pulse(t, 0.76, 0.8, 0.9, 0.95);
      p.eyes.x = -1.2 * pulse(t, 0.6, 0.66, 0.76, 0.8);
      p.head.x += 5 * on;
      p.head.rot = 0.16 * on;
      p.mouth = on > 0.3 ? 'grump' : 'flat';
      p.puff = on;
      p.anger = pulse(t, 0.05, 0.12, 0.4, 0.55);
      p.hands = [mixPt([43, 124], [82, 114], on), mixPt([97, 124], [58, 117], on)];
    },
  },
  // Une caresse : il se dandine, les yeux fermés, et des cœurs montent.
  happy: {
    frames: 40,
    fps: 16,
    pose(t, p) {
      const on = pulse(t, 0, 0.1, 0.88, 1);
      const sway = Math.sin(t * TAU * 2) * on;
      p.squash = 1 + 0.03 * Math.abs(sway);
      p.head.x += sway * 3.5;
      p.head.y -= 1.5 * Math.abs(sway);
      p.head.rot = sway * 0.12;
      p.joy = on;
      p.eyes.open = 1 - on;
      p.mouth = on > 0.3 ? 'happy' : 'smile';
      p.hands = [mixPt([43, 124], [55, 112], on), mixPt([97, 124], [85, 112], on)];
      p.hearts = t;
    },
  },
  doze: {
    frames: 24,
    fps: 12,
    pose(t, p) {
      const yawn = pulse(t, 0.05, 0.2, 0.45, 0.58);
      const down = ease(t, 0.55, 1);
      const nod = pulse(t, 0.62, 0.72, 0.74, 0.8);
      p.mouth = yawn > 0.3 ? 'yawn' : t > 0.5 ? 'sleep' : 'smile';
      p.hands[1] = mixPt([97, 124], [84, 90], yawn);
      p.eyes.open = mix(1 - yawn * 0.9, 0, ease(t, 0.5, 0.7));
      p.head.y += -3 * yawn + 6 * down - 3 * nod;
      p.head.x -= 3 * down;
      p.head.rot = -0.2 * down;
    },
  },
  sleep: {
    frames: 36,
    fps: 12,
    pose(t, p) {
      asleep(p);
      breathe(p, t, 1.8);
      p.zzz = t;
    },
  },
  wake: {
    frames: 24,
    fps: 24,
    pose(t, p) {
      const up = spring(t, 0.05, 0.7);
      p.head.y += 6 * (1 - up);
      p.head.x -= 3 * (1 - up);
      p.head.rot = -0.2 * (1 - up);
      p.eyes.open = t < 0.08 ? 0 : 1 - pulse(t, 0.6, 0.66, 0.7, 0.78);
      p.mouth = t < 0.6 ? 'o' : 'smile';
      p.surprise = pulse(t, 0.05, 0.15, 0.5, 0.7);
      p.squash = 1 + 0.07 * Math.sin(clamp(t / 0.4) * Math.PI);
    },
  },
  // Porté par la souris : bras en l'air, pieds qui gigotent.
  held: {
    frames: 12,
    fps: 12,
    pose(t, p) {
      const s = Math.sin(t * TAU);
      p.y = -9 + s;
      p.hands = [[34, 84 + s * 3], [106, 84 - s * 3]];
      p.feet = [[47 + s * 2, 138], [93 + s * 2, 138]];
      p.mouth = 'o';
      p.head.rot = s * 0.03;
    },
  },
  // Il salue, bascule en arrière, les pieds en l'air, et disparaît derrière la barre des tâches.
  bye: {
    frames: 60,
    fps: 24,
    pose(t, p) {
      const wave = pulse(t, 0.02, 0.1, 0.3, 0.38);
      const tilt = ease(t, 0.4, 0.58);
      const legs = spring(t, 0.44, 0.7);
      const sink = clamp((t - 0.72) / 0.18);
      p.mouth = t < 0.36 ? 'happy' : 'o';
      p.surprise = pulse(t, 0.38, 0.42, 0.5, 0.56);
      p.hands = [
        mixPt([43, 124], [30, 100 + Math.sin(t * 60) * 4], ease(t, 0.38, 0.46)),
        mixPt(mixPt([97, 124], [112 + Math.sin(t * TAU * 8) * 6, 84], wave), [110, 100 - Math.sin(t * 60) * 4], ease(t, 0.38, 0.46)),
      ];
      // Vu de face, tomber en arrière raccourcit le corps et cache la tête derrière.
      p.head.y = 60 - 5 * pulse(t, 0.36, 0.42, 0.44, 0.5) + 58 * tilt;
      p.head.scale = 1 - 0.22 * tilt;
      p.head.behind = tilt > 0.35;
      p.body.height = 1 - 0.55 * tilt;
      const kick = Math.sin(t * TAU * 7) * 3 * pulse(t, 0.55, 0.62, 0.9, 1);
      p.feet = [mixPt([47, 136], [53, 104 + kick], legs), mixPt([93, 136], [87, 104 - kick], legs)];
      p.footSize = 1 + 0.18 * legs;
      p.y = sink * sink * 74;
      p.dust = t > 0.86 ? (t - 0.86) / 0.14 : -1;
      p.hidden = sink >= 1;
    },
  },
};

export const ANIM_NAMES = Object.keys(anims) as AnimName[];
export const animInfo = (name: AnimName) => ({ frames: anims[name].frames, fps: anims[name].fps });
export const animMs = (name: AnimName) => (anims[name].frames / anims[name].fps) * 1000;

/** Pose à l'instant t (0 à 1) de l'animation. */
export function poseAt(name: AnimName, t: number): Pose {
  const pose = rest();
  anims[name].pose(t, pose);
  return pose;
}
