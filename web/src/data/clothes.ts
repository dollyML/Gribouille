import type { Look, Outfit } from '../draw/look';
import type { Text } from './characters';

export interface Clothes {
  id: string;
  name: Text;
  outfit: Outfit;
  second: string;
  extra?: Partial<Look>;
}

const c = (id: string, fr: string, en: string, outfit: Outfit, second: string, extra?: Partial<Look>): Clothes => ({
  id,
  name: { fr, en },
  outfit,
  second,
  ...(extra && { extra }),
});

export const CLOTHES: Clothes[] = [
  c('hoodie', 'Coton ouaté', 'Hoodie', 'hoodie', '#ffffff'),
  c('stripes', 'Marinière', 'Striped top', 'stripes', '#ffffff'),
  c('jersey', 'Foot', 'Football kit', 'jersey', '#ffffff', { jersey: { pattern: 'plain', number: 10 }, prop: 'ball' }),
  c('hero', 'Super-héros', 'Superhero', 'cape', '#e5243b'),
  c('dress', 'Robe', 'Dress', 'dress', '#ffffff'),
  c('suit', 'Costume', 'Suit', 'suit', '#e5243b'),
  c('overalls', 'Salopette', 'Overalls', 'overalls', '#fff1c9'),
  c('jacket', 'Blouson', 'Jacket', 'jacket', '#ffffff'),
  c('ninja', 'Ninja', 'Ninja', 'wrap', '#35303d', { prop: 'sword' }),
  c('space', 'Astronaute', 'Astronaut', 'space', '#4b4f5c'),
  c('wizard', 'Magicien', 'Wizard', 'robe', '#ffd23e', { prop: 'wand' }),
  c('pyjama', 'Pyjama', 'Pyjamas', 'pyjama', '#ffffff'),
];

export const COLORS: { value: string; name: Text }[] = [
  { value: '#e5484d', name: { fr: 'Rouge', en: 'Red' } },
  { value: '#ff8a3d', name: { fr: 'Orange', en: 'Orange' } },
  { value: '#ffd23e', name: { fr: 'Jaune', en: 'Yellow' } },
  { value: '#3faf6c', name: { fr: 'Vert', en: 'Green' } },
  { value: '#3f8ae0', name: { fr: 'Bleu', en: 'Blue' } },
  { value: '#9a7af0', name: { fr: 'Violet', en: 'Purple' } },
  { value: '#ff8fc0', name: { fr: 'Rose', en: 'Pink' } },
  { value: '#4b4a57', name: { fr: 'Noir', en: 'Black' } },
];

/** Deux couleurs trop proches se confondraient : l'accent devient jaune. */
const tooClose = (a: string, b: string): boolean =>
  [1, 3, 5].reduce((sum, at) => sum + Math.abs(parseInt(a.slice(at, at + 2), 16) - parseInt(b.slice(at, at + 2), 16)), 0) < 120;

export function dress(clothes: Clothes, color: string): Pick<Look, 'outfit' | 'jersey' | 'prop'> {
  const second = tooClose(color, clothes.second) ? (tooClose(color, '#ffd23e') ? '#e5243b' : '#ffd23e') : clothes.second;
  return { outfit: [clothes.outfit, color, second], ...clothes.extra };
}
