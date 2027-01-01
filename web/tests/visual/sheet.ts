// Planche de contrôle : npx vite, puis /tests/visual/?cat=foot (ou ?pose=standing, happy, head)
import { CHARACTERS } from '../../src/data/characters';
import { Puppet, type Still, startEngine } from '../../src/engine/engine';

const params = new URLSearchParams(location.search);
await startEngine();
const shown = CHARACTERS.filter((c) => !params.get('cat') || c.category === params.get('cat'));
const [columns, w, h] = [12, 150, 184];
const canvas = document.querySelector('canvas')!;
const ctx = canvas.getContext('2d')!;
Object.assign(canvas, { width: columns * w, height: Math.ceil(shown.length / columns) * h });
shown.forEach((c, i) => {
  ctx.putImageData(new Puppet(c.look).still((params.get('pose') ?? 'sitting') as Still, w, h, 1.1, w / 2, params.get('pose') === 'standing' ? h - 16 : h - 36), (i % columns) * w, Math.floor(i / columns) * h);
  ctx.fillText(c.name, (i % columns) * w + 4, Math.floor(i / columns) * h + 12);
});
document.title = 'ok';
