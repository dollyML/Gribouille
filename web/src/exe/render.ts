// Transforme un compagnon en images pour le .exe : planches d'animation, icône et bulles.
import { CELL, drawFigure } from '../draw/figure';
import type { Look } from '../draw/look';
import { INK, Pen, type Path, type Pt, curve, roundRect } from '../draw/pen';
import { type AnimName, animInfo, poseAt } from '../draw/pose';

/** Pixels d'image par pixel logique : net jusqu'aux écrans réglés à 200 %. */
export const SCALE = 2;
const COLUMNS = 8;
const FONT = '"Shantell Sans Variable", "Comic Sans MS", sans-serif';

export interface Box {
  x: number;
  y: number;
  w: number;
  h: number;
}

function canvasOf(width: number, height: number): [HTMLCanvasElement, CanvasRenderingContext2D] {
  const canvas = document.createElement('canvas');
  canvas.width = width;
  canvas.height = height;
  const ctx = canvas.getContext('2d', { willReadFrequently: true })!;
  ctx.imageSmoothingQuality = 'high';
  return [canvas, ctx];
}

export async function toPng(canvas: HTMLCanvasElement): Promise<Uint8Array> {
  const blob = await new Promise<Blob | null>((resolve) => canvas.toBlob(resolve, 'image/png'));
  if (!blob) throw new Error('PNG impossible');
  return new Uint8Array(await blob.arrayBuffer());
}

/** Ajoute un bord blanc d'autocollant : le compagnon reste lisible sur un fond d'écran sombre. */
function sticker(source: HTMLCanvasElement, radius: number): HTMLCanvasElement {
  const [canvas, ctx] = canvasOf(source.width, source.height);
  for (let i = 0; i < 16; i++) {
    const a = (i / 16) * Math.PI * 2;
    ctx.drawImage(source, Math.cos(a) * radius, Math.sin(a) * radius);
  }
  ctx.globalCompositeOperation = 'source-in';
  ctx.fillStyle = '#ffffff';
  ctx.fillRect(0, 0, canvas.width, canvas.height);
  ctx.globalCompositeOperation = 'source-over';
  ctx.drawImage(source, 0, 0);
  return canvas;
}

/** Le trait tremble quatre fois par seconde, sur trois dessins. */
export const boilAt = (seconds: number): number => Math.floor(seconds * 4) % 3;

/** Toutes les images d'une animation sur une planche, recadrée à la zone utile. */
export function renderSheet(look: Look, name: AnimName): { canvas: HTMLCanvasElement; box: Box; columns: number } {
  const { frames, fps } = animInfo(name);
  const w = CELL.width * SCALE;
  const h = CELL.height * SCALE;
  const rows = Math.ceil(frames / COLUMNS);
  const [sheet, sheetCtx] = canvasOf(w * COLUMNS, h * rows);
  for (let i = 0; i < frames; i++) {
    const [cell, ctx] = canvasOf(w, h);
    ctx.scale(SCALE, SCALE);
    drawFigure(ctx, look, poseAt(name, i / frames), { boil: boilAt(i / fps) });
    sheetCtx.drawImage(sticker(cell, 2 * SCALE), (i % COLUMNS) * w, Math.floor(i / COLUMNS) * h);
  }

  const { data } = sheetCtx.getImageData(0, 0, sheet.width, sheet.height);
  let [left, top, right, bottom] = [w, h, 0, 0];
  for (let y = 0; y < sheet.height; y++) {
    for (let x = 0; x < sheet.width; x++) {
      if (data[(y * sheet.width + x) * 4 + 3] === 0) continue;
      left = Math.min(left, x % w);
      right = Math.max(right, (x % w) + 1);
      top = Math.min(top, y % h);
      bottom = Math.max(bottom, (y % h) + 1);
    }
  }
  // Bords pairs : chaque zone tombe juste sur un pixel logique.
  const box = { x: left & ~1, y: top & ~1, w: 0, h: 0 };
  box.w = ((right + 1) & ~1) - box.x;
  box.h = ((bottom + 1) & ~1) - box.y;
  const [canvas, ctx] = canvasOf(box.w * COLUMNS, box.h * rows);
  for (let i = 0; i < frames; i++) {
    const [c, r] = [i % COLUMNS, Math.floor(i / COLUMNS)];
    ctx.drawImage(sheet, c * w + box.x, r * h + box.y, box.w, box.h, c * box.w, r * box.h, box.w, box.h);
  }
  return { canvas, box, columns: COLUMNS };
}

export function renderIcon(look: Look, size: number): Uint8ClampedArray {
  // Dessiné en grand puis réduit : un trait de crayon disparaîtrait à 16 pixels.
  const [large, ctx] = canvasOf(512, 512);
  const k = 512 / 112;
  ctx.scale(k, k);
  ctx.translate(-14, -2);
  drawFigure(ctx, look, poseAt('idle', 0));
  let source = sticker(large, 10);
  while (source.width / 2 >= size) {
    const [half, halfCtx] = canvasOf(source.width / 2, source.height / 2);
    halfCtx.drawImage(source, 0, 0, half.width, half.height);
    source = half;
  }
  const [out, outCtx] = canvasOf(size, size);
  outCtx.drawImage(source, 0, 0, size, size);
  return outCtx.getImageData(0, 0, out.width, out.height).data;
}

// ————— Bulles —————

export interface BubbleTexts {
  hello: string;
  /** Le même bonjour, le matin et le soir. */
  morning: string;
  evening: string;
  question: string;
  yes: string;
  no: string;
  bye: string;
  auto: string;
  another: string;
}
/** La mascotte n'a pas de question à poser : elle montre le chemin du site. */
export interface WelcomeTexts {
  welcome: string;
  choose: string;
  bye: string;
}
interface ButtonBox extends Box {
  name: string;
}
export interface PanelImage {
  name: string;
  width: number;
  height: number;
  buttons: ButtonBox[];
  /** Clé vide : image normale. Sinon : image quand la souris est sur ce bouton. */
  images: Map<string, HTMLCanvasElement>;
}
type Content = (pen: Pen, ctx: CanvasRenderingContext2D, hot: string) => void;

function wrap(ctx: CanvasRenderingContext2D, text: string, width: number): string[] {
  const lines: string[] = [];
  let line = '';
  for (const word of text.split(' ')) {
    const longer = line ? `${line} ${word}` : word;
    if (line && ctx.measureText(longer).width > width) {
      lines.push(line);
      line = word;
    } else line = longer;
  }
  return [...lines, line];
}

function bubbleShape(width: number, height: number): Path {
  const [l, r, t, b] = [6, width - 6, 6, height - 18];
  const m = width / 2;
  const frame = roundRect(l, t, r - l, b - t, 16).points;
  // On ouvre le bord du bas pour y glisser la pointe.
  const tail: Pt[] = [[m + 10, b], [m, height - 5], [m - 8, b]];
  const cut = frame.findIndex((p) => p[1] >= b - 0.5 && p[0] < m + 10);
  const end = frame.findIndex((p, i) => i > cut && p[1] >= b - 0.5 && p[0] < m - 8);
  return { points: [...frame.slice(0, cut), ...tail, ...frame.slice(end)], closed: true };
}

function panel(id: string, width: number, height: number, buttons: ButtonBox[], content: Content): PanelImage {
  const images = new Map<string, HTMLCanvasElement>();
  for (const hot of ['', ...buttons.map((b) => b.name)]) {
    const [canvas, ctx] = canvasOf(width * SCALE, height * SCALE);
    ctx.scale(SCALE, SCALE);
    const pen = new Pen(ctx);
    pen.draw(bubbleShape(width, height), { fill: '#ffffff', width: 2.6 });
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    content(pen, ctx, hot);
    images.set(hot, canvas);
  }
  return { name: id, width, height, buttons, images };
}

function text(ctx: CanvasRenderingContext2D, value: string, x: number, y: number, size: number, weight = 600, color = INK): void {
  ctx.font = `${weight} ${size}px ${FONT}`;
  ctx.fillStyle = color;
  ctx.fillText(value, x, y);
}

function button(pen: Pen, ctx: CanvasRenderingContext2D, box: ButtonBox, label: string, size: number, hot: boolean, fill: string): void {
  pen.draw(roundRect(box.x, box.y, box.w, box.h, 13), { fill: hot ? INK : fill, width: 2.4 });
  text(ctx, label, box.x + box.w / 2, box.y + box.h / 2 + 1, size, 750, hot ? '#ffffff' : INK);
}

function lines(value: string, width: number): { lines: string[]; width: number } {
  const [, ctx] = canvasOf(1, 1);
  ctx.font = `600 16px ${FONT}`;
  const wrapped = wrap(ctx, value, width);
  return { lines: wrapped, width: Math.ceil(Math.max(...wrapped.map((l) => ctx.measureText(l).width))) };
}

/** Une simple phrase. */
function saying(id: string, value: string): PanelImage {
  const said = lines(value, 180);
  const width = Math.max(110, said.width + 44);
  return panel(id, width, said.lines.length * 21 + 46, [], (_pen, ctx) => said.lines.forEach((line, i) => text(ctx, line, width / 2, 25 + i * 21, 16)));
}

export function renderPanels(name: string, texts: BubbleTexts): PanelImage[] {
  const askLines = lines(texts.question, 206).lines;
  const askTop = 24 + askLines.length * 21;
  const no: ButtonBox = { name: 'no', x: 20, y: askTop, w: 100, h: 46 };
  const yes: ButtonBox = { name: 'yes', x: 130, y: askTop, w: 100, h: 46 };
  const question = panel('question', 250, askTop + 80, [no, yes], (pen, ctx, hot) => {
    askLines.forEach((line, i) => text(ctx, line, 125, 26 + i * 21, 16));
    button(pen, ctx, no, texts.no, 18, hot === 'no', '#ffe27a');
    button(pen, ctx, yes, texts.yes, 18, hot === 'yes', '#ffffff');
  });

  const menu = (on: boolean) => {
    const bye: ButtonBox = { name: 'bye', x: 20, y: 44, w: 210, h: 62 };
    const auto: ButtonBox = { name: 'auto', x: 20, y: 114, w: 210, h: 36 };
    const another: ButtonBox = { name: 'new', x: 20, y: 152, w: 210, h: 36 };
    return panel(on ? 'menu-on' : 'menu-off', 250, 218, [bye, auto, another], (pen, ctx, hot) => {
      text(ctx, name, 125, 27, 17, 750);
      button(pen, ctx, bye, texts.bye, 24, hot === 'bye', '#ff9aa8');
      if (hot === 'auto') pen.draw(roundRect(auto.x, auto.y, auto.w, auto.h, 10), { fill: '#eef0f6', stroke: null });
      pen.draw(roundRect(28, 122, 20, 20, 4), { fill: on ? '#ffe27a' : '#ffffff' });
      if (on) pen.draw(curve([[32, 132], [37, 138], [46, 122]]), { width: 3.4 });
      ctx.textAlign = 'left';
      text(ctx, texts.auto, 57, 133, 14.5, 600);
      if (hot === 'new') pen.draw(roundRect(another.x, another.y, another.w, another.h, 10), { fill: '#eef0f6', stroke: null });
      pen.draw(curve([[38, 163], [38, 177]]), { width: 3 });
      pen.draw(curve([[31, 170], [45, 170]]), { width: 3 });
      text(ctx, texts.another, 57, 171, 14.5, 600);
      ctx.textAlign = 'center';
    });
  };
  return [saying('hello', texts.hello), saying('hello-morning', texts.morning), saying('hello-evening', texts.evening), question, menu(false), menu(true)];
}

export function renderWelcome(name: string, texts: WelcomeTexts): PanelImage[] {
  const said = lines(texts.welcome, 216).lines;
  const top = 24 + said.length * 21;
  const choose = (y: number): ButtonBox => ({ name: 'new', x: 20, y, w: 220, h: 50 });
  const bye: ButtonBox = { name: 'bye', x: 20, y: 102, w: 220, h: 50 };
  return [
    panel('welcome', 260, top + 84, [choose(top)], (pen, ctx, hot) => {
      said.forEach((line, i) => text(ctx, line, 130, 26 + i * 21, 16));
      button(pen, ctx, choose(top), texts.choose, 16, hot === 'new', '#ffe27a');
    }),
    panel('menu-off', 260, 184, [choose(44), bye], (pen, ctx, hot) => {
      text(ctx, name, 130, 27, 17, 750);
      button(pen, ctx, choose(44), texts.choose, 16, hot === 'new', '#ffe27a');
      button(pen, ctx, bye, texts.bye, 20, hot === 'bye', '#ff9aa8');
    }),
  ];
}

