// Prépare build/store/app, le contenu de l'application du Microsoft Store. Voir store/README.md.
// L'empaquetage lui-même demande Windows : .github/workflows/site.yml s'en charge.
import { copyFile, cp, mkdir, readFile, rm, writeFile } from 'node:fs/promises';
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { chromium } from '@playwright/test';
import { createServer } from 'vite';

const web = resolve(dirname(fileURLToPath(import.meta.url)), '..');
const store = resolve(web, '../store');
const out = resolve(web, '../build/store');
const app = resolve(out, 'app');

const escape = (text) => text.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/"/g, '&quot;');
const identity = JSON.parse(await readFile(resolve(store, 'identity.json'), 'utf8'));
const manifest = (await readFile(resolve(store, 'AppxManifest.xml'), 'utf8')).replace(/\{\{(\w+)\}\}/g, (_, key) => {
  if (!identity[key]) throw new Error(`identity.json : il manque « ${key} »`);
  return escape(identity[key]);
});

const server = await createServer({ root: web, server: { port: 5199, strictPort: true }, logLevel: 'error' });
await server.listen();
const browser = await chromium.launch();
try {
  const page = await browser.newPage();
  page.on('pageerror', (error) => console.error(error));
  await page.goto('http://localhost:5199/scripts/store-page.html');
  await page.waitForFunction(() => 'files' in window, undefined, { timeout: 60_000 });
  const files = await page.evaluate(() => window.files);
  await rm(out, { recursive: true, force: true });
  await mkdir(resolve(app, 'images'), { recursive: true });
  for (const [name, data] of Object.entries(files)) await writeFile(name.startsWith('essai/') ? resolve(out, name.slice(6)) : resolve(app, name), Buffer.from(data, 'base64'));
  // Même programme, deux noms : c'est ainsi qu'il sait que Windows vient de démarrer.
  await writeFile(resolve(app, 'GribouilleReveil.exe'), Buffer.from(files['Gribouille.exe'], 'base64'));
  await writeFile(resolve(app, 'AppxManifest.xml'), manifest);
  // L'atelier, ce sont les pages du site. L'application n'a pas besoin du programme à personnaliser.
  await cp(resolve(web, 'dist'), resolve(app, 'atelier'), { recursive: true, filter: (from) => !from.endsWith('gribouille-base.bin') });
  for (const name of ['WebView2Loader.dll', 'WebView2-LICENSE.txt']) await copyFile(resolve(web, '../build/win', name), resolve(app, name));
} finally {
  await browser.close();
  await server.close();
}
console.log(`${app} est prêt (${identity.name} ${identity.version})`);
