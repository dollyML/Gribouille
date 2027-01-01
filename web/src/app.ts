// Ces pages servent aussi d'atelier à l'application Windows : elle les montre dans sa fenêtre, et on lui parle par messages.
// L'autre côté : companion/src/win/atelier.cpp.
import { type Companion, buildFile } from './exe/build';
import { readPayload } from './exe/payload';
import { type Look, readParts, writeParts } from './look';
import { restorePhoto, state } from './state';
import { readOutfits } from './outfits';

interface Host {
  postMessage(text: string): void;
  addEventListener(kind: 'message', heard: (event: { data: string }) => void): void;
}
const host = (window as unknown as { chrome?: { webview?: Host } }).chrome?.webview;

/** Vrai dans la fenêtre de l'application, faux sur le site. */
export const inApp = host !== undefined;

const fromBase64 = (text: string): Uint8Array => Uint8Array.from(atob(text), (letter) => letter.charCodeAt(0));
function toBase64(bytes: Uint8Array): string {
  let text = '';
  for (let i = 0; i < bytes.length; i += 0x8000) text += String.fromCharCode(...bytes.subarray(i, i + 0x8000));
  return btoa(text);
}

const waiting = new Map<string, (rest: string) => void>();
host?.addEventListener('message', ({ data }) => {
  const [what = '', ...rest] = data.split('\n');
  waiting.get(what)?.(rest.join('\n'));
});

/** Le compagnon déjà assis sur la barre, et sa garde-robe. */
export async function meet(): Promise<void> {
  if (!host) return;
  const answer = await new Promise<string>((resolve) => {
    waiting.set('bonjour', resolve);
    host.postMessage('bonjour');
  });
  const [file = '', outfits = ''] = answer.split('\n');
  state.outfits = readOutfits(outfits.split('|'));
  if (file) await remember(fromBase64(file)).catch((error: unknown) => console.warn(error));
}

/** Relit un fichier de compagnon, pour pouvoir le changer. */
async function remember(bytes: Uint8Array): Promise<void> {
  const entries = readPayload(bytes);
  const line = (key: string) => new RegExp(`^${key}=(.*)$`, 'm').exec(new TextDecoder().decode(entries.get('manifest')))?.[1] ?? '';
  if (!line('id') || !line('look')) return;
  const picture = entries.get('photo');
  const text = writeParts(readParts(line('look')));
  state.mine = { id: line('id'), name: line('name'), nature: line('nature'), look: { text } };
  if (!picture) return;
  const image = await createImageBitmap(new Blob([picture as Uint8Array<ArrayBuffer>], { type: 'image/png' }));
  const at = (/;photo=([\d,]+)/.exec(line('look'))?.[1] ?? '').split(',').map((n) => Number(n) / 9999);
  state.mine.look.photo = restorePhoto(image, readParts(text).skin?.[0] ?? 'f3c9a5', at.length === 4 ? [{ x: at[0]!, y: at[1]! }, { x: at[2]!, y: at[3]! }] : []);
}

/** L'assoit sur la barre des tâches. `id` : il prend la place de celui-là, et garde son amitié, ses étoiles et ses animaux. */
export async function bring(companion: Companion, id?: string): Promise<void> {
  const file = await buildFile(null, companion, id);
  const went = await new Promise<boolean>((resolve) => {
    waiting.set('voila', () => resolve(true));
    waiting.set('rate', () => resolve(false));
    host!.postMessage(`voila\n${toBase64(file)}`);
  });
  if (!went) throw new Error('l’application n’a pas pu ranger ce compagnon');
  await remember(file);
}

export const sendOutfits = (outfits: string[]): void => host?.postMessage(`tenues\n${outfits.join('\n')}`);
export const closeWindow = (): void => host?.postMessage('fermer');

export type Mine = { id: string; name: string; nature: string; look: Look };
