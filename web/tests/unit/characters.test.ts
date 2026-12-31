import { describe, expect, it } from 'vitest';
import { CATEGORIES, CHARACTERS, inGenre } from '../../src/data/characters';
import { CLOTHES, COLORS, dress } from '../../src/data/clothes';
import { search } from '../../src/data/search';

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

describe('vêtements', () => {
  it('gardent toujours deux couleurs distinctes', () => {
    for (const clothes of CLOTHES) for (const { value } of COLORS) {
      const [, main, second] = dress(clothes, value).outfit;
      expect(main).not.toBe(second);
    }
  });
});
