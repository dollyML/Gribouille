import { readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { beforeAll, describe, expect, it, vi } from 'vitest';
import { COATS, OUTFITS, TABS, outfitIn } from '../../src/data/wardrobe';
import { type Life, Puppet, type Still, type World, phrase, startEngine } from '../../src/engine/engine';
import { type Part, readParts, writeParts } from '../../src/look';

// Le seul morceau du navigateur dont le moteur se sert.
class Image {
  readonly data: Uint8ClampedArray;
  constructor(readonly width: number, readonly height: number) {
    this.data = new Uint8ClampedArray(width * height * 4);
  }
}
vi.stubGlobal('ImageData', Image);
beforeAll(() => startEngine(readFileSync(resolve(import.meta.dirname, '../../src/engine/engine.wasm'))));

const picture = (text: string, kind: Still = 'sitting'): string => Buffer.from(new Puppet({ text }).still(kind, 132, 162, 1, 66, 135).data).toString('base64');
const HUMAN = 'skin=f3c9a5;eyes=big,3f7fbf;hair=short,5b3a29;top=tee,e5243b,ffffff;bottom=jeans,4a63a8;shoes=sneakers,ffffff';

describe('moteur', () => {
  it('sait dessiner chaque choix de l’atelier', () => {
    const twins: string[] = [];
    for (const group of TABS.flatMap((tab) => tab.groups)) {
      const seen = new Map<string, string>();
      for (const { style } of group.options) {
        const parts = readParts(group.slot === 'pattern' ? HUMAN.replace('tee', 'jersey') : HUMAN);
        const part = (group.tints === 0 && group.slot !== 'mouth' ? [style] : [style, '9a7af0', 'ffd23e']) as Part;
        if (!style) delete parts[group.slot];
        else if (group.slot === 'body') Object.assign(parts, { skin: [COATS[style]![0]], body: [style, COATS[style]![1], COATS[style]![2]] });
        else if (group.slot === 'mark') parts.mark = [part];
        else parts[group.slot] = part;
        const drawn = picture(writeParts(parts), 'standing');
        if (seen.has(drawn)) twins.push(`${group.slot} : ${style} = ${seen.get(drawn)}`);
        seen.set(drawn, style || 'rien');
      }
    }
    expect(twins).toEqual([]);
  });
  it('sait dessiner chaque tenue', () => {
    const drawn = OUTFITS.map((outfit) => picture(`skin=f3c9a5;${outfitIn(outfit, '3f8ae0')}`));
    expect(new Set(drawn).size).toBe(OUTFITS.length);
  });

  const world = (now: number, more: Partial<World> = {}): World => ({
    now, left: 0, right: 1000, home: 500, cursor: null, idle: 0, date: new Date(2027, 4, 12, 15), battery: -1, charging: false, sky: 'unknown', celsius: null, seasonal: true, ...more,
  });
  const live = (puppet: Puppet, from: number, seconds: number, more: Partial<World> = {}): Life[] =>
    Array.from({ length: seconds * 20 }, (_, i) => puppet.update(world(from + i / 20, more)));

  it('arrive, parle, puis s’en va quand on lui dit au revoir', () => {
    const puppet = new Puppet({ text: HUMAN });
    puppet.wake('lively', 7, world(1000));
    const first = live(puppet, 1000, 4);
    const said = first.find((life) => life.says)!;
    expect(phrase(said.says, true, 0).length).toBeGreaterThan(2);
    expect(phrase(said.says, false, 0)).not.toBe(phrase(said.says, true, 0));
    puppet.leave();
    expect(live(puppet, 1004, 8).some((life) => life.gone)).toBe(true);
  });
  it('se promène quand on s’absente et revient à sa place', () => {
    const puppet = new Puppet({ text: HUMAN });
    puppet.wake('lively', 7, world(1000));
    live(puppet, 1000, 5);
    const walk = live(puppet, 1005, 60, { idle: 400 });
    expect(Math.max(...walk.map((life) => Math.abs(life.x - 500)))).toBeGreaterThan(60);
    const back = live(puppet, 1065, 25);
    expect(Math.abs(back.at(-1)!.x - 500)).toBeLessThan(2);
  });
});
