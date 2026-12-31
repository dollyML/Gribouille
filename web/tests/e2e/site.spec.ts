import { execFileSync } from 'node:child_process';
import { existsSync, readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { type Page, expect, test } from '@playwright/test';

test.beforeEach(({ page }) => {
  page.on('pageerror', (error) => {
    throw error;
  });
});

/** Une image sans visage, dessinée dans la page. */
async function picture(page: Page): Promise<{ name: string; mimeType: string; buffer: Buffer }> {
  const data = await page.evaluate(() => {
    const canvas = document.createElement('canvas');
    canvas.width = 900;
    canvas.height = 600;
    const ctx = canvas.getContext('2d')!;
    ctx.fillStyle = '#88bbee';
    ctx.fillRect(0, 0, 900, 600);
    ctx.fillStyle = '#ffcc55';
    ctx.fillRect(300, 150, 300, 300);
    return canvas.toDataURL('image/png').split(',')[1]!;
  });
  return { name: 'carre.png', mimeType: 'image/png', buffer: Buffer.from(data, 'base64') };
}

async function checkFile(page: Page, click: () => Promise<void>, name: string, file: string): Promise<Buffer> {
  const [download] = await Promise.all([page.waitForEvent('download'), click()]);
  expect(download.suggestedFilename()).toBe(file);
  const path = await download.path();
  const reader = resolve(import.meta.dirname, '../../../build/tests/read_payload');
  if (existsSync(reader)) expect(execFileSync(reader, [path], { encoding: 'utf8' })).toMatch(new RegExp(`^${name} 12 \\d{4,}\n$`));
  const bytes = readFileSync(path);
  expect(bytes.subarray(-8).toString()).toBe('GRIBOUI1');
  return bytes;
}

async function checkExe(page: Page, click: () => Promise<void>, name: string, file: string): Promise<void> {
  expect((await checkFile(page, click, name, file)).subarray(0, 2).toString()).toBe('MZ');
}

test('un personnage : catégories, genre, nom, téléchargement', async ({ page }) => {
  await page.goto('');
  await page.getByRole('link', { name: 'Un personnage' }).click();
  await page.getByRole('link', { name: 'Voir les catégories' }).click();
  await page.getByRole('link', { name: 'Foot' }).click();
  await page.getByRole('link', { name: 'Canada' }).click();
  await page.getByRole('link', { name: 'Zacharie' }).click();
  await expect(page.getByLabel('Son nom')).toHaveValue('Zacharie');
  await page.getByLabel('Son nom').fill('Zoé');
  await checkExe(page, () => page.getByRole('button', { name: 'Fabriquer' }).click(), 'Zoé', 'Zoe.exe');
  await expect(page.getByRole('heading', { name: 'Zoé est prêt !' })).toBeVisible();
  await page.goBack();
  await expect(page.getByLabel('Son nom')).toBeVisible();
});

test('avec l’application du Store : l’installer, puis recevoir son fichier', async ({ page, context }) => {
  await context.route('https://apps.microsoft.com/**', (route) => route.fulfill({ body: 'Microsoft Store' }));
  await page.route('**/gribouille-base.bin', () => {
    throw new Error('le programme de base ne sert à rien ici');
  });
  await page.goto('?apercu#/nom/anime-kiro');
  await page.getByRole('button', { name: 'Fabriquer' }).click();
  const install = page.getByRole('link', { name: 'Installer Gribouille' });
  const receive = page.getByRole('link', { name: 'Recevoir Kiro' });
  await expect(install).toHaveClass(/main/, { timeout: 40_000 }); // le temps de tout dessiner
  await expect(receive).not.toHaveClass(/main/);
  const [store] = await Promise.all([page.waitForEvent('popup'), install.click()]);
  expect(store.url()).toContain('https://apps.microsoft.com/');
  await expect(page.getByText('C’est fait ! Passe à l’étape 2.')).toBeVisible();
  await expect(receive).toHaveClass(/main/);
  await checkFile(page, () => receive.click(), 'Kiro', 'Kiro.gribouille');
  await expect(page.getByText('Maintenant, ouvre Kiro.gribouille')).toBeVisible();
  // La prochaine fois, le site se souvient que l'application est déjà là.
  await page.goto('?apercu#/pret/animals-ruse/Rusé');
  await expect(page.getByRole('link', { name: 'Recevoir Rusé' })).toHaveClass(/main/, { timeout: 40_000 });
});

test('sans la publication, rien ne parle du Store', async ({ page }) => {
  await page.goto('#/pret/animals-ruse/Rusé');
  await expect(page.getByRole('heading', { name: 'Rusé est prêt !' })).toBeVisible({ timeout: 40_000 });
  await expect(page.locator('a[href*="apps.microsoft.com"]')).toHaveCount(0);
  await expect(page.getByText('Microsoft Store')).toHaveCount(0);
});

test('la page de confidentialité s’ouvre depuis le bas de page, dans les deux langues', async ({ page }) => {
  await page.goto('');
  await page.getByRole('link', { name: 'Confidentialité' }).click();
  await expect(page.getByRole('heading', { name: 'Ta vie privée' })).toBeFocused();
  await page.locator('.lang').click();
  await expect(page.getByRole('heading', { name: 'Your privacy' })).toBeVisible();
});

test('le navigateur empêche tout envoi ailleurs que vers le site', async ({ page }) => {
  await page.goto('');
  const sent = await page.evaluate(() => fetch('https://odml.pa.googleapis.com/v1/log', { method: 'POST', body: 'x' }).then(() => true, () => false));
  expect(sent).toBe(false);
});

test('une caresse le réjouit', async ({ page }) => {
  await page.goto('#/nom/anime-kiro');
  const pet = page.locator('.big-pet');
  await page.waitForTimeout(4000); // il se dessine, puis salue
  const box = (await pet.boundingBox())!;
  const pink = () => pet.evaluate((c: HTMLCanvasElement) => {
    const { data } = c.getContext('2d')!.getImageData(0, 0, c.width, c.height);
    let n = 0;
    for (let i = 0; i < data.length; i += 4) if (data[i] === 0xff && data[i + 1] === 0x6f && data[i + 2] === 0x91) n++;
    return n;
  });
  expect(await pink()).toBe(0);
  for (let i = 0; i < 5; i++) for (const part of [0.35, 0.5, 0.65, 0.5]) await page.mouse.move(box.x + box.width * part, box.y + box.height / 2);
  await expect.poll(pink).toBeGreaterThan(20);
});

test('tout se fait au clavier', async ({ page }) => {
  await page.goto('#/chercher');
  await page.getByRole('searchbox').focus();
  await page.keyboard.type('panda');
  await expect(page.getByText('1 personnage')).toBeVisible();
  await page.keyboard.press('Tab');
  await page.keyboard.press('Enter');
  await expect(page.getByRole('heading', { name: 'Donne-lui un nom' })).toBeFocused();
  await page.keyboard.press('Tab');
  await page.keyboard.press('Control+A');
  await page.keyboard.press('Delete');
  await page.keyboard.press('Enter');
  await expect(page.getByText('Écris un nom pour continuer.')).toBeVisible();
});

test('une recherche sans résultat explique quoi faire', async ({ page }) => {
  await page.goto('#/chercher');
  await page.getByRole('searchbox').fill('xqzwv');
  await expect(page.getByText('tous nos personnages sont inventés')).toBeVisible();
});

test('une photo sans visage se cadre à la main', async ({ page }) => {
  await page.goto('#/photo');
  await page.locator('input[type=file]').first().setInputFiles(await picture(page));
  await expect(page.getByText('Je n’ai pas trouvé de visage')).toBeVisible({ timeout: 40_000 });
  const view = page.locator('.frame-view');
  const before = await view.screenshot();
  await view.hover();
  await page.mouse.down();
  await page.mouse.move(300, 300, { steps: 4 });
  await page.mouse.up();
  await page.getByRole('button', { name: 'Plus grand' }).click();
  expect(before.equals(await view.screenshot())).toBe(false);
  await page.getByRole('button', { name: 'C’est bon' }).click();
  await page.getByRole('radio', { name: 'Astronaute' }).check();
  await page.getByRole('radio', { name: 'Violet' }).check();
  await page.getByRole('button', { name: 'Continuer' }).click();
  await checkExe(page, () => page.getByRole('button', { name: 'Fabriquer' }).click(), 'Mini-moi', 'Mini-moi.exe');
});

test('un fichier qui n’est pas une image est refusé gentiment', async ({ page }) => {
  await page.goto('#/photo');
  await page.locator('input[type=file]').last().setInputFiles({ name: 'photo.jpg', mimeType: 'image/jpeg', buffer: Buffer.from('bonjour') });
  await expect(page.getByRole('alert')).toContainText('Je n’arrive pas à ouvrir ce fichier');
  await expect(page.getByRole('button', { name: 'Galerie' })).toBeVisible();
});

test('sans modèle de visage, on cadre quand même', async ({ page }) => {
  await page.route('**/vision/**', (route) => route.abort());
  await page.goto('#/photo');
  await page.locator('input[type=file]').first().setInputFiles(await picture(page));
  await expect(page.getByRole('heading', { name: 'Place la tête dans l’ovale' })).toBeVisible();
});

test('sans appareil photo, on propose autre chose', async ({ page }) => {
  await page.addInitScript(() => {
    navigator.mediaDevices.getUserMedia = () => Promise.reject(new DOMException('', 'NotAllowedError'));
  });
  await page.goto('#/camera');
  await expect(page.getByRole('alert')).toContainText('Ton navigateur bloque l’appareil photo');
  await page.getByRole('button', { name: 'Choisir une autre photo' }).click();
  await expect(page.getByRole('heading', { name: 'Où est ta photo ?' })).toBeVisible();
});

test('une coupure pendant la fabrication se répare en réessayant', async ({ page }) => {
  await page.route('**/gribouille-base.bin', (route) => route.abort(), { times: 1 });
  await page.goto('#/pret/animals-ruse/Rusé');
  await expect(page.getByRole('alert')).toContainText('a échoué');
  await checkExe(page, () => page.getByRole('button', { name: 'Réessayer' }).click(), 'Rusé', 'Ruse.exe');
});

for (const [from, to] of [
  ['pret/photo/Moi', 'photo'],
  ['habits', 'photo'],
  ['cadrer', 'photo'],
  ['nom/personne', 'personnages'],
  ['categories/foot/atlantide', 'categories/foot'],
  ['categories/rien', 'categories'],
  ['nimporte/quoi', ''],
])
  test(`l’adresse ${from} ramène à une page utile`, async ({ page }) => {
    await page.goto(`#/${from}`);
    await expect(page.getByRole('heading', { level: 1 })).toBeVisible();
    expect(new URL(page.url()).hash).toBe(`#/${to}`);
  });

test.describe('sur un téléphone', () => {
  test.use({ viewport: { width: 360, height: 740 }, hasTouch: true, isMobile: true, userAgent: 'Mozilla/5.0 (Linux; Android 16) AppleWebKit/537.36 Chrome/143.0.0.0 Mobile Safari/537.36' });

  test('on reçoit un lien à ouvrir sur le PC', async ({ page }) => {
    await page.goto('#/nom/anime-kiro');
    await page.getByRole('button', { name: 'Fabriquer' }).tap();
    await expect(page.getByRole('heading', { name: 'Kiro t’attend sur ton PC' })).toBeVisible();
    await expect(page.getByLabel('Copier le lien').first()).toHaveValue(/#\/nom\/anime-kiro\/Kiro$/);
  });

  test('rien ne dépasse de l’écran, dans les deux langues', async ({ page }) => {
    for (const path of ['', 'photo', 'personnages', 'chercher', 'categories', 'categories/foot', 'categories/cinema/fantasy', 'nom/cinema-professeur-kart', 'pret/cinema-professeur-kart/Professeur', 'confidentialite']) {
      await page.goto(`#/${path}`);
      for (let i = 0; i < 2; i++) {
        await expect(page.getByRole('heading', { level: 1 })).toBeVisible();
        const wide = await page.evaluate(() => [...document.querySelectorAll('main *')].filter((el) => el.getBoundingClientRect().right > innerWidth + 1 && !el.closest('svg')).map((el) => el.className));
        expect(wide, path).toEqual([]);
        await page.locator('.lang').click();
      }
    }
  });
});
