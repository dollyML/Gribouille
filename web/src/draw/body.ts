import type { Look, Prop } from './look';
import { INK, PAPER, type Pt, type Pen, blob, curve, ellipse, limb, poly, roundRect } from './pen';
import type { Pose } from './pose';
import { shade } from './color';

const SHOULDERS: [Pt, Pt] = [[57, 98], [83, 98]];

/** `head` est appelé entre le dos et les bras, pour que les mains puissent passer devant le visage. */
export function drawBody(pen: Pen, look: Look, pose: Pose, head: () => void): void {
  const [outfit, main, second] = look.outfit;
  const h = pose.body.height;
  const y = (v: number) => 142 - (142 - v) * h; // le corps se raccourcit quand il bascule
  const bare = outfit === 'none';
  const fur = look.animal || look.ghost || bare ? look.skin : null;
  const hand = look.outfit[0] === 'space' ? second : look.jersey?.keeper ? '#ffffff' : look.skin;

  if (outfit === 'cape') {
    pen.draw(blob([[56, y(93)], [84, y(93)], [104, y(128)], [108, 145], [70, 143], [32, 145], [36, y(128)]]), { fill: second });
  }
  if (look.prop === 'sword') {
    pen.draw(limb([98, y(82)], [80, y(105)], [40, y(140)], 6), { fill: '#59606e' });
    pen.draw(curve([[93, y(78)], [103, y(90)]]), { width: 4.5, stroke: '#d9a520' });
    pen.draw(limb([98, y(82)], [103, y(76)], [108, y(70)], 5), { fill: second });
  }
  if (look.animal) drawTail(pen, look, y);
  if (look.ghost) {
    head();
    drawHands(pen, look, pose, look.skin, look.skin, y);
    return;
  }

  const torso = blob([[57, y(93)], [70, y(91)], [83, y(93)], [89, y(112)], [91, y(134)], [84, 143], [70, 144.5], [56, 143], [49, y(134)], [51, y(112)]]);
  pen.draw(torso, { fill: fur ?? main });
  pen.inside(torso, () => drawClothes(pen, look, y));
  pen.draw(torso, { fill: undefined });
  // Jambes, vers nous
  const { trousers, shoes, socks } = legColors(look);
  pose.feet.forEach((foot, i) => {
    const hip: Pt = [i === 0 ? 61 : 79, y(133)];
    const knee: Pt = [i === 0 ? 51 : 89, Math.min(hip[1], foot[1]) - 6];
    pen.draw(limb(hip, knee, foot, 17, 17), { fill: trousers });
    const s = pose.footSize;
    if (socks) pen.draw(ellipse(foot[0], foot[1] - 2, 10.4 * s, 11 * s), { fill: socks });
    pen.draw(ellipse(foot[0], foot[1], 10 * s, 10.4 * s), { fill: shoes });
    if (look.animal && look.animal !== 'penguin' && look.animal !== 'frog') {
      pen.draw(ellipse(foot[0], foot[1] + 2, 3.6 * s, 3.2 * s), { fill: '#f2a0ad', stroke: null });
      for (const dx of [-4, 0, 4]) pen.draw(ellipse(foot[0] + dx * s, foot[1] - 4 * s, 1.4 * s), { fill: '#f2a0ad', stroke: null });
    } else if (!look.animal) {
      // La semelle
      pen.draw(ellipse(foot[0], foot[1], 6 * s, 6.6 * s), { stroke: shade(shoes, -0.25), width: 1.4 });
    }
  });

  if (outfit === 'dress' || outfit === 'robe') {
    // La jupe recouvre les genoux, les pieds dépassent.
    const skirt = blob([[54, y(114)], [86, y(114)], [97, 124], [97, 132], [84, 131], [70, 134], [56, 131], [43, 132], [43, 124]]);
    if (!pose.head.behind) {
      pen.draw(skirt, { fill: main });
      pen.draw(curve([[45, 127], [57, 126], [70, 129], [83, 126], [95, 127]]), { stroke: second, width: 2.6 });
    }
  }

  if (pose.head.behind) {
    drawHands(pen, look, pose, sleeveColor(look, fur), hand, y);
    return;
  }
  head();
  drawCollar(pen, look, y);
  if (look.prop) drawProp(pen, look.prop, look, y);
  drawHands(pen, look, pose, sleeveColor(look, fur), hand, y);
}

function drawHands(pen: Pen, look: Look, pose: Pose, sleeve: string, hand: string, y: (v: number) => number): void {
  pose.hands.forEach((target, i) => {
    const [sx, sy0] = SHOULDERS[i]!;
    const shoulder: Pt = [sx, y(sy0 + 3)];
    const out = i === 0 ? -1 : 1;
    const raised = target[1] < 100;
    const elbow: Pt = [(shoulder[0] + target[0]) / 2 + out * (raised ? 5 : 7), (shoulder[1] + target[1]) / 2 + (raised ? 7 : -2)];
    const shortSleeve = ['tee', 'jersey', 'overalls', 'dress'].includes(look.outfit[0]) && !look.jersey?.keeper;
    if (shortSleeve && !look.animal) {
      pen.draw(limb(shoulder, elbow, target, 9.5, 8), { fill: look.skin });
      const mid: Pt = [(shoulder[0] + elbow[0]) / 2, (shoulder[1] + elbow[1]) / 2];
      pen.draw(limb(shoulder, mid, elbow, 12, 12), { fill: sleeve });
    } else {
      pen.draw(limb(shoulder, elbow, target, 11.5, 10.5), { fill: sleeve });
    }
    pen.draw(ellipse(target[0], target[1], look.jersey?.keeper ? 7 : 5.8), { fill: hand });
  });
}

function sleeveColor(look: Look, fur: string | null): string {
  const [outfit, main, second] = look.outfit;
  if (fur) return fur;
  if (outfit === 'overalls') return second;
  if (look.jersey?.pattern === 'sleeves') return second;
  return main;
}

function legColors(look: Look): { trousers: string; shoes: string; socks?: string } {
  const [outfit, main, second] = look.outfit;
  if (look.animal === 'penguin' || look.animal === 'frog') return { trousers: look.skin, shoes: look.animal === 'frog' ? look.skin : '#ff9d2e' };
  if (look.animal || outfit === 'none') return { trousers: look.skin, shoes: look.skin };
  switch (outfit) {
    case 'jersey': return { trousers: look.skin, shoes: INK, socks: main };
    case 'suit': return { trousers: main, shoes: '#5b4636' };
    case 'coat': return { trousers: '#5d6b86', shoes: '#5b4636' };
    case 'space': return { trousers: main, shoes: second };
    case 'pyjama': return { trousers: main, shoes: second };
    case 'overalls': return { trousers: main, shoes: '#ffffff' };
    case 'dress': return { trousers: look.skin, shoes: second };
    case 'sailor': return { trousers: look.skin, shoes: '#5b4636', socks: '#ffffff' };
    case 'cape': return { trousers: main, shoes: second };
    case 'wrap': case 'robe': return { trousers: shade(main, -0.12), shoes: '#ffffff' };
    case 'armor': case 'metal': return { trousers: main, shoes: second };
    case 'jacket': return { trousers: '#46506b', shoes: '#ffffff' };
    default: return { trousers: '#4d6fa8', shoes: '#ffffff' };
  }
}

function drawClothes(pen: Pen, look: Look, y: (v: number) => number): void {
  const [outfit, main, second] = look.outfit;
  const flat = (color: string) => ({ fill: color, stroke: null });
  const line = (points: Pt[], color = INK, width = 1.8) => pen.draw(curve(points), { stroke: color, width });

  if (look.animal) {
    if (outfit === 'none') pen.draw(ellipse(70, y(124), 14, 18), flat(second));
    else drawAccessory(pen, look, y);
    return;
  }
  switch (outfit) {
    case 'stripes':
      for (let v = 98; v < 146; v += 10) pen.draw(poly([[40, y(v)], [100, y(v)], [100, y(v + 5)], [40, y(v + 5)]]), flat(second));
      break;
    case 'hoodie':
      pen.draw(poly([[57, y(122)], [83, y(122)], [88, y(136)], [52, y(136)]]), { fill: shade(main, -0.1), width: 1.6 });
      break;
    case 'suit':
      pen.draw(poly([[60, y(88)], [80, y(88)], [70, y(122)]]), { fill: '#ffffff', width: 1.6 });
      pen.draw(poly([[68, y(95)], [72, y(95)], [74, y(112)], [70, y(119)], [66, y(112)]]), { fill: second, width: 1.4 });
      line([[70, y(122)], [70, 146]]);
      break;
    case 'coat':
      pen.draw(poly([[59, y(88)], [81, y(88)], [73, 146], [67, 146]]), flat(second));
      line([[60, y(88)], [67, y(116)], [67, 146]]);
      line([[80, y(88)], [73, y(116)], [73, 146]]);
      break;
    case 'jacket':
      pen.draw(poly([[62, y(88)], [78, y(88)], [75, 146], [65, 146]]), flat(second));
      line([[62, y(88)], [65, 146]], '#e8e8ee', 2.2);
      line([[78, y(88)], [75, 146]], '#e8e8ee', 2.2);
      break;
    case 'jersey':
      drawJersey(pen, look, y);
      break;
    case 'cape':
      pen.draw(ellipse(70, y(112), 9, 8), { fill: '#ffd23e', width: 1.6 });
      pen.draw(star(70, y(112), 5), flat(second));
      pen.draw(poly([[45, y(128)], [95, y(128)], [95, y(133)], [45, y(133)]]), flat(second));
      break;
    case 'wrap':
      line([[58, y(90)], [70, y(108)], [82, y(122)]], second, 4);
      line([[82, y(90)], [70, y(108)]], second, 4);
      pen.draw(poly([[45, y(122)], [95, y(122)], [95, y(131)], [45, y(131)]]), { fill: second, width: 1.6 });
      break;
    case 'robe':
      line([[60, y(90)], [70, y(112)], [80, y(90)]], second, 3.4);
      break;
    case 'space':
      pen.draw(roundRect(59, y(106), 22, 15 * (y(1) - y(0)), 3), { fill: '#dfe5ee', width: 1.6 });
      pen.draw(ellipse(65, y(112), 2), flat('#e5243b'));
      pen.draw(ellipse(71, y(112), 2), flat('#ffc400'));
      pen.draw(ellipse(77, y(112), 2), flat('#1fa35a'));
      break;
    case 'pyjama':
      for (const [dx, v] of [[-12, 102], [3, 100], [12, 110], [-5, 112], [-14, 122], [6, 122], [14, 132], [-4, 133]] as const)
        pen.draw(ellipse(70 + dx, y(v), 2.4), flat(second));
      break;
    case 'overalls':
      pen.draw(poly([[45, y(88)], [95, y(88)], [95, y(116)], [45, y(116)]]), flat(second));
      pen.draw(poly([[59, y(104)], [81, y(104)], [84, y(118)], [92, y(120)], [92, 146], [48, 146], [48, y(120)], [56, y(118)]]), { fill: main, width: 1.8 });
      line([[60, y(104)], [58, y(90)]], main, 4.5);
      line([[80, y(104)], [82, y(90)]], main, 4.5);
      pen.draw(ellipse(61, y(106), 2), { fill: '#ffd23e', width: 1.2 });
      pen.draw(ellipse(79, y(106), 2), { fill: '#ffd23e', width: 1.2 });
      break;
    case 'sailor':
      pen.draw(poly([[45, y(124)], [95, y(124)], [95, 146], [45, 146]]), flat(second));
      break;
    case 'armor':
      line([[70, y(92)], [70, y(126)]]);
      line([[52, y(112)], [70, y(118)], [88, y(112)]]);
      pen.draw(poly([[45, y(127)], [95, y(127)], [95, y(133)], [45, y(133)]]), flat(second));
      break;
    case 'metal':
      pen.draw(roundRect(58, y(104), 24, 18 * (y(1) - y(0)), 3), { fill: second, width: 1.6 });
      line([[62, y(116)], [67, y(109)], [71, y(116)], [77, y(108)]], '#ffffff', 2);
      break;
    case 'dress':
      pen.draw(poly([[45, y(112)], [95, y(112)], [95, y(118)], [45, y(118)]]), flat(second));
      break;
    default:
      break;
  }
}

function drawJersey(pen: Pen, look: Look, y: (v: number) => number): void {
  const [, , second] = look.outfit;
  const flat = (color: string) => ({ fill: color, stroke: null });
  const { pattern, number } = look.jersey ?? { pattern: 'plain', number: 10 };
  const band = (x: number, w: number) => pen.draw(poly([[x, y(85)], [x + w, y(85)], [x + w, 146], [x, 146]]), flat(second));
  switch (pattern) {
    case 'stripes': for (const x of [50, 60, 75, 85]) band(x, 5); break;
    case 'halves': band(70, 30); break;
    case 'hoops': for (const v of [96, 110, 124]) pen.draw(poly([[40, y(v)], [100, y(v)], [100, y(v + 7)], [40, y(v + 7)]]), flat(second)); break;
    case 'sash': pen.draw(poly([[52, y(88)], [63, y(88)], [92, y(130)], [84, y(138)]]), flat(second)); break;
    case 'chest': pen.draw(poly([[40, y(102)], [100, y(102)], [100, y(116)], [40, y(116)]]), flat(second)); break;
    case 'checks':
      for (let r = 0; r < 6; r++) for (let c = 0; c < 6; c++) if ((r + c) % 2) pen.draw(poly([[46 + c * 8, y(90 + r * 8)], [54 + c * 8, y(90 + r * 8)], [54 + c * 8, y(98 + r * 8)], [46 + c * 8, y(98 + r * 8)]]), flat(second));
      break;
    default: break;
  }
  // Le short
  pen.draw(poly([[40, y(130)], [100, y(130)], [100, 147], [40, 147]]), flat(pattern === 'plain' || pattern === 'sleeves' ? second : '#ffffff'));
  const { ctx } = pen;
  ctx.save();
  ctx.translate(70, y(112));
  ctx.scale(1, y(1) - y(0));
  ctx.font = '800 17px "Shantell Sans Variable", sans-serif';
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.lineWidth = 3.5;
  ctx.strokeStyle = INK;
  ctx.fillStyle = PAPER;
  if (pen.visible) {
    ctx.strokeText(String(number), 0, 3);
    ctx.fillText(String(number), 0, 3);
  }
  ctx.restore();
}

/** Les animaux ne portent qu'un accessoire : le vêtement devient un foulard. */
function drawAccessory(pen: Pen, look: Look, y: (v: number) => number): void {
  pen.draw(ellipse(70, y(126), 14, 16), { fill: shade(look.skin, 0.55), stroke: null });
}

function drawCollar(pen: Pen, look: Look, y: (v: number) => number): void {
  const [outfit, main, second] = look.outfit;
  if (look.animal) {
    if (outfit !== 'none') {
      pen.draw(blob([[53, y(93)], [70, y(97)], [87, y(93)], [85, y(101)], [70, y(105)], [55, y(101)]]), { fill: main });
      pen.draw(poly([[74, y(101)], [84, y(116)], [75, y(118)], [70, y(104)]]), { fill: main });
    }
    return;
  }
  if (outfit === 'hoodie') {
    pen.draw(blob([[52, y(92)], [70, y(98)], [88, y(92)], [84, y(101)], [70, y(106)], [56, y(101)]]), { fill: shade(main, -0.12) });
    pen.draw(curve([[64, y(104)], [63, y(115)]]), { stroke: second, width: 2.2 });
    pen.draw(curve([[76, y(104)], [77, y(115)]]), { stroke: second, width: 2.2 });
  }
  if (outfit === 'sailor') {
    pen.draw(poly([[54, y(91)], [86, y(91)], [83, y(103)], [70, y(110)], [57, y(103)]]), { fill: second });
    pen.draw(blob([[70, y(108)], [61, y(114)], [62, y(120)], [70, y(113)], [78, y(120)], [79, y(114)]]), { fill: '#e5243b' });
  }
  if (outfit === 'cape') pen.draw(curve([[55, y(94)], [70, y(99)], [85, y(94)]]), { stroke: second, width: 4.5 });
  if (outfit === 'space') pen.draw(blob([[52, y(92)], [70, y(96)], [88, y(92)], [86, y(99)], [70, y(103)], [54, y(99)]]), { fill: second });
}

function drawTail(pen: Pen, look: Look, y: (v: number) => number): void {
  const fur = look.skin;
  switch (look.animal) {
    case 'cat': pen.draw(limb([88, y(134)], [116, y(140)], [112, y(108)], 9, 7), { fill: fur }); break;
    case 'mouse': pen.draw(curve([[88, y(136)], [108, y(140)], [112, y(122)], [120, y(120)]]), { stroke: '#f2a0ad', width: 4 }); break;
    case 'dog': pen.draw(limb([88, y(132)], [106, y(130)], [108, y(114)], 11, 7), { fill: fur }); break;
    case 'lion': pen.draw(limb([88, y(134)], [114, y(140)], [114, y(114)], 7, 6), { fill: fur }); pen.draw(ellipse(114, y(110), 7, 8), { fill: '#a8561f' }); break;
    case 'fox':
      pen.draw(blob([[86, y(136)], [104, y(134)], [116, y(116)], [114, y(98)], [103, y(108)], [92, y(120)]]), { fill: fur });
      pen.draw(blob([[116, y(114)], [114, y(98)], [106, y(105)], [110, y(110)]]), { fill: '#ffffff', width: 1.6 });
      break;
    default: break;
  }
}

function star(cx: number, cy: number, r: number) {
  return poly(Array.from({ length: 10 }, (_, i): Pt => {
    const a = (i / 10) * Math.PI * 2 - Math.PI / 2;
    const d = i % 2 ? r * 0.45 : r;
    return [cx + Math.cos(a) * d, cy + Math.sin(a) * d];
  }));
}

function drawProp(pen: Pen, prop: Prop, look: Look, y: (v: number) => number): void {
  const [, main, second] = look.outfit;
  const line = (points: Pt[], color = INK, width = 2) => pen.draw(curve(points), { stroke: color, width });
  switch (prop) {
    case 'ball': {
      pen.draw(ellipse(118, 136, 9.5), { fill: '#ffffff' });
      pen.draw(poly([[118, 131], [122.5, 134.5], [121, 139.5], [115, 139.5], [113.5, 134.5]]), { fill: INK, width: 1 });
      for (const [a, b] of [[[118, 131], [118, 127]], [[122.5, 134.5], [127, 133]], [[113.5, 134.5], [109, 133]], [[121, 139.5], [123, 144]], [[115, 139.5], [113, 144]]] as [Pt, Pt][]) line([a, b], INK, 1.3);
      break;
    }
    case 'mic':
      pen.draw(limb([97, y(124)], [100, y(116)], [103, y(109)], 5, 6), { fill: '#4b4f5c' });
      pen.draw(ellipse(105, y(103), 6), { fill: '#c9ced9' });
      break;
    case 'guitar':
      pen.draw(limb([72, y(121)], [92, y(108)], [118, y(94)], 5.5, 5), { fill: '#8a5a35' });
      pen.draw(blob([[48, y(128)], [52, y(116)], [62, y(116)], [70, y(110)], [80, y(116)], [78, y(128)], [68, y(132)], [60, y(140)], [50, y(138)]]), { fill: second });
      pen.draw(ellipse(66, y(124), 4), { fill: INK, width: 1 });
      pen.draw(poly([[116, y(90)], [124, y(88)], [125, y(94)], [118, y(98)]]), { fill: '#5e3c22' });
      line([[56, y(130)], [118, y(94)]], '#f4f0e6', 1);
      break;
    case 'violin':
      pen.draw(limb([98, y(120)], [104, y(104)], [110, y(88)], 4, 3.5), { fill: INK });
      pen.draw(blob([[88, y(138)], [90, y(128)], [94, y(124)], [94, y(116)], [104, y(116)], [104, y(125)], [108, y(131)], [104, y(141)], [95, y(143)]]), { fill: '#b5622a' });
      line([[96, y(136)], [101, y(114)]], '#f4f0e6', 1.2);
      break;
    case 'pad':
      pen.draw(blob([[54, y(122)], [62, y(118)], [78, y(118)], [86, y(122)], [89, y(134)], [81, y(135)], [76, y(129)], [64, y(129)], [59, y(135)], [51, y(134)]]), { fill: '#4b4f5c' });
      line([[59, y(124)], [65, y(124)]], '#ffffff', 2.2);
      line([[62, y(121)], [62, y(127)]], '#ffffff', 2.2);
      pen.draw(ellipse(77, y(122), 1.8), { fill: '#e5243b', stroke: null });
      pen.draw(ellipse(81, y(125), 1.8), { fill: '#ffc400', stroke: null });
      break;
    case 'wand':
      line([[97, y(124)], [110, y(98)]], '#8a5a35', 4);
      pen.draw(star(112, y(92), 9), { fill: '#ffd23e' });
      break;
    case 'popcorn':
      for (const [dx, dy] of [[-9, 0], [-3, -4], [4, -3], [9, 1]] as const) pen.draw(ellipse(70 + dx, y(108) + dy, 5), { fill: '#fff3c9', width: 1.6 });
      pen.draw(poly([[57, y(110)], [83, y(110)], [79, y(136)], [61, y(136)]]), { fill: '#ffffff' });
      for (const x of [61, 70, 78]) line([[x, y(112)], [70 + (x - 70) * 0.75, y(135)]], '#e5243b', 3.4);
      break;
    case 'trophy':
      pen.draw(ellipse(108, y(108), 11, 7), { stroke: '#d9a520', width: 3 });
      pen.draw(blob([[100, y(98)], [116, y(98)], [115, y(110)], [108, y(118)], [101, y(110)]]), { fill: '#ffd23e' });
      pen.draw(poly([[105, y(118)], [111, y(118)], [115, y(127)], [101, y(127)]]), { fill: '#d9a520' });
      break;
    case 'trumpet':
      line([[78, y(118)], [100, y(110)]], '#d9a520', 5);
      pen.draw(poly([[98, y(107)], [112, y(96)], [118, y(113)], [101, y(114)]]), { fill: '#ffd23e' });
      break;
    case 'camera':
      pen.draw(roundRect(56, y(112), 28, 18, 3), { fill: '#4b4f5c' });
      pen.draw(ellipse(70, y(121), 6.5), { fill: '#9fd4ff' });
      pen.draw(ellipse(80, y(115), 1.6), { fill: '#e5243b', stroke: null });
      break;
    case 'book':
      pen.draw(poly([[54, y(116)], [70, y(120)], [70, y(137)], [54, y(132)]]), { fill: main });
      pen.draw(poly([[86, y(116)], [70, y(120)], [70, y(137)], [86, y(132)]]), { fill: shade(main, 0.2) });
      break;
    case 'brush':
      line([[97, y(124)], [106, y(100)]], '#8a5a35', 4);
      pen.draw(blob([[103, y(102)], [110, y(104)], [113, y(91)], [107, y(94)]]), { fill: '#ff4f7b' });
      break;
    case 'lamp':
      pen.draw(limb([95, y(122)], [102, y(118)], [108, y(114)], 7, 9), { fill: '#4b4f5c' });
      pen.draw(poly([[111, y(108)], [130, y(98)], [134, y(118)], [113, y(118)]]), { fill: '#fff1a6', stroke: null });
      break;
    case 'sticks':
      line([[97, y(124)], [112, y(98)]], '#c98d4f', 4);
      line([[43, y(124)], [30, y(98)]], '#c98d4f', 4);
      break;
    case 'record':
      pen.draw(ellipse(70, y(122), 13), { fill: INK });
      pen.draw(ellipse(70, y(122), 4.5), { fill: second, width: 1 });
      pen.draw(ellipse(70, y(122), 9), { stroke: '#6b6877', width: 1 });
      break;
    default: break;
  }
}
