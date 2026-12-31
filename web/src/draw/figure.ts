import { drawBody } from './body';
import { drawHead, drawHeadBack } from './head';
import type { Look } from './look';
import { type Pt, Pen, type PenOptions, blob, curve, ellipse, poly } from './pen';
import type { Pose } from './pose';

/** Taille d'une case de dessin, en pixels logiques. Le sol est le bord du bas. */
export const CELL = { width: 140, height: 150 };

type Ctx = CanvasRenderingContext2D | OffscreenCanvasRenderingContext2D;

/** Dessine le compagnon dans le repère courant : la case va de (0, 0) à (140, 150). */
export function drawFigure(ctx: Ctx, look: Look, pose: Pose, options: PenOptions = {}): void {
  const pen = new Pen(ctx, options);
  ctx.save();
  // Tout ce qui passe sous le sol est caché, comme derrière la barre des tâches.
  ctx.beginPath();
  ctx.rect(-CELL.width, -CELL.height, CELL.width * 3, CELL.height * 2);
  ctx.clip();
  if (!pose.hidden) {
    ctx.save();
    // L'écrasement garde les fesses au sol et le volume constant.
    ctx.translate(70 + pose.x, 146 + pose.y);
    ctx.rotate(pose.lean);
    ctx.scale(1 / Math.sqrt(pose.squash), pose.squash);
    ctx.translate(-70, -146);
    drawHeadBack(pen, look, pose);
    if (pose.head.behind) drawHead(pen, look, pose);
    drawBody(pen, look, pose, () => {
      if (!pose.head.behind) drawHead(pen, look, pose);
    });
    ctx.restore();
  }
  drawEffects(pen, pose);
  ctx.restore();
}

/** Nombre de formes d'un dessin, pour le faire apparaître trait par trait. */
export function countShapes(look: Look, pose: Pose): number {
  const canvas = document.createElement('canvas');
  canvas.width = canvas.height = 1;
  const ctx = canvas.getContext('2d')!;
  const pen = new Pen(ctx);
  drawHeadBack(pen, look, pose);
  drawHead(pen, look, pose);
  drawBody(pen, look, pose, () => {});
  return pen.count;
}

function drawEffects(pen: Pen, pose: Pose): void {
  if (pose.zzz >= 0) {
    for (let i = 0; i < 3; i++) {
      const t = (pose.zzz + i / 3) % 1;
      const size = 3 + t * 6;
      const x = 98 + t * 22 + Math.sin(t * 7) * 3;
      const y = 42 - t * 32;
      const fade = Math.min(1, t * 5, (1 - t) * 4);
      const z: Pt[] = [[x - size, y - size], [x + size, y - size], [x - size, y + size], [x + size, y + size]];
      pen.draw(poly(z, false), { stroke: '#3f7de0', width: 2.6 * fade });
    }
  }
  if (pose.hearts >= 0) {
    for (const [i, side] of [-1, 1, -0.95, 1.05].entries()) {
      // Chacun part à son tour, et le dernier s'efface avant la fin.
      const t = pose.hearts * 1.9 - i * 0.24;
      if (t <= 0 || t >= 1) continue;
      const size = Math.min(1, t * 6) * (0.75 + (i % 2) * 0.3);
      pen.alpha = Math.min(1, (1 - t) * 3);
      pen.at(70 + side * 44 + Math.sin(t * 7 + i) * 3, 58 - t * 44, side * 0.25, size, size, () =>
        pen.draw(blob([[0, 8], [-7, 1], [-8, -4], [-4, -7], [0, -3.5], [4, -7], [8, -4], [7, 1]]), { fill: '#ff6f91', width: 2 }),
      );
      pen.alpha = 1;
    }
  }
  if (pose.anger > 0.05) {
    // La petite veine des bandes dessinées.
    pen.at(112, 28, 0.15, pose.anger, pose.anger, () => {
      const red = { stroke: '#e5243b', width: 3 };
      pen.draw(curve([[-9, -3], [-3, -3], [-3, -9]]), red);
      pen.draw(curve([[3, -9], [3, -3], [9, -3]]), red);
      pen.draw(curve([[9, 3], [3, 3], [3, 9]]), red);
      pen.draw(curve([[-3, 9], [-3, 3], [-9, 3]]), red);
    });
  }
  if (pose.surprise > 0.05) {
    for (const [angle, length] of [[-0.7, 9], [0, 11], [0.7, 9]] as const) {
      const from = 44;
      const to = from + length * pose.surprise;
      const point = (r: number): Pt => [70 + Math.sin(angle) * r, 58 - Math.cos(angle) * r];
      pen.draw(curve([point(from), point(to)]), { width: 2.8 });
    }
  }
  if (pose.dust >= 0 && pose.dust < 1) {
    const t = pose.dust;
    pen.alpha = 1 - t;
    for (const side of [-1, 1]) {
      const x = 70 + side * (18 + t * 30);
      const s = 8 * (1 - t * 0.5);
      pen.draw(blob([[x - s, 146], [x - s * 0.8, 146 - s], [x, 146 - s * 1.5], [x + s * 0.8, 146 - s], [x + s, 146]]), {
        fill: '#ffffff',
      });
    }
    pen.draw(ellipse(70, 134 - t * 12, 2 + t * 2), { fill: '#ffffff' });
    pen.alpha = 1;
  }
}
