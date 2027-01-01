import { execFileSync } from 'node:child_process';
import { existsSync, mkdtempSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, resolve } from 'node:path';
import { describe, expect, it } from 'vitest';
import { fileName, manifest } from '../../src/exe/build';
import { ICON_SIZES, findIcon, writeIcon } from '../../src/exe/icon';
<<<<<<< HEAD
import { appendPayload, crc32 } from '../../src/exe/payload';
=======
import { appendPayload, crc32, readPayload } from '../../src/exe/payload';
import { MOST, keepOutfit, outfitOf, readOutfits } from '../../src/outfits';
import { readParts } from '../../src/look';
>>>>>>> ancien-compagnon

const bytes = (text: string) => new TextEncoder().encode(text);

describe('données ajoutées au .exe', () => {
  it('calcule le même crc32 que le programme', () => expect(crc32(bytes('123456789'))).toBe(0xcbf43926));

  it('garde le programme intact et finit par la signature', () => {
    const exe = bytes('MZ programme');
    const out = appendPayload(exe, new Map([['manifest', bytes('abc')]]));
    expect(out.slice(0, exe.length)).toEqual(exe);
    expect(new TextDecoder().decode(out.slice(-8))).toBe('GRIBOUI1');
    expect(new DataView(out.buffer).getUint32(out.length - 16, true)).toBe(6 + 8 + 3);
  });

  // Le vrai lecteur C++ relit ce que le site écrit (compilé par companion/, présent en intégration continue).
  const reader = resolve(import.meta.dirname, '../../../build/tests/read_payload');
  it.skipIf(!existsSync(reader))('se relit en C++', () => {
    const file = join(mkdtempSync(join(tmpdir(), 'gribouille-')), 'essai.exe');
    const text = manifest({ look: { text: 'skin=fbdcc4;hat=cap,e5243b' }, name: 'Zoé', nature: 'shy', lang: 'fr' }, 'abc');
    const entries = new Map([['manifest', bytes(text)], ['photo', bytes('png')]]);
    writeFileSync(file, appendPayload(bytes('MZ'), entries));
    expect(execFileSync(reader, [file], { encoding: 'utf8' })).toBe('Zoé fr shy skin=fbdcc4;hat=cap,e5243b 3\n');
    // Sans programme devant, c'est le fichier que l'application du Store ouvre.
    writeFileSync(file, appendPayload(new Uint8Array(), entries));
    expect(execFileSync(reader, [file], { encoding: 'utf8' })).toBe('Zoé fr shy skin=fbdcc4;hat=cap,e5243b 3\n');
  });
});

describe('fichier relu par l’atelier', () => {
  const entries = new Map([['manifest', bytes('name=Zoé')], ['photo', bytes('png')]]);
  it('rend ce qu’on y a mis', () => expect(readPayload(appendPayload(bytes('MZ'), entries))).toEqual(entries));
  it('refuse un fichier abîmé, coupé ou vide', () => {
    const file = appendPayload(new Uint8Array(), entries);
    file[10]! ^= 1;
    for (const bad of [file, file.slice(4), file.slice(0, -4), new Uint8Array()]) expect(() => readPayload(bad)).toThrow();
  });
});

describe('garde-robe', () => {
  it('ne garde que ce qu’il porte', () => expect(outfitOf(readParts('skin=fbdcc4;hair=short,5b3a29;top=tee,ff7a3d;hat=cap,e5243b'))).toBe('hat=cap,e5243b;top=tee,ff7a3d'));
  it('met la dernière en premier, sans doublon ni débordement', () => {
    expect(keepOutfit(['a', 'b', 'c'], 'c')).toEqual(['c', 'a', 'b']);
    expect(keepOutfit(['a'], '')).toEqual(['a']);
    expect(keepOutfit(Array.from({ length: MOST }, (_, i) => `${i}`), 'x')).toHaveLength(MOST);
  });
  it('oublie les lignes vides ou abîmées', () => expect(readOutfits(['', 'n’importe quoi', 'top=tee,ff7a3d', 'top=tee,ff7a3d'])).toEqual(['top=tee,ff7a3d']));
});

describe('icône', () => {
  it('remplace les pixels provisoires, du bas vers le haut', () => {
    const size = 16;
    const exe = new Uint8Array(5000);
    for (let i = 0; i < size * size; i++) exe.set([0x47, 0x52, 0x49, size], 100 + i * 4);
    expect(findIcon(exe, size)).toBe(100);
    const rgba = new Uint8ClampedArray(size * size * 4);
    rgba.set([1, 2, 3, 4]); // coin en haut à gauche
    expect(writeIcon(exe, size, rgba)).toBe(true);
    expect([...exe.slice(100 + 15 * size * 4, 104 + 15 * size * 4)]).toEqual([3, 2, 1, 4]);
    expect(findIcon(exe, size)).toBe(-1);
  });
  it('connaît toutes les tailles du .exe', () => expect(ICON_SIZES).toEqual([256, 64, 48, 32, 16]));
});

describe('nom du fichier', () => {
  it.each([
    ['Kiro', 'Kiro.exe'],
    ['Zoé & co', 'Zoe & co.exe'],
    ['a/b:c*?', 'abc.exe'],
    ['CON', 'Gribouille.exe'],
    ['...', 'Gribouille.exe'],
    ['زهرة', 'Gribouille.exe'],
    ['🐱', 'Gribouille.exe'],
  ])('%s devient %s', (name, expected) => expect(fileName(name, '.exe')).toBe(expected));
  it('le fichier de l’application garde le même nom', () => expect(fileName('Zoé', '.gribouille')).toBe('Zoe.gribouille'));
});
