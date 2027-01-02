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

async function checkFile(page: Page, click: () => Promise<void>, name: string, file: string, nature = 'surprise', photo = false): Promise<Buffer> {
  const [download] = await Promise.all([page.waitForEvent('download'), click()]);
  expect(download.suggestedFilename()).toBe(file);
  const path = await download.path();
  const reader = resolve(import.meta.dirname, '../../../build/tests/read_payload');
  if (existsSync(reader)) expect(execFileSync(reader, [path], { encoding: 'utf8' })).toMatch(new RegExp(`^${name} fr ${nature} \\S*skin=\\S+ ${photo ? '\\d{3,}' : '0'}\n$`));
  const bytes = readFileSync(path);
  expect(bytes.subarray(-8).toString()).toBe('GRIBOUI1');
  return bytes;
}

async function checkExe(page: Page, click: () => Promise<void>, name: string, file: string, nature?: string, photo?: boolean): Promise<void> {
  expect((await checkFile(page, click, name, file, nature, photo)).subarray(0, 2).toString()).toBe('MZ');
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
  await page.getByRole('radio', { name: 'Timide' }).check();
  await checkExe(page, () => page.getByRole('button', { name: 'Fabriquer' }).click(), 'Zoé', 'Zoe.exe', 'shy');
  await expect(page.getByRole('heading', { name: 'Zoé est prêt !' })).toBeVisible();
  await page.goBack();
  await expect(page.getByLabel('Son nom')).toBeVisible();
  await expect(page.getByRole('radio', { name: 'Timide' })).toBeChecked();
});

test('la vitrine ne fabrique rien : elle mène au Store', async ({ page, context }) => {
  await context.route('https://apps.microsoft.com/**', (route) => route.fulfill({ body: 'Microsoft Store' }));
  await page.goto('?apercu#/nom/anime-kiro');
  await expect(page.getByRole('heading', { name: 'Un petit compagnon vit sur ta barre des tâches' })).toBeVisible();
  await expect(page.getByRole('link', { name: 'Ma photo' })).toHaveCount(0);
  const get = page.getByRole('link', { name: 'Obtenir Gribouille' });
  await expect(get).toHaveCount(2);
  const [store] = await Promise.all([page.waitForEvent('popup'), get.first().click()]);
  expect(store.url()).toContain('https://apps.microsoft.com/');
});

test.describe('dans la fenêtre de l’application', () => {
  test.beforeEach(({ page }) => page.addInitScript(() => {
    // Ce que fait companion/src/win/atelier.cpp. La mémoire de l'onglet remplace les fichiers du PC.
    const heard: ((event: { data: string }) => void)[] = [];
    const answer = (data: string) => setTimeout(() => heard.forEach((listen) => listen({ data })));
    const kept = (key: string) => sessionStorage.getItem(key) ?? '';
    const webview = {
      addEventListener: (_: string, listen: (event: { data: string }) => void) => heard.push(listen),
      postMessage(text: string) {
        const [what = '', ...rest] = text.split('\n');
        if (what === 'bonjour') return answer(`bonjour\n${kept('voila')}\n${kept('tenues').replaceAll('\n', '|')}|`);
        sessionStorage.setItem(what, rest.join('\n'));
        if (what === 'voila') answer(kept('panne') ? 'rate' : 'voila');
      },
    };
    Object.assign(window, { chrome: { webview } });
  }));
  const sent = (page: Page, what: string) => page.evaluate((key) => sessionStorage.getItem(key), what);
  /** Ce que dit le fichier reçu par l'application. */
  const manifest = async (page: Page) => {
    const text = Buffer.from((await sent(page, 'voila')) ?? '', 'base64').toString();
    return Object.fromEntries(['id', 'name', 'nature', 'look'].map((key) => [key, new RegExp(`\n${key}=([^\n]*?)(?=\n|\0|$|GRIBOUI)`).exec(text)?.[1]]));
  };
  const create = async (page: Page, who: string, name: string) => {
    await page.goto(`#/nom/${who}`);
    await page.getByRole('button', { name: 'C’est parti !' }).click();
    await expect(page.getByRole('heading', { name: `${name} est sur ta barre des tâches !` })).toBeVisible({ timeout: 20_000 });
  };

  test('le premier arrive sans télécharger, puis on ferme', async ({ page }) => {
    page.on('download', () => {
      throw new Error('rien à télécharger ici');
    });
    await page.goto('');
    await expect(page.getByRole('heading', { name: 'Qui va vivre sur ta barre des tâches ?' })).toBeVisible();
    await page.getByRole('link', { name: 'L’atelier' }).click();
    await page.getByRole('button', { name: 'Continuer' }).click();
    await page.getByLabel('Son nom').fill('Zoé');
    await page.getByRole('button', { name: 'C’est parti !' }).click();
    await page.getByRole('button', { name: 'Fermer l’atelier' }).click({ timeout: 20_000 });
    expect(await manifest(page)).toMatchObject({ name: 'Zoé', nature: 'surprise' });
    expect(await sent(page, 'fermer')).toBe('');
  });

  test('on le change : il reste le même, et ses tenues sont gardées', async ({ page }) => {
    await create(page, 'anime-kiro', 'Kiro');
    const before = await manifest(page);
    await page.goto('');
    await page.reload();
    await page.getByRole('button', { name: 'Le changer' }).click();
    await page.getByRole('tab', { name: 'Tenues' }).click();
    await expect(page.locator('.kept .cloth')).toHaveCount(1); // celle du départ
    await page.getByRole('radio', { name: 'Astronaute' }).check();
    await page.getByRole('button', { name: 'C’est bon !' }).click();
    await expect(page.getByText('C’est fait, regarde-le !')).toBeVisible();
    const after = await manifest(page);
    expect(after).toMatchObject({ id: before.id, name: 'Kiro' });
    expect(after.look).not.toBe(before.look);
    await expect(page.locator('.kept .cloth')).toHaveCount(2);
    await page.getByRole('radio', { name: 'Tenue 2' }).check();
    await page.getByRole('button', { name: 'C’est bon !' }).click();
    await expect.poll(async () => (await manifest(page)).look).toBe(before.look);
    await page.getByRole('radio', { name: 'Tenue 2' }).hover();
    await page.getByRole('button', { name: 'Jeter cette tenue (Tenue 2)' }).click();
    await expect(page.locator('.kept .cloth')).toHaveCount(1);
    expect((await sent(page, 'tenues'))!.split('\n')).toHaveLength(1);
    await page.getByRole('button', { name: 'Nom et caractère' }).click();
    await page.getByLabel('Son nom').fill('Kirito');
    await page.getByRole('button', { name: 'C’est bon !' }).click();
    await expect(page.getByRole('heading', { name: 'Kirito est sur ta barre des tâches !' })).toBeVisible();
    expect(await manifest(page)).toMatchObject({ id: before.id, name: 'Kirito' });
  });

  for (const [choice, same] of [['Il remplace Kiro', true], ['Il vient avec Kiro', false]] as const)
    test(`un deuxième : ${choice}`, async ({ page }) => {
      await create(page, 'anime-kiro', 'Kiro');
      const { id } = await manifest(page);
      await page.goto('');
      await page.goto('#/nom/animals-ruse');
      await page.getByRole('button', { name: 'C’est parti !' }).click();
      await page.getByRole('button', { name: choice }).click();
      await expect(page.getByRole('heading', { name: 'Rusé est sur ta barre des tâches !' })).toBeVisible({ timeout: 20_000 });
      expect((await manifest(page)).id === id).toBe(same);
    });

  test('une photo se change sans la redonner', async ({ page }) => {
    await page.goto('#/photo');
    await page.locator('input[type=file]').first().setInputFiles(await picture(page));
    await page.getByRole('button', { name: 'C’est bon' }).click({ timeout: 40_000 });
    await page.getByRole('button', { name: 'Continuer' }).click();
    await page.getByRole('button', { name: 'C’est parti !' }).click();
    await expect(page.getByRole('heading', { name: 'Mini-moi est sur ta barre des tâches !' })).toBeVisible({ timeout: 20_000 });
    const before = await manifest(page);
    await page.goto('');
    await page.reload();
    await page.getByRole('button', { name: 'Le changer' }).click();
    await expect(page.getByRole('button', { name: 'Mieux placer la tête' })).toHaveCount(0);
    await page.getByRole('tab', { name: 'Tenues' }).click();
    await page.getByRole('radio', { name: 'Astronaute' }).check();
    await page.getByRole('button', { name: 'C’est bon !' }).click();
    await expect(page.getByText('C’est fait, regarde-le !')).toBeVisible();
    const after = await manifest(page);
    const shape = (look = '') => /;photo=[\d,]+/.exec(look)?.[0];
    expect(after.id).toBe(before.id);
    expect(shape(after.look)).toBe(shape(before.look));
  });

  test('si l’application n’arrive pas à le ranger, on le dit', async ({ page }) => {
    await page.goto('#/nom/anime-kiro');
    await page.evaluate(() => sessionStorage.setItem('panne', 'oui'));
    await page.getByRole('button', { name: 'C’est parti !' }).click();
    await expect(page.getByRole('alert')).toContainText('n’a pas pu s’installer', { timeout: 20_000 });
    await page.evaluate(() => sessionStorage.removeItem('panne'));
    await page.getByRole('button', { name: 'Réessayer' }).click();
    await expect(page.getByRole('heading', { name: 'Kiro est sur ta barre des tâches !' })).toBeVisible({ timeout: 20_000 });
  });
});

test('la garde-robe du site dure d’une visite à l’autre', async ({ page }) => {
  await page.goto('#/atelier/skin=fbdcc4;hair=short,5b3a29;top=tee,ff7a3d,fff3c9');
  await page.getByRole('button', { name: 'Garder cette tenue' }).click();
  await expect(page.getByRole('button', { name: 'Tenue gardée' })).toBeDisabled();
  await page.goto('#/atelier/body=cat;skin=f29a4a');
  await page.reload();
  await page.getByRole('tab', { name: 'Tenues' }).click();
  await page.getByRole('radio', { name: 'Tenue 1', exact: true }).check();
  await expect(page).toHaveURL(/body=cat.*top=tee,ff7a3d/);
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

/** Où il est dans la page, au milieu de son visage. */
async function face(page: Page): Promise<{ x: number; y: number }> {
  const box = (await page.locator('.stage').boundingBox())!;
  return { x: box.x + box.width / 2, y: box.y + box.height - 125 };
}

test('une caresse le réjouit, des clics le fâchent', async ({ page }) => {
  await page.goto('#/nom/anime-kiro');
  const says = page.locator('.says');
  await expect(says).toHaveClass(/on/, { timeout: 10_000 }); // il se dessine, puis salue
  await expect(says).not.toHaveClass(/on/, { timeout: 10_000 });
  const { x, y } = await face(page);
  for (let i = 0; i < 8; i++) for (const dx of [-25, 0, 25, 0]) await page.mouse.move(x + dx, y);
  await expect(says).toHaveText(/Hihi|Encore|doux/, { timeout: 10_000 });
  for (let i = 0; i < 6; i++) {
    await page.mouse.click(x, y);
    await page.waitForTimeout(250);
  }
  await expect(says).toHaveText(/Hé|Aïe|chatouille|Arrête|Encore \?|boude|Hmpf/, { timeout: 10_000 });
});

test.describe('sur l’accueil', () => {
  const desk = '.desk .stage';
  test.beforeEach(async ({ page }) => {
    await page.goto('');
    await expect(page.locator(desk)).toHaveAttribute('data-doing', /./, { timeout: 15_000 }); // il s'est dessiné
  });
  const chip = (page: Page, name: string) => page.getByRole('group', { name: 'Fais-lui vivre quelque chose' }).getByRole('button', { name, exact: true });

  test('il réagit à la météo', async ({ page }) => {
    // Plein été, nuit glaciale, pluie, neige, puis le vrai temps.
    const weather = chip(page, 'Météo');
    await weather.click();
    await expect(page.locator('.desk')).toHaveAttribute('data-sky', 'sun');
    await weather.click();
    await expect(page.locator('.desk')).toHaveAttribute('data-sky', 'night');
    await expect(page.locator('.clock')).toHaveText(/23/);
    for (let i = 0; i < 3; i++) await weather.click();
    await expect(page.locator('.desk')).toHaveAttribute('data-sky', 'plain');
  });

  test('il grimpe sur la fenêtre, et part avec elle', async ({ page }) => {
    await chip(page, 'Grimper').click();
    await expect(page.locator(desk)).toHaveAttribute('data-perched', 'true', { timeout: 30_000 });
    await expect(page.locator(desk)).not.toHaveAttribute('data-doing', /climb|leap/); // installé, il fait ce qu'il veut
    const pane = page.locator('.desk .pane');
    const before = (await pane.boundingBox())!;
    await page.mouse.move(before.x + 12, before.y + before.height - 8);
    await page.mouse.down();
    await page.mouse.move(before.x + 132, before.y + before.height - 8, { steps: 20 });
    await page.mouse.up();
    expect((await pane.boundingBox())!.x).toBeGreaterThan(before.x + 60);
    await page.waitForTimeout(1500);
    await expect(page.locator(desk)).toHaveAttribute('data-perched', 'true');
  });

  test('il danse sur la musique, puis s’arrête avec elle', async ({ page }) => {
    await chip(page, 'Musique').click();
    await expect(chip(page, 'Musique')).toHaveAttribute('aria-pressed', 'true');
    await expect(page.locator(desk)).toHaveAttribute('data-doing', 'groove', { timeout: 40_000 });
    await chip(page, 'Musique').click();
    await expect(chip(page, 'Musique')).toHaveAttribute('aria-pressed', 'false');
    await expect(page.locator(desk)).not.toHaveAttribute('data-doing', 'groove', { timeout: 10_000 });
  });

  test('il adopte un animal', async ({ page }) => {
    await expect(page.locator(desk)).toHaveAttribute('data-pet', 'false');
    await chip(page, 'Son animal').click();
    await expect(page.locator(desk)).toHaveAttribute('data-pet', 'true', { timeout: 15_000 });
  });

  test('ses six instants s’animent, et les douze animaux s’habillent', async ({ page }) => {
    const print = (selector: string) => page.locator(selector).evaluateAll((all) => all.map((el) => {
      const canvas = el as HTMLCanvasElement;
      const data = canvas.getContext('2d')!.getImageData(0, 0, canvas.width, canvas.height).data;
      return data.reduce((sum, value, i) => (sum * 31 + value * (i % 251)) % 1000003, 7);
    }));
    await page.getByRole('heading', { name: 'Il vit avec toi' }).scrollIntoViewIfNeeded();
    await expect(page.locator('.moment')).toHaveCount(6);
    for (const moment of await page.locator('.moment').all()) await moment.hover();
    expect(new Set(await print('.moment-pet')).size).toBe(6);
    await page.getByRole('button', { name: 'Habille-les tous' }).scrollIntoViewIfNeeded();
    await expect(page.locator('.beast')).toHaveCount(12);
    await expect.poll(async () => new Set(await print('.beast-pet')).size).toBe(12);
    await page.waitForTimeout(500);
    const before = await print('.beast-pet');
    await page.getByRole('button', { name: 'Habille-les tous' }).click();
    await page.waitForTimeout(6000); // le temps de leurs tours
    const after = await print('.beast-pet');
    expect(after.filter((value, i) => value === before[i])).toEqual([]);
  });
});

test('l’atelier : choisir, annuler, retrouver son avatar, le recevoir', async ({ page }) => {
  await page.goto('#/atelier/skin=fbdcc4;hair=short,5b3a29;top=tee,ff7a3d,fff3c9;bottom=jeans,4a63a8;shoes=sneakers,ffffff');
  await page.getByRole('tab', { name: 'Cheveux' }).click();
  await page.getByRole('radio', { name: 'Afro' }).check();
  await page.getByRole('radiogroup', { name: 'Couleur 1' }).getByRole('radio', { name: 'Violet' }).check();
  await expect(page).toHaveURL(/hair=afro,9a7af0/);
  await page.getByRole('button', { name: 'Annuler' }).click();
  await expect(page).toHaveURL(/hair=afro,5b3a29/);
  await expect(page.getByRole('radio', { name: 'Afro' })).toBeChecked();
  await page.getByRole('tab', { name: 'Chapeaux' }).click();
  await page.getByRole('radio', { name: 'Bandana' }).check();
  await page.getByRole('tab', { name: 'Hauts' }).click();
  await page.getByRole('radio', { name: 'Maillot' }).check();
  await page.getByLabel('Numéro du maillot').fill('27');
  await expect(page).toHaveURL(/number=27/);
  await page.reload();
  await expect(page.getByLabel('Numéro du maillot')).toHaveCount(0);
  await page.getByRole('tab', { name: 'Hauts' }).click();
  await expect(page.getByLabel('Numéro du maillot')).toHaveValue('27');
  await page.getByRole('button', { name: 'Continuer' }).click();
  await expect(page.getByLabel('Son nom')).toHaveValue('Gribouille');
  await checkExe(page, () => page.getByRole('button', { name: 'Fabriquer' }).click(), 'Gribouille', 'Gribouille.exe');
});

test('dans l’atelier, un robot n’a ni cheveux ni chemise', async ({ page }) => {
  await page.goto('#/atelier');
  await page.getByRole('tab', { name: 'Qui ?' }).click();
  await page.getByRole('radio', { name: 'Robot' }).check();
  await expect(page.getByRole('tab', { name: 'Cheveux' })).toHaveCount(0);
  await expect(page.getByRole('tab', { name: 'Hauts' })).toHaveCount(0);
  await page.getByRole('radio', { name: 'Humain' }).check();
  await expect(page.getByRole('tab', { name: 'Cheveux' })).toBeVisible();
});

test('un personnage peut changer de style', async ({ page }) => {
  await page.goto('#/nom/anime-kiro');
  await page.getByRole('button', { name: 'Changer son style' }).click();
  await expect(page).toHaveURL(/atelier\/skin=f3c9a5.*hair=spiky/);
  await expect(page.getByRole('heading', { name: 'Crée ton compagnon' })).toBeVisible();
});

test('si le moteur ne charge pas, on propose de réessayer', async ({ page }) => {
  await page.route('**/*.wasm', (route) => route.abort());
  await page.goto('');
  await expect(page.getByRole('heading', { name: 'Gribouille n’a pas pu sortir ses crayons' })).toBeVisible();
  await expect(page.getByRole('button', { name: 'Réessayer' })).toBeVisible();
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
  await expect(page.getByRole('radio', { name: 'Astronaute' })).toBeChecked();
  await expect(page.getByRole('tab', { name: 'Cheveux' })).toHaveCount(0); // ce sont ceux de la photo
  await page.getByRole('button', { name: 'Continuer' }).click();
  await checkExe(page, () => page.getByRole('button', { name: 'Fabriquer' }).click(), 'Mini-moi', 'Mini-moi.exe', 'surprise', true);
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
  ['atelier/photo', 'photo'],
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
    await expect(page.getByLabel('Copier le lien').first()).toHaveValue(/#\/nom\/anime-kiro\/Kiro\/surprise$/);
  });

  test('rien ne dépasse de l’écran, dans les deux langues', async ({ page }) => {
    // Le dessin d'un animal a des marges vides, plus larges que sa case : ses tours y débordent.
    for (const path of ['', 'photo', 'personnages', 'chercher', 'categories', 'categories/foot', 'categories/cinema/fantasy', 'atelier/body=cat;skin=f29a4a', 'nom/cinema-professeur-kart', 'pret/cinema-professeur-kart/Professeur', 'confidentialite']) {
      await page.goto(`#/${path}`);
      for (let i = 0; i < 2; i++) {
        await expect(page.getByRole('heading', { level: 1 })).toBeVisible();
        const wide = await page.evaluate(() => [...document.querySelectorAll('main *')].filter((el) => el.getBoundingClientRect().right > innerWidth + 1 && !el.closest('svg, .chips, .tabs, .colors, .desk > .stage, .desk .taskbar, .beast-pet')).map((el) => el.className));
        expect(wide, path).toEqual([]);
        expect(await page.evaluate(() => document.documentElement.scrollWidth - innerWidth), path).toBeLessThanOrEqual(0);
        await page.locator('.lang').click();
      }
    }
  });
});
