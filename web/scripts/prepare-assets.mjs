// Compile le moteur, puis place dans public/ ce que le site télécharge à la demande : le .exe de base et les modèles qui trouvent le visage.
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { copyFile, mkdir, readFile, writeFile } from 'node:fs/promises';
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const web = resolve(dirname(fileURLToPath(import.meta.url)), '..');
const out = resolve(web, 'public');
const models = 'https://storage.googleapis.com/mediapipe-models';
const MODELS = [
  ['face.tflite', `${models}/face_detector/blaze_face_short_range/float16/1/blaze_face_short_range.tflite`, 'b4578f35940bf5a1a655214a1cce5cab13eba73c1297cd78e1a04c2380b0152f'],
  ['head.tflite', `${models}/image_segmenter/selfie_multiclass_256x256/float32/1/selfie_multiclass_256x256.tflite`, 'c6748b1253a99067ef71f7e26ca71096cd449baefa8f101900ea23016507e0e0'],
];

execFileSync(resolve(web, '../engine/build_wasm.sh'), { stdio: 'inherit' });
await mkdir(resolve(out, 'vision'), { recursive: true });
await copyFile(resolve(web, '../build/win/gribouille.exe'), resolve(out, 'gribouille-base.bin'));

const wasm = resolve(web, 'node_modules/@mediapipe/tasks-vision/wasm');
for (const file of ['vision_wasm_internal.js', 'vision_wasm_internal.wasm'])
  await copyFile(resolve(wasm, file), resolve(out, 'vision', file));

for (const [name, url, sha256] of MODELS) {
  const path = resolve(out, 'vision', name);
  const matches = (data) => createHash('sha256').update(data).digest('hex') === sha256;
  if (matches(await readFile(path).catch(() => ''))) continue;
  const response = await fetch(url);
  if (!response.ok) throw new Error(`${url} : ${response.status}`);
  const data = Buffer.from(await response.arrayBuffer());
  if (!matches(data)) throw new Error(`${name} a changé : ${createHash('sha256').update(data).digest('hex')}`);
  await writeFile(path, data);
}
console.log('public/ est prêt');
