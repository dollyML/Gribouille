import { describe, expect, it } from 'vitest';
import { CATEGORIES, CHARACTERS, inGenre } from '../../src/data/characters';
import { search } from '../../src/data/search';
import { OUTFITS, PALETTES, TABS, outfitIn, randomParts } from '../../src/data/wardrobe';
import { engineText, readParts, writeParts } from '../../src/look';

describe('personnages', () => {
  it('ont tous une adresse différente', () => {
    const ids = CHARACTERS.map((c) => c.id);
    expect(ids.filter((id, i) => ids.indexOf(id) !== i)).toEqual([]);
    expect(ids.filter((id) => !/^[a-z0-9-]+$/.test(id))).toEqual([]);
  });
  it('remplissent chaque genre', () => {
    const empty = CATEGORIES.flatMap((c) => c.genres.filter((g) => inGenre(c.id, g.id).length < 2).map((g) => `${c.id}/${g.id}`));
    expect(empty).toEqual([]);
  });
  it('appartiennent tous à un genre qui existe', () => {
    const known = new Set(CATEGORIES.flatMap((c) => c.genres.map((g) => `${c.id}/${g.id}`)));
    expect(CHARACTERS.filter((c) => !known.has(`${c.category}/${c.genre}`))).toEqual([]);
  });
  it('ont un nom qui tient dans le champ', () => expect(CHARACTERS.filter((c) => c.name.length > 18)).toEqual([]));
});

describe('recherche', () => {
  const names = (q: string) => search(q).map((c) => c.name);
  it('trouve par nom, sans se soucier des accents ni des majuscules', () => {
    expect(names('KIRO')[0]).toBe('Kiro');
    expect(names('zephyr')).toContain('Reine Zéphyr');
    expect(names('dragos')).toContain('Dragoș');
    expect(names('torbjorn')).toContain('Torbjørn');
  });
  it('pardonne une faute de frappe', () => {
    expect(names('piratte')).toContain('Barbe-Miel');
    expect(names('ninjja')).toContain('Kiro');
  });
  it('comprend un métier, un pays ou une catégorie, en français et en anglais', () => {
    expect(names('chat')).toContain('Moustache');
    expect(names('cat')).toContain('Moustache');
    expect(names('gardienne france')).toEqual(['Aya']);
    expect(names('icône')).toContain('Le Maestro');
  });
  it('ne renvoie rien pour du vide ou du charabia', () => {
    expect(names('   ')).toEqual([]);
    expect(names('!!!')).toEqual([]);
    expect(names('xqzwv')).toEqual([]);
  });
});

describe('apparence', () => {
  it('se relit comme elle a été écrite', () => {
    const text = 'skin=fbdcc4;hair=spiky,3f3566;hat=band,e5243b,ffffff;mark=freckles;mark=star,ffd23e;top=jersey,ffffff,e5243b;number=7';
    expect(writeParts(readParts(text))).toBe(text);
  });
  it('ignore ce qui ne veut rien dire', () => {
    expect(writeParts(readParts('skin=fbdcc4;hair=<b>;bidule=1;hat=cap,rouge;;=;top'))).toBe('skin=fbdcc4');
  });
  it('garde trois petits détails au plus', () => expect(readParts('mark=a;mark=b;mark=c;mark=d').mark).toHaveLength(3));
  it('des personnages est bien écrite', () => {
    for (const { id, look } of CHARACTERS) expect(writeParts(readParts(look.text)).split(';').sort(), id).toEqual(look.text.split(';').sort());
  });
  it('donne la place des yeux sur une photo', () => {
    const photo = { image: null as never, skin: '#fbdcc4', eyes: [{ x: 0.25, y: 0.5 }, { x: 1.2, y: -1 }] };
    expect(engineText({ text: 'skin=fbdcc4', photo })).toBe('skin=fbdcc4;photo=2500,5000,9999,0000');
  });
});

describe('atelier', () => {
  it('les tenues gardent toujours deux couleurs distinctes', () => {
    for (const outfit of OUTFITS) for (const { value } of PALETTES.cloth) {
      const { top } = readParts(outfitIn(outfit, value));
      expect(top, outfit.id).toBeDefined();
      expect(top![1], `${outfit.id} ${value}`).not.toBe(top![2]);
    }
  });
  it('les options ont chacune un style différent', () => {
    for (const group of TABS.flatMap((tab) => tab.groups)) expect(new Set(group.options.map((o) => o.style)).size).toBe(group.options.length);
  });
  it('le hasard donne toujours quelqu’un d’habillé', () => {
    for (let i = 0; i < 300; i++) {
      const parts = randomParts();
      expect(readParts(writeParts(parts))).toEqual(parts);
      expect(parts.body ?? (parts.top && parts.shoes)).toBeTruthy();
    }
  });
});
