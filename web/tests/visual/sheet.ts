// Planche de contrôle : npx vite, puis /tests/visual/?mode=poses ou ?mode=cast&cat=foot
import '@fontsource-variable/shantell-sans';
import { drawFigure } from '../../src/draw/figure';
import type { Look } from '../../src/draw/look';
import { ANIM_NAMES, poseAt } from '../../src/draw/pose';

const params = new URLSearchParams(location.search);
await document.fonts.load('800 17px "Shantell Sans Variable"');
const canvas = document.querySelector('canvas')!;
const ctx = canvas.getContext('2d')!;
const cells: { look: Look; anim: string; t: number }[] = [];
let columns = 10;
const kiro: Look = { skin: '#f3c9a5', hair: ['spiky', '#3b2f5c'], hat: ['band', '#e5243b'], iris: '#7a4dff', outfit: ['wrap', '#3d4a6b', '#e5243b'], prop: 'sword' };
if (params.get('mode') === 'cast') {
  const { CHARACTERS } = await import('../../src/data/characters');
  const cat = params.get('cat');
  for (const c of CHARACTERS) if (!cat || c.category === cat) cells.push({ look: c.look, anim: params.get('anim') ?? 'idle', t: Number(params.get('t') ?? 0) });
} else {
  for (const name of ANIM_NAMES) for (let i = 0; i < columns; i++) cells.push({ look: kiro, anim: name, t: (i + 0.5) / columns });
}
canvas.width = columns * 140;
canvas.height = Math.ceil(cells.length / columns) * 150;
if (params.get('bg')) { ctx.fillStyle = params.get('bg')!; ctx.fillRect(0, 0, canvas.width, canvas.height); }
cells.forEach(({ look, anim, t }, i) => {
  ctx.save();
  ctx.beginPath();
  ctx.rect((i % columns) * 140, Math.floor(i / columns) * 150, 140, 150);
  ctx.clip();
  ctx.translate((i % columns) * 140, Math.floor(i / columns) * 150);
  drawFigure(ctx, look, poseAt(anim as never, t), { boil: i % 3 });
  ctx.restore();
});
document.title = 'ok';
