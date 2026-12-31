import { execFileSync } from 'node:child_process';
import { existsSync, mkdtempSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, resolve } from 'node:path';
import { describe, expect, it } from 'vitest';
import { fileName } from '../../src/exe/build';
import { ICON_SIZES, findIcon, writeIcon } from '../../src/exe/icon';
import { appendPayload, crc32 } from '../../src/exe/payload';
import { Caress } from '../../src/ui/caress';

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
    const manifest = 'id=abc\nname=Zoé\ncell=140,150,2\nsleep=300000,30000\nanim=idle,24,8,12,10,20,200,280\n';
    writeFileSync(file, appendPayload(bytes('MZ'), new Map([['manifest', bytes(manifest)], ['anim:idle', bytes('png')]])));
    expect(execFileSync(reader, [file], { encoding: 'utf8' })).toBe('Zoé 1 3\n');
    // Sans programme devant, c'est le fichier que l'application du Store ouvre.
    writeFileSync(file, appendPayload(new Uint8Array(), new Map([['manifest', bytes(manifest)], ['anim:idle', bytes('png')]])));
    expect(execFileSync(reader, [file], { encoding: 'utf8' })).toBe('Zoé 1 3\n');
  });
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

describe('caresse', () => {
  const caresses = (xs: number[], step: number) => {
    const caress = new Caress();
    return xs.filter((x, i) => caress.move(x, i * step)).length;
  };
  it('un va-et-vient compte', () => expect(caresses([40, 60, 80, 60, 40, 60, 80, 60, 40], 40)).toBe(1));
  it('traverser, trembler ou traîner ne compte pas', () => {
    expect(caresses([0, 20, 40, 60, 80, 100, 120, 140], 20)).toBe(0);
    expect(caresses([40, 44, 40, 44, 40, 44, 40, 44, 40, 44], 20)).toBe(0);
    expect(caresses([40, 80, 40, 80, 40, 80], 600)).toBe(0);
  });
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
