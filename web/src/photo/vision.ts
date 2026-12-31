// Trouve et découpe la tête dans la photo, entièrement sur l'appareil.
import type { FaceDetector, ImageSegmenter } from '@mediapipe/tasks-vision';
import { toHex } from '../draw/color';
import type { PhotoHead } from '../draw/look';
import { INK } from '../draw/pen';

export interface Face {
  x: number;
  y: number;
  size: number;
  eyes: { x: number; y: number }[];
}

interface Tools {
  detector: FaceDetector;
  segmenter: ImageSegmenter;
}
let tools: Promise<Tools> | undefined;

const asset = (name: string) => new URL(`${import.meta.env.BASE_URL}vision/${name}`, document.baseURI).href;

async function fetchBytes(url: string): Promise<Uint8Array> {
  const response = await fetch(url);
  if (!response.ok) throw new Error(`${url} : ${response.status}`);
  return new Uint8Array(await response.arrayBuffer());
}

/** À appeler dès l'étape « Ma photo » : les modèles arrivent pendant que la personne choisit son image. */
export function loadVision(): Promise<Tools> {
  tools ??= (async () => {
    const { FaceDetector, ImageSegmenter } = await import('@mediapipe/tasks-vision');
    const wasm = { wasmLoaderPath: asset('vision_wasm_internal.js'), wasmBinaryPath: asset('vision_wasm_internal.wasm') };
    const [face, head] = await Promise.all([fetchBytes(asset('face.tflite')), fetchBytes(asset('head.tflite'))]);
    const detector = await FaceDetector.createFromOptions(wasm, {
      baseOptions: { modelAssetBuffer: face, delegate: 'CPU' },
      runningMode: 'IMAGE',
    });
    const segmenter = await ImageSegmenter.createFromOptions(wasm, {
      baseOptions: { modelAssetBuffer: head, delegate: 'CPU' },
      runningMode: 'IMAGE',
      outputConfidenceMasks: true,
      outputCategoryMask: false,
    });
    return { detector, segmenter };
  })();
  tools.catch(() => (tools = undefined)); // une coupure réseau ne doit pas condamner les essais suivants
  return tools;
}

function canvasOf(width: number, height: number): [HTMLCanvasElement, CanvasRenderingContext2D] {
  const canvas = document.createElement('canvas');
  canvas.width = Math.max(1, Math.round(width));
  canvas.height = Math.max(1, Math.round(height));
  const ctx = canvas.getContext('2d', { willReadFrequently: true })!;
  ctx.imageSmoothingQuality = 'high';
  return [canvas, ctx];
}

/** Ouvre une image, la remet à l'endroit et limite sa taille. */
export async function openPhoto(file: Blob): Promise<HTMLCanvasElement> {
  const bitmap = await createImageBitmap(file, { imageOrientation: 'from-image' });
  const k = Math.min(1, 1400 / Math.max(bitmap.width, bitmap.height));
  const [canvas, ctx] = canvasOf(bitmap.width * k, bitmap.height * k);
  ctx.drawImage(bitmap, 0, 0, canvas.width, canvas.height);
  bitmap.close();
  return canvas;
}

export async function findFace(photo: HTMLCanvasElement): Promise<Face | null> {
  const { detector } = await loadVision();
  // Le détecteur attend un visage assez gros : on essaie aussi des morceaux de la photo.
  const { width: w, height: h } = photo;
  const side = Math.min(w, h);
  const zones = [[0, 0, w, h], [(w - side) / 2, 0, side, side], [(w - side) / 2, h - side, side, side], [w / 4, h / 4, w / 2, h / 2], [w / 4, 0, w / 2, h / 2]];
  for (const [zx, zy, zw, zh] of zones as [number, number, number, number][]) {
    const [part, ctx] = canvasOf(zw, zh);
    ctx.drawImage(photo, zx, zy, zw, zh, 0, 0, part.width, part.height);
    const faces = detector
      .detect(part)
      .detections.filter((d) => d.boundingBox && (d.categories[0]?.score ?? 0) > 0.6)
      .sort((a, b) => b.boundingBox!.width - a.boundingBox!.width);
    const best = faces[0];
    if (!best) continue;
    const box = best.boundingBox!;
    return {
      x: zx + box.originX + box.width / 2,
      y: zy + box.originY + box.height / 2,
      size: Math.max(box.width, box.height),
      eyes: best.keypoints.slice(0, 2).map((k) => ({ x: zx + k.x * zw, y: zy + k.y * zh })).sort((a, b) => a.x - b.x),
    };
  }
  return null;
}

/** Découpe tête et cheveux en suivant leur contour. Renvoie null si le résultat n'est pas convaincant. */
export async function cutHead(photo: HTMLCanvasElement, face: Face): Promise<PhotoHead | null> {
  const { segmenter } = await loadVision();
  const size = 512;
  const half = face.size * 1.35;
  const origin = { x: face.x - half, y: face.y - half * 1.12 };
  const k = size / (half * 2);
  const [crop, ctx] = canvasOf(size, size);
  ctx.fillStyle = '#ffffff';
  ctx.fillRect(0, 0, size, size);
  ctx.setTransform(k, 0, 0, k, -origin.x * k, -origin.y * k);
  ctx.drawImage(photo, 0, 0);
  ctx.resetTransform();

  // Classes du modèle : 0 fond, 1 cheveux, 2 peau du corps, 3 peau du visage, 4 vêtements, 5 accessoires
  const result = segmenter.segment(crop);
  const masks = result.confidenceMasks?.map((m) => m.getAsFloat32Array().slice()) ?? [];
  result.close();
  const [hair, skin, items] = [masks[1], masks[3], masks[5]];
  if (!hair || !skin || !items || hair.length !== size * size) return null;

  const faceAt = { x: (face.x - origin.x) * k, y: (face.y - origin.y) * k, r: (face.size / 2) * k };
  const chin = faceAt.y + faceAt.r * 1.5; // les cheveux longs s'arrêtent un peu sous le menton
  const alpha = new Float32Array(size * size);
  for (let y = 0; y < size; y++) {
    const fade = Math.min(1, Math.max(0, (chin - y) / 14));
    for (let x = 0; x < size; x++) {
      const i = y * size + x;
      const nearHead = Math.hypot(x - faceAt.x, (y - faceAt.y) * 0.85) < faceAt.r * 2.1 ? 1 : 0;
      alpha[i] = Math.min(1, hair[i]! + skin[i]! + items[i]! * nearHead) * fade;
    }
  }
  const kept = keepConnected(alpha, size, Math.round(faceAt.x), Math.round(faceAt.y));
  if (kept < Math.PI * faceAt.r * faceAt.r * 0.6) return null;

  const pixels = ctx.getImageData(0, 0, size, size);
  for (let i = 0; i < alpha.length; i++) {
    const a = Math.min(1, Math.max(0, (alpha[i]! - 0.35) / 0.3));
    pixels.data[i * 4 + 3] = a * a * (3 - 2 * a) * 255;
  }
  const color = skinColor(pixels.data, skin, size);
  ctx.putImageData(pixels, 0, 0);
  const eyes = face.eyes.map((e) => ({ x: (e.x - origin.x) * k, y: (e.y - origin.y) * k }));
  return outlined(crop, eyes, color);
}

/** Ne garde que la zone reliée au visage : adieu la tête du voisin. Renvoie sa surface. */
function keepConnected(alpha: Float32Array, size: number, startX: number, startY: number): number {
  const seen = new Uint8Array(alpha.length);
  const stack = [startY * size + startX];
  let area = 0;
  while (stack.length) {
    const i = stack.pop()!;
    if (i < 0 || i >= alpha.length || seen[i] || alpha[i]! < 0.35) continue;
    seen[i] = 1;
    area++;
    const x = i % size;
    if (x > 0) stack.push(i - 1);
    if (x < size - 1) stack.push(i + 1);
    stack.push(i - size, i + size);
  }
  for (let i = 0; i < alpha.length; i++) if (!seen[i]) alpha[i] = 0;
  return area;
}

function skinColor(rgba: Uint8ClampedArray, weight: Float32Array | null, size: number): string {
  // La médiane ignore les sourcils, les reflets et les lunettes.
  const channels: [number[], number[], number[]] = [[], [], []];
  for (let y = 0; y < size; y += 4) {
    for (let x = 0; x < size; x += 4) {
      const i = y * size + x;
      if (weight ? weight[i]! < 0.8 : Math.hypot(x - size / 2, y - size / 2) > size / 5) continue;
      for (const c of [0, 1, 2] as const) channels[c].push(rgba[i * 4 + c]!);
    }
  }
  const median = (list: number[]) => list.sort((a, b) => a - b)[Math.floor(list.length / 2)] ?? 200;
  return toHex(median(channels[0]), median(channels[1]), median(channels[2]));
}

/** Recadre au plus juste et entoure la tête d'un trait de crayon. */
function outlined(source: HTMLCanvasElement, eyes: { x: number; y: number }[], skin: string): PhotoHead {
  const { width: w, height: h } = source;
  const { data } = source.getContext('2d')!.getImageData(0, 0, w, h);
  let [left, top, right, bottom] = [w, h, 0, 0];
  for (let y = 0; y < h; y++)
    for (let x = 0; x < w; x++)
      if (data[(y * w + x) * 4 + 3]! > 60) {
        left = Math.min(left, x);
        right = Math.max(right, x);
        top = Math.min(top, y);
        bottom = Math.max(bottom, y);
      }
  const line = Math.max(right - left, bottom - top) * 0.03;
  const pad = Math.ceil(line) + 2;
  const [canvas, ctx] = canvasOf(right - left + 1 + pad * 2, bottom - top + 1 + pad * 2);
  const at = [pad - left, pad - top] as const;
  for (let i = 0; i < 24; i++) {
    const a = (i / 24) * Math.PI * 2;
    ctx.drawImage(source, at[0] + Math.cos(a) * line, at[1] + Math.sin(a) * line);
  }
  ctx.globalCompositeOperation = 'source-in';
  ctx.fillStyle = INK;
  ctx.fillRect(0, 0, canvas.width, canvas.height);
  ctx.globalCompositeOperation = 'source-over';
  ctx.drawImage(source, at[0], at[1]);
  return {
    image: canvas,
    skin,
    eyes: eyes.length === 2 ? eyes.map((e) => ({ x: (e.x + at[0]) / canvas.width, y: (e.y + at[1]) / canvas.height })) : [],
  };
}

export interface Framing {
  /** Centre du cadre dans la photo, et largeur couverte, en pixels de la photo. */
  x: number;
  y: number;
  width: number;
}
/** Le cadre ovale : hauteur = largeur × OVAL. */
export const OVAL = 1.18;

/** Découpe à la main : tout ce qui est dans l'ovale. */
export function cutOval(photo: HTMLCanvasElement, frame: Framing, face: Face | null): PhotoHead {
  const w = 420;
  const h = Math.round(w * OVAL);
  const k = w / frame.width;
  const [crop, ctx] = canvasOf(w, h);
  ctx.beginPath();
  ctx.ellipse(w / 2, h / 2, w / 2 - 1, h / 2 - 1, 0, 0, Math.PI * 2);
  ctx.clip();
  ctx.fillStyle = '#ffffff';
  ctx.fillRect(0, 0, w, h);
  ctx.setTransform(k, 0, 0, k, w / 2 - frame.x * k, h / 2 - frame.y * k);
  ctx.drawImage(photo, 0, 0);
  ctx.resetTransform();
  const eyes = (face?.eyes ?? []).map((e) => ({ x: w / 2 + (e.x - frame.x) * k, y: h / 2 + (e.y - frame.y) * k }));
  const inside = eyes.length === 2 && eyes.every((e) => Math.hypot((e.x - w / 2) / (w / 2), (e.y - h / 2) / (h / 2)) < 0.85);
  const { data } = ctx.getImageData(0, (h - w) / 2, w, w);
  return outlined(crop, inside ? eyes : [], skinColor(data, null, w));
}
