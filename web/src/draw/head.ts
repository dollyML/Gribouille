import { shade } from './color';
import type { Look } from './look';
import { INK, type Path, type Pen, type Pt, blob, curve, ellipse, limb, poly, roundRect } from './pen';
import type { Pose } from './pose';

// Repère de la tête : (0, 0) est le centre du visage, qui mesure 66 × 60.
const FACE: Path = ellipse(0, 0, 33, 30);

/** Ce qui tombe dans le dos (cheveux longs, capuche) : à dessiner avant le corps. */
export function drawHeadBack(pen: Pen, look: Look, pose: Pose): void {
  if (look.photo || look.ghost || look.robot || look.animal) return;
  const { x, y, rot, scale } = pose.head;
  pen.at(x, y, rot, scale, scale, () => {
    hairBehind(pen, look);
    if (look.hat) hatBehind(pen, look.hat);
  });
}

export function drawHead(pen: Pen, look: Look, pose: Pose): void {
  const { x, y, rot, scale } = pose.head;
  pen.at(x, y, rot, scale, scale, () => {
    if (look.photo) return drawPhoto(pen, look, pose);
    if (look.ghost) return drawGhost(pen, look, pose);
    if (look.robot) return drawRobot(pen, look, pose);
    if (look.animal) return drawAnimal(pen, look, pose);

    if (look.hair?.[0] !== 'hijab') {
      for (const side of [-1, 1]) pen.draw(ellipse(side * 32.5, 4, 5, 6.5), { fill: look.skin });
    }
    pen.draw(FACE, { fill: look.skin });
    cheeks(pen, look, pose);
    face(pen, look, pose);
    hairFront(pen, look);
    if (look.hat) hatFront(pen, look.hat);
  });
}

// ————— Visage —————

function face(pen: Pen, look: Look, pose: Pose, offsetY = 0): void {
  const extras = look.extras ?? [];
  if (extras.includes('freckles')) {
    for (const [dx, dy] of [[-19, 10], [-15, 13], [-22, 14], [19, 10], [15, 13], [22, 14]] as const)
      pen.draw(ellipse(dx, dy, 1), { fill: shade(look.skin, -0.35), stroke: null });
  }
  if (extras.includes('makeup')) {
    pen.draw(poly([[-14, -7], [-10, 5], [-14, 17], [-18, 5]]), { fill: '#7a4dff', stroke: null });
    pen.draw(poly([[14, -7], [18, 5], [14, 17], [10, 5]]), { fill: '#ff4f7b', stroke: null });
  }
  if (extras.includes('star')) {
    const points = Array.from({ length: 10 }, (_, i): Pt => {
      const a = (i / 10) * Math.PI * 2 - Math.PI / 2;
      const r = i % 2 ? 4.5 : 11;
      return [13 + Math.cos(a) * r, 4 + Math.sin(a) * r];
    });
    pen.draw(poly(points), { fill: '#ffd23e', width: 1.4 });
  }
  eyes(pen, look, pose, offsetY);
  if (extras.includes('beard')) {
    const color = look.hair?.[1] ?? '#6b4a32';
    pen.draw(blob([[-31, 6], [-22, 11], [-10, 10], [0, 12], [10, 10], [22, 11], [31, 6], [27, 23], [13, 35], [0, 39], [-13, 35], [-27, 23]]), { fill: color });
  }
  if (extras.includes('mask')) {
    pen.draw(blob([[-28, 7], [0, 5], [28, 7], [24, 21], [12, 28], [0, 30], [-12, 28], [-24, 21]]), { fill: look.outfit[1] });
    return;
  }
  mouth(pen, pose, offsetY, extras.includes('beard') ? '#ffffff' : INK);
  if (extras.includes('mustache')) {
    pen.draw(blob([[0, 10], [7, 8.5], [14, 11], [19, 8], [14, 16], [6, 15.5], [0, 13], [-6, 15.5], [-14, 16], [-19, 8], [-14, 11], [-7, 8.5]]), {
      fill: look.hair?.[1] ?? INK,
      width: 1.5,
    });
  }
  if (extras.includes('fangs') && pose.mouth !== 'sleep') {
    for (const dx of [-5, 5]) pen.draw(poly([[dx - 2, 16], [dx + 2, 16], [dx, 21]]), { fill: '#ffffff', width: 1.2 });
  }
}

function cheeks(pen: Pen, look: Look, pose: Pose): void {
  const blush = { fill: pose.puff > 0.3 ? '#f0604f' : mixPink(look.skin), stroke: null };
  const r = 5 + pose.puff * 3;
  for (const side of [-1, 1]) pen.draw(ellipse(side * 21, 12, r, r * 0.7), blush);
}

const mixPink = (skin: string) => {
  const p = (at: number, target: number) => {
    const v = parseInt(skin.slice(at, at + 2), 16);
    return Math.round(v * 0.62 + target * 0.38).toString(16).padStart(2, '0');
  };
  return `#${p(1, 255)}${p(3, 90)}${p(5, 95)}`;
};

function eyes(pen: Pen, look: Look, pose: Pose, dy = 0): void {
  const extras = look.extras ?? [];
  const { open, x, y } = pose.eyes;
  const big = Boolean(look.iris);
  for (const side of [-1, 1]) {
    const cx = side * 13;
    const cy = 3 + dy;
    if (extras.includes('eyepatch') && side === 1) {
      pen.draw(curve([[-20, -24], [5, -8], [32, -3]]), { width: 2.6 });
      pen.draw(blob([[5, -5], [21, -5], [20, 6], [13, 11], [6, 6]]), { fill: INK });
      continue;
    }
    if (open < 0.25) {
      // Yeux fermés : arrondis vers le bas, vers le haut s'il est content, ou serrés quand il est fâché
      const bend = pose.joy > 0.3 ? -5 : pose.brow > 0.4 ? -1.5 : 3;
      pen.draw(curve([[cx - 6, cy + 1], [cx, cy + 1 + bend], [cx + 6, cy + 1]]), { width: 2.6 });
    } else if (big) {
      const h = 9 * open;
      pen.draw(ellipse(cx, cy, 7.2, h), { fill: '#ffffff', width: 2 });
      const eye = ellipse(cx, cy, 7.2, h);
      pen.inside(eye, () => {
        pen.draw(ellipse(cx + x * 2.2, cy + 1 + y, 5.2, 6.8), { fill: look.iris, width: 1.4 });
        pen.draw(ellipse(cx + x * 2.2, cy + 2 + y, 2.6, 3.8), { fill: INK, stroke: null });
        pen.draw(ellipse(cx + x * 2.2 + 2, cy - 2 + y, 1.9), { fill: '#ffffff', stroke: null });
      });
      pen.draw(curve([[cx - 7, cy - h * 0.6], [cx, cy - h - 0.4], [cx + 7, cy - h * 0.6]]), { width: 2.6 });
    } else {
      pen.draw(ellipse(cx + x * 2.6, cy + y, 3.5, 5 * open), { fill: INK, width: 1 });
      pen.draw(ellipse(cx + x * 2.6 + 1.2, cy - 1.8 * open + y, 1.2), { fill: '#ffffff', stroke: null });
    }
  }
  brows(pen, pose, [[-13, 3 + dy], [13, 3 + dy]], big ? 1.15 : 1);
  glasses(pen, look, dy);
}

function brows(pen: Pen, pose: Pose, eyesAt: Pt[], size: number): void {
  if (pose.brow <= 0.1) return;
  eyesAt.forEach(([cx, cy], i) => {
    const side = i === 0 ? -1 : 1;
    const tilt = 4.5 * pose.brow * size;
    pen.draw(curve([[cx + side * 8 * size, cy - 9 * size - tilt], [cx - side * 6 * size, cy - 9 * size + tilt * 0.9]]), { width: 3.6 * size });
  });
}

function glasses(pen: Pen, look: Look, dy: number): void {
  const extras = look.extras ?? [];
  if (extras.includes('glasses')) {
    for (const side of [-1, 1]) pen.draw(roundRect(side * 13 - 10, -6 + dy, 20, 18, 6), { width: 2.4 });
    pen.draw(curve([[-3, 1 + dy], [3, 1 + dy]]), { width: 2.4 });
  }
  if (extras.includes('sunglasses')) {
    pen.draw(curve([[-31, -2], [31, -2]]), { width: 3 });
    for (const side of [-1, 1]) {
      pen.draw(blob([[side * 3, -4], [side * 24, -4], [side * 22, 7], [side * 12, 11], [side * 4, 6]]), { fill: INK });
      pen.draw(curve([[side * 13 - 5, 0], [side * 13 - 1, -2]]), { stroke: '#ffffff', width: 1.8 });
    }
  }
  if (extras.includes('monocle')) {
    pen.draw(ellipse(13, 3, 10), { width: 2.4, stroke: '#d9a520' });
    pen.draw(curve([[22, 8], [27, 18], [25, 28]]), { width: 1.4, stroke: '#d9a520' });
  }
  if (extras.includes('bandage')) {
    pen.at(-2, 9, -0.2, 1, 1, () => pen.draw(roundRect(-8, -3, 16, 6, 2.5), { fill: '#f7d9b0', width: 1.6 }));
  }
}

function mouth(pen: Pen, pose: Pose, dy: number, color: string): void {
  const y = 16 + dy;
  const style = { width: 2.4, stroke: color };
  switch (pose.mouth) {
    case 'smile': pen.draw(curve([[-6, y - 1], [0, y + 3], [6, y - 1]]), style); break;
    case 'happy': pen.draw(blob([[-7, y - 2], [0, y - 1], [7, y - 2], [4, y + 6], [-4, y + 6]]), { fill: '#d8434e', width: 2 }); break;
    case 'flat': pen.draw(curve([[-5, y + 1], [5, y + 1]]), style); break;
    case 'grump': pen.draw(curve([[-7, y + 4], [-2, y], [2, y], [7, y + 4]]), style); break;
    case 'o': pen.draw(ellipse(0, y + 2, 3.6, 4.4), { fill: '#7b2a35', width: 2 }); break;
    case 'yawn': pen.draw(ellipse(0, y + 2, 7, 8), { fill: '#7b2a35', width: 2 }); break;
    case 'sleep': pen.draw(ellipse(0, y + 2, 2.4, 2), { fill: '#7b2a35', width: 1.6 }); break;
  }
}

// ————— Photo —————

/** Rectangle où dessiner la photo pour que la tête ait la bonne taille. */
export function photoBox(photo: NonNullable<Look['photo']>): { x: number; y: number; w: number; h: number } {
  const { width, height } = photo.image;
  const k = Math.min(78 / width, 80 / height);
  const w = width * k;
  const h = height * k;
  return { x: -w / 2, y: 34 - h, w, h };
}

function drawPhoto(pen: Pen, look: Look, pose: Pose): void {
  const photo = look.photo!;
  const box = photoBox(photo);
  pen.image(photo.image, box.x, box.y, box.w, box.h);
  // Les expressions sont gribouillées par-dessus la photo, là où sont les yeux.
  const at = photo.eyes.map((e): Pt => [box.x + e.x * box.w, box.y + e.y * box.h]);
  if (at.length === 2) {
    const [a, b] = at as [Pt, Pt];
    const gap = Math.hypot(b[0] - a[0], b[1] - a[1]);
    const size = gap / 26;
    if (pose.eyes.open < 0.25) {
      for (const [x, y] of at) {
        pen.draw(ellipse(x, y, gap * 0.27, gap * 0.19), { fill: photo.skin, stroke: null });
        pen.draw(curve([[x - gap * 0.23, y], [x, y + gap * (pose.joy > 0.3 ? -0.14 : pose.brow > 0.4 ? -0.04 : 0.11)], [x + gap * 0.23, y]]), { width: 2.6 });
      }
    }
    brows(pen, pose, at, size);
  } else if (pose.eyes.open < 0.25 && pose.mouth === 'sleep') {
    // Pas d'yeux trouvés (un chat, un jouet…) : on lui met un masque de sommeil.
    pen.draw(blob([[-22, -8], [0, -10], [22, -8], [20, 5], [6, 5], [0, 1], [-6, 5], [-20, 5]]), { fill: '#5d7bd6' });
  } else {
    brows(pen, pose, [[-13, 0], [13, 0]], 1.1);
  }
}

// ————— Autres têtes —————

function drawGhost(pen: Pen, look: Look, pose: Pose): void {
  pen.draw(blob([[0, -34], [24, -26], [34, 0], [36, 40], [40, 78], [28, 82], [18, 74], [7, 83], [-6, 75], [-18, 83], [-30, 76], [-39, 80], [-36, 40], [-34, 0], [-24, -26]]), { fill: look.skin });
  cheeks(pen, look, pose);
  face(pen, look, pose);
  if (look.hat) hatFront(pen, look.hat);
}

function drawRobot(pen: Pen, look: Look, pose: Pose): void {
  const [, main, second] = look.outfit;
  pen.draw(curve([[0, -28], [0, -40]]), { width: 3 });
  pen.draw(ellipse(0, -43, 4.5), { fill: pose.brow > 0.4 ? '#e5243b' : second });
  for (const side of [-1, 1]) pen.draw(roundRect(side * 36 - 5, -8, 10, 18, 3), { fill: second });
  pen.draw(roundRect(-33, -29, 66, 58, 13), { fill: main });
  pen.draw(roundRect(-26, -16, 52, 37, 9), { fill: '#27313f' });
  const glow = '#8ff5e4';
  const angry = pose.brow * 4;
  for (const side of [-1, 1]) {
    if (pose.eyes.open < 0.25) pen.draw(curve([[side * 13 - 5, 1], [side * 13 + 5, 1]]), { stroke: glow, width: 3 });
    else
      pen.draw(poly([[side * 13 - 4 + pose.eyes.x * 3, -7 + (side > 0 ? angry : 0)], [side * 13 + 4 + pose.eyes.x * 3, -7 + (side < 0 ? angry : 0)], [side * 13 + 4 + pose.eyes.x * 3, 5], [side * 13 - 4 + pose.eyes.x * 3, 5]]), { fill: glow, stroke: null });
  }
  const m = pose.mouth;
  if (m === 'o' || m === 'yawn') pen.draw(ellipse(0, 13, 4, 3.5), { stroke: glow, width: 2 });
  else pen.draw(curve(m === 'grump' ? [[-7, 15], [0, 11], [7, 15]] : m === 'sleep' || m === 'flat' ? [[-5, 13], [5, 13]] : [[-7, 11], [0, 15], [7, 11]]), { stroke: glow, width: 2.4 });
}

function drawAnimal(pen: Pen, look: Look, pose: Pose): void {
  const fur = look.skin;
  const dark = shade(fur, -0.28);
  const light = shade(fur, 0.6);
  const pink = '#f2a0ad';
  const ears = (shape: (side: number) => Path, inner?: (side: number) => Path, color = fur, innerColor = pink) => {
    for (const side of [-1, 1]) {
      pen.draw(shape(side), { fill: color });
      if (inner) pen.draw(inner(side), { fill: innerColor, stroke: null });
    }
  };
  const pointed = (s: number) => ears((d) => poly([[d * 30, -8], [d * (27 + s), -40 - s], [d * 8, -27]]), (d) => poly([[d * 26, -15], [d * (25 + s * 0.7), -33 - s * 0.7], [d * 13, -26]]));

  switch (look.animal) {
    case 'cat': pointed(0); break;
    case 'fox': pointed(3); break;
    case 'rabbit': ears((d) => ellipse(d * 14, -38, 7.5, 18, d * 0.16), (d) => ellipse(d * 14, -37, 3.6, 13, d * 0.16)); break;
    case 'bear': case 'pig': ears((d) => ellipse(d * 23, -23, 10), (d) => ellipse(d * 23, -23, 5)); break;
    case 'panda': ears((d) => ellipse(d * 23, -24, 10), undefined, INK); break;
    case 'mouse': ears((d) => ellipse(d * 28, -25, 15), (d) => ellipse(d * 28, -25, 9)); break;
    case 'koala': ears((d) => ellipse(d * 33, -13, 14), (d) => ellipse(d * 33, -13, 8)); break;
    case 'lion': {
      const mane = Array.from({ length: 22 }, (_, i): Pt => {
        const a = (i / 22) * Math.PI * 2;
        const r = i % 2 ? 39 : 47;
        return [Math.cos(a) * r, Math.sin(a) * r * 0.93];
      });
      pen.draw(blob(mane), { fill: '#a8561f' });
      ears((d) => ellipse(d * 24, -23, 8), (d) => ellipse(d * 24, -23, 4));
      break;
    }
    case 'frog': ears((d) => ellipse(d * 17, -25, 11)); break;
    default: break;
  }
  pen.draw(FACE, { fill: look.animal === 'panda' ? '#ffffff' : fur });
  if (look.animal === 'dog') ears((d) => blob([[d * 22, -26], [d * 36, -18], [d * 40, 6], [d * 32, 14], [d * 26, 0]]), undefined, dark);
  if (look.animal === 'panda') for (const d of [-1, 1]) pen.draw(ellipse(d * 14, 3, 9.5, 11.5, d * -0.4), { fill: INK, stroke: null });
  if (look.animal === 'fox') for (const d of [-1, 1]) pen.draw(blob([[d * 32, 2], [d * 18, 6], [d * 4, 14], [d * 2, 28], [d * 18, 24], [d * 29, 14]]), { fill: '#ffffff', stroke: null });
  if (look.animal === 'penguin') {
    for (const d of [-1, 1]) pen.draw(ellipse(d * 11, 6, 15, 19), { fill: '#ffffff', stroke: null });
  }
  if (look.animal === 'cat') for (const dx of [-7, 0, 7]) pen.draw(curve([[dx, -28], [dx * 0.8, -19]]), { stroke: dark, width: 3 });

  if (look.animal === 'frog') {
    for (const d of [-1, 1]) {
      pen.draw(ellipse(d * 17, -25, 8), { fill: '#ffffff', width: 1.6 });
      if (pose.eyes.open < 0.25) pen.draw(ellipse(d * 17, -25, 8.5), { fill: fur, width: 2 });
      else pen.draw(ellipse(d * 17 + pose.eyes.x * 2.5, -25, 4), { fill: INK, stroke: null });
    }
    brows(pen, pose, [[-17, -25], [17, -25]], 1);
    cheeks(pen, look, pose);
    pen.draw(curve(pose.mouth === 'grump' ? [[-15, 12], [0, 6], [15, 12]] : pose.mouth === 'sleep' ? [[-8, 8], [8, 8]] : [[-17, 4], [0, 14], [17, 4]]), { width: 2.6 });
    if (look.hat) hatFront(pen, look.hat);
    return;
  }

  cheeks(pen, look, pose);
  const muzzle = look.animal === 'penguin' || look.animal === 'fox' ? null : light;
  if (muzzle && look.animal !== 'pig') pen.draw(ellipse(0, 14, 13, 10), { fill: muzzle, stroke: null });
  if (look.animal === 'panda' && pose.eyes.open >= 0.25) {
    for (const d of [-1, 1]) {
      pen.draw(ellipse(d * 13 + pose.eyes.x * 2, 3, 4, 4.8 * pose.eyes.open), { fill: '#ffffff', stroke: null });
      pen.draw(ellipse(d * 13 + pose.eyes.x * 2.8, 3.4, 2.5, 3.2 * pose.eyes.open), { fill: INK, stroke: null });
    }
    brows(pen, pose, [[-13, 0], [13, 0]], 1);
  } else if (look.animal === 'panda') {
    for (const d of [-1, 1]) pen.draw(curve([[d * 13 - 5, 3], [d * 13, 6], [d * 13 + 5, 3]]), { stroke: '#ffffff', width: 2.4 });
    brows(pen, pose, [[-13, 0], [13, 0]], 1);
  } else {
    eyes(pen, look, pose);
  }
  if (look.animal === 'penguin') {
    pen.draw(blob([[-8, 10], [0, 7], [8, 10], [0, pose.mouth === 'yawn' || pose.mouth === 'o' || pose.mouth === 'happy' ? 21 : 16]]), { fill: '#ff9d2e' });
  } else if (look.animal === 'pig') {
    pen.draw(ellipse(0, 11, 10, 7.5), { fill: shade(fur, -0.12) });
    for (const d of [-1, 1]) pen.draw(ellipse(d * 3.5, 11, 1.6, 2.6), { fill: INK, stroke: null });
    mouth(pen, pose, 6, INK);
  } else {
    const nose = look.animal === 'koala' ? ellipse(0, 7, 6, 8) : blob([[-4.5, 7], [4.5, 7], [0, 12]]);
    pen.draw(nose, { fill: look.animal === 'cat' || look.animal === 'rabbit' || look.animal === 'mouse' ? pink : INK, width: 1.6 });
    mouth(pen, pose, 2, INK);
  }
  if (look.animal === 'cat' || look.animal === 'mouse') {
    for (const d of [-1, 1]) for (const dy of [0, 5]) pen.draw(curve([[d * 22, 11 + dy], [d * 37, 8 + dy * 1.6]]), { width: 1.5 });
  }
  if (look.hat) hatFront(pen, look.hat);
}

// ————— Cheveux —————

function hairBehind(pen: Pen, look: Look): void {
  if (!look.hair) return;
  const [style, color] = look.hair;
  const fill = { fill: color };
  switch (style) {
    case 'bob': pen.draw(blob([[0, -37], [30, -26], [39, 0], [37, 22], [24, 28], [0, 26], [-24, 28], [-37, 22], [-39, 0], [-30, -26]]), fill); break;
    case 'long': pen.draw(blob([[0, -37], [30, -27], [40, 0], [42, 36], [38, 62], [24, 66], [0, 58], [-24, 66], [-38, 62], [-42, 36], [-40, 0], [-30, -27]]), fill); break;
    case 'ponytail': pen.draw(blob([[18, -34], [38, -40], [52, -22], [52, 6], [43, 24], [40, 2], [30, -14]]), fill); break;
    case 'twintails':
      for (const d of [-1, 1]) {
        pen.draw(blob([[d * 28, -22], [d * 46, -28], [d * 58, -4], [d * 56, 28], [d * 46, 46], [d * 44, 22], [d * 34, 0]]), fill);
        pen.draw(ellipse(d * 33, -18, 5), { fill: look.outfit[2] });
      }
      break;
    case 'buns': for (const d of [-1, 1]) pen.draw(ellipse(d * 26, -31, 12), fill); break;
    case 'afro': {
      const puffs = Array.from({ length: 18 }, (_, i): Pt => {
        const a = (i / 18) * Math.PI * 2;
        const r = i % 2 ? 43 : 48;
        return [Math.cos(a) * r, -9 + Math.sin(a) * r * 0.9];
      });
      pen.draw(blob(puffs), fill);
      break;
    }
    case 'dreads':
      for (const x of [-38, -31, 31, 38]) pen.draw(limb([x * 0.8, -16], [x * 1.05, 10], [x, 40 - Math.abs(x) * 0.3], 9, 8), fill);
      break;
    case 'braids':
      for (const d of [-1, 1]) {
        for (let i = 0; i < 4; i++) pen.draw(ellipse(d * (35 + i), 10 + i * 10, 7 - i * 0.5, 6.5), fill);
        pen.draw(ellipse(d * 39, 49, 4), { fill: look.outfit[2] });
      }
      break;
    case 'wild':
      pen.draw(poly([[0, -46], [14, -36], [28, -42], [30, -28], [46, -26], [38, -10], [50, 2], [38, 8], [44, 24], [30, 22], [0, 24], [-30, 22], [-44, 24], [-38, 8], [-50, 2], [-38, -10], [-46, -26], [-30, -28], [-28, -42], [-14, -36]]), fill);
      break;
    case 'hijab':
      pen.draw(blob([[0, -39], [32, -28], [42, 2], [40, 30], [30, 46], [0, 50], [-30, 46], [-40, 30], [-42, 2], [-32, -28]]), fill);
      break;
    default: break;
  }
}

/** Calotte de cheveux : le haut du crâne, avec une frange au choix. */
const cap = (fringe: Pt[], lift = 0): Path =>
  blob([[-35, 2], [-35, -14], [-24, -29 - lift], [0, -36 - lift], [24, -29 - lift], [35, -14], [35, 2], [29, -5], ...fringe, [-29, -5]]);

function hairFront(pen: Pen, look: Look): void {
  if (!look.hair) return;
  const [style, color] = look.hair;
  const fill = { fill: color };
  const shine = () => pen.draw(curve([[-20, -23], [-11, -28], [-2, -30]]), { stroke: shade(color, 0.45), width: 2.4 });
  switch (style) {
    case 'bald': return;
    case 'hijab':
      pen.draw(blob([[0, -38], [31, -27], [38, 2], [30, 25], [12, 34], [0, 36], [-12, 34], [-30, 25], [-38, 2], [-31, -27]]), { fill: undefined, width: 1.4 });
      pen.ctx.save();
      drawRing(pen, color);
      pen.ctx.restore();
      pen.draw(curve([[-28, 26], [-8, 40], [22, 36]]), { stroke: shade(color, -0.2), width: 2 });
      return;
    case 'spiky':
      pen.draw(poly([[-36, 2], [-42, -14], [-33, -16], [-36, -34], [-22, -30], [-16, -46], [-3, -34], [8, -48], [15, -33], [31, -40], [29, -24], [42, -20], [34, -9], [35, 2], [27, -10], [18, -6], [12, -15], [3, -7], [-5, -15], [-13, -6], [-20, -13], [-28, -4]]), fill);
      return;
    case 'mohawk':
      pen.draw(poly([[-8, -26], [-13, -42], [-6, -40], [-4, -54], [4, -44], [11, -53], [11, -38], [17, -38], [9, -25]]), fill);
      return;
    case 'quiff':
      pen.draw(blob([[-34, 0], [-36, -16], [-28, -32], [-8, -45], [18, -46], [33, -36], [30, -26], [35, -14], [34, 0], [28, -11], [12, -18], [-12, -17], [-28, -9]]), fill);
      shine();
      return;
    case 'curly':
      for (const [x, y, r] of [[-31, -8, 9], [31, -8, 9], [-26, -22, 10], [26, -22, 10], [-14, -31, 11], [14, -31, 11], [0, -34, 11], [-8, -21, 9], [8, -21, 9], [-19, -16, 8], [19, -16, 8]] as const)
        pen.draw(ellipse(x, y, r), fill);
      return;
    case 'afro': pen.draw(cap([[16, -17], [0, -19], [-16, -17]]), { ...fill, stroke: null }); return;
    case 'parted': pen.draw(cap([[22, -10], [10, -20], [-8, -26], [-16, -16], [-25, -8]]), fill); shine(); return;
    case 'bob': case 'long': pen.draw(cap([[24, -7], [14, -10], [0, -8], [-14, -10], [-24, -7]], 1), fill); shine(); return;
    case 'braids': case 'ponytail': pen.draw(cap([[20, -13], [4, -22], [-12, -14], [-24, -9]]), fill); shine(); return;
    case 'twintails': pen.draw(cap([[21, -7], [13, -14], [5, -6], [-3, -14], [-12, -6], [-20, -13]]), fill); shine(); return;
    case 'buns': pen.draw(cap([[18, -12], [0, -21], [-18, -12]]), fill); shine(); return;
    case 'dreads':
      pen.draw(cap([[20, -12], [0, -16], [-20, -12]], 2), fill);
      for (const x of [-20, -7, 7, 20]) pen.draw(curve([[x, -14], [x * 0.8, -33]]), { stroke: shade(color, -0.35), width: 1.8 });
      return;
    case 'wild': pen.draw(poly([[-35, 0], [-34, -16], [-24, -30], [0, -37], [24, -30], [34, -16], [35, 0], [26, -14], [20, -3], [11, -15], [3, -4], [-6, -15], [-14, -3], [-21, -14], [-28, -2]]), fill); return;
    default: pen.draw(cap([[22, -13], [10, -11], [-2, -16], [-14, -11], [-24, -13]]), fill); shine();
  }
}

/** Le tissu du hijab : un anneau autour du visage. */
function drawRing(pen: Pen, color: string): void {
  const outer = blob([[0, -38], [31, -27], [39, 2], [31, 26], [12, 35], [0, 37], [-12, 35], [-31, 26], [-39, 2], [-31, -27]]);
  const inner = ellipse(0, 2, 27, 25);
  const joined: Path = { points: [...outer.points, outer.points[0]!, inner.points[0]!, ...[...inner.points].reverse()], closed: true };
  pen.draw(joined, { fill: color, stroke: null });
  pen.draw(inner, { width: 2 });
  pen.draw(outer, { width: 2.2 });
}

// ————— Chapeaux —————

function hatBehind(pen: Pen, [style, color]: NonNullable<Look['hat']>): void {
  if (style === 'hood') pen.draw(blob([[0, -41], [31, -31], [42, 0], [38, 30], [0, 38], [-38, 30], [-42, 0], [-31, -31]]), { fill: color });
  if (style === 'helmet') pen.draw(ellipse(0, -2, 45, 43), { fill: '#e9f4ff' });
  if (style === 'halo') pen.draw(ellipse(0, -42, 19, 5), { stroke: '#f2b900', width: 4 });
}

function hatFront(pen: Pen, [style, color, second = '#ffd23e']: NonNullable<Look['hat']>): void {
  const fill = { fill: color };
  switch (style) {
    case 'pirate':
      pen.draw(blob([[-44, -14], [-38, -28], [-20, -42], [0, -48], [20, -42], [38, -28], [44, -14], [22, -20], [0, -22], [-22, -20]]), fill);
      pen.draw(ellipse(0, -34, 5.5, 5), { fill: '#ffffff', width: 1.4 });
      pen.draw(curve([[-8, -25], [8, -29]]), { stroke: '#ffffff', width: 2.6 });
      pen.draw(curve([[-8, -29], [8, -25]]), { stroke: '#ffffff', width: 2.6 });
      break;
    case 'cowboy':
      pen.draw(blob([[-23, -22], [-20, -46], [-7, -50], [0, -45], [7, -50], [20, -46], [23, -22]]), fill);
      pen.draw(poly([[-22, -29], [22, -29], [23, -22], [-23, -22]]), { fill: second, width: 1.6 });
      pen.draw(blob([[-50, -28], [-36, -22], [0, -24], [36, -22], [50, -28], [44, -15], [20, -13], [0, -13], [-20, -13], [-44, -15]]), fill);
      break;
    case 'beanie':
      pen.draw(blob([[-34, -11], [-31, -31], [-14, -44], [14, -44], [31, -31], [34, -11]]), fill);
      pen.draw(roundRect(-36, -19, 72, 11, 5), { fill: second });
      pen.draw(ellipse(0, -46, 6.5), { fill: second });
      break;
    case 'cap':
      pen.draw(blob([[-34, -11], [-30, -31], [-12, -42], [12, -42], [30, -31], [34, -11], [0, -16]]), fill);
      pen.draw(blob([[-28, -13], [0, -18], [28, -13], [24, -4], [0, -8], [-24, -4]]), { fill: second });
      break;
    case 'witch':
      pen.draw(poly([[-25, -17], [-10, -40], [4, -60], [16, -58], [10, -50], [15, -38], [25, -17]]), fill);
      pen.draw(poly([[-24, -20], [24, -20], [25, -14], [-25, -14]]), { fill: second, width: 1.6 });
      pen.draw(ellipse(0, -13, 44, 6.5), fill);
      break;
    case 'crown':
      pen.draw(poly([[-23, -20], [-27, -44], [-13, -33], [0, -49], [13, -33], [27, -44], [23, -20]]), fill);
      for (const [x, y] of [[-27, -45], [0, -50], [27, -45]] as const) pen.draw(ellipse(x, y, 3), { fill: second, width: 1.6 });
      break;
    case 'tiara':
      pen.draw(poly([[-20, -23], [-15, -32], [-7, -28], [0, -41], [7, -28], [15, -32], [20, -23], [0, -27]]), fill);
      pen.draw(ellipse(0, -32, 2.6), { fill: second, width: 1.2 });
      break;
    case 'headphones':
      pen.draw(curve([[-36, 0], [-34, -24], [-18, -39], [0, -42], [18, -39], [34, -24], [36, 0]]), { width: 7 });
      pen.draw(curve([[-36, 0], [-34, -24], [-18, -39], [0, -42], [18, -39], [34, -24], [36, 0]]), { stroke: color, width: 4 });
      for (const d of [-1, 1]) pen.draw(roundRect(d * 37 - 6.5, -8, 13, 24, 6), { fill: second });
      break;
    case 'band':
      pen.draw(poly([[-35, -17], [0, -22], [35, -17], [35, -7], [0, -11], [-35, -7]]), fill);
      pen.draw(limb([33, -13], [40, -20], [47, -18], 5, 4), fill);
      pen.draw(limb([34, -12], [44, -10], [50, 0], 6, 4), fill);
      break;
    case 'helmet':
      pen.draw(curve([[-30, -25], [-38, -10], [-39, 5]]), { stroke: '#ffffff', width: 4 });
      pen.draw(ellipse(0, -2, 45, 43), { width: 3, stroke: color });
      pen.draw(ellipse(0, -2, 47, 45), { width: 1.8 });
      break;
    case 'fedora':
      pen.draw(blob([[-25, -20], [-22, -41], [-8, -46], [0, -42], [8, -46], [22, -41], [25, -20]]), fill);
      pen.draw(poly([[-24, -27], [24, -27], [25, -20], [-25, -20]]), { fill: second, width: 1.6 });
      pen.draw(ellipse(0, -18, 41, 6), fill);
      break;
    case 'beret':
      pen.draw(blob([[-36, -14], [-38, -28], [-18, -42], [12, -44], [38, -34], [40, -20], [30, -13], [0, -19]]), fill);
      pen.draw(curve([[2, -44], [4, -50]]), { width: 3 });
      break;
    case 'chef':
      pen.draw(blob([[-22, -24], [-36, -36], [-26, -52], [-10, -52], [0, -58], [10, -52], [26, -52], [36, -36], [22, -24]]), fill);
      pen.draw(roundRect(-25, -28, 50, 13, 3), fill);
      break;
    case 'tophat':
      pen.draw(poly([[-22, -18], [-25, -56], [25, -56], [22, -18]]), fill);
      pen.draw(poly([[-23, -28], [23, -28], [22, -19], [-22, -19]]), { fill: second, width: 1.6 });
      pen.draw(ellipse(0, -18, 37, 5.5), fill);
      break;
    case 'hood':
      drawRing(pen, color);
      break;
    case 'knight':
      pen.draw(blob([[-37, 8], [-38, -14], [-26, -34], [0, -42], [26, -34], [38, -14], [37, 8], [30, 8], [27, -9], [0, -12], [-27, -9], [-30, 8]]), fill);
      pen.draw(limb([0, -41], [12, -60], [30, -48], 9, 5), { fill: second });
      break;
    case 'turban':
      pen.draw(blob([[-36, -8], [-40, -26], [-22, -44], [6, -48], [34, -36], [38, -10], [18, -16], [0, -24], [-18, -14]]), fill);
      pen.draw(curve([[-32, -14], [-8, -38], [26, -40]]), { width: 1.8 });
      pen.draw(curve([[34, -14], [10, -28], [-6, -40]]), { width: 1.8 });
      pen.draw(ellipse(0, -27, 4), { fill: second });
      break;
    case 'horns':
      for (const d of [-1, 1]) pen.draw(blob([[d * 14, -25], [d * 27, -19], [d * 37, -34], [d * 32, -48], [d * 26, -36]]), fill);
      break;
    case 'catears':
      for (const d of [-1, 1]) {
        pen.draw(poly([[d * 30, -16], [d * 28, -42], [d * 9, -29]]), fill);
        pen.draw(poly([[d * 26, -21], [d * 25, -34], [d * 15, -27]]), { fill: second, stroke: null });
      }
      break;
    case 'hardhat':
      pen.draw(blob([[-35, -13], [-31, -33], [-12, -44], [12, -44], [31, -33], [35, -13]]), fill);
      pen.draw(roundRect(-41, -18, 82, 8, 4), fill);
      pen.draw(roundRect(-7, -38, 14, 13, 4), { fill: second });
      break;
    default: break;
  }
}
