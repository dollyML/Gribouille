import { readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { beforeAll, describe, expect, it, vi } from 'vitest';
import { MOMENTS, Story } from '../../src/data/moments';
import { COATS, OUTFITS, TABS, fits, outfitIn } from '../../src/data/wardrobe';
import { ACTS, APPS, ASKS, Beast, type Life, MOODS, Puppet, SPECIES, type Still, type World, phrase, speciesName, startEngine } from '../../src/engine/engine';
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
  it('parle la même langue que le site : mêmes gestes, mêmes demandes, dans le même ordre', () => {
    const source = readFileSync(resolve(import.meta.dirname, '../../../engine/brain.h'), 'utf8').replace(/\/\/.*/g, '');
    const names = (list: string): string[] => source.match(new RegExp(`enum class ${list} : std::uint8_t \\{([^}]*)\\}`))![1]!.split(',').map((name) => name.trim().toLowerCase()).filter(Boolean);
    expect([...ASKS]).toEqual(names('Ask'));
    expect([...ACTS]).toEqual(names('Act'));
    expect([...MOODS]).toEqual(names('Mood'));
    expect([...APPS]).toEqual(names('App'));
  });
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
  it('montre chaque chapeau et chaque accessoire sur tout le monde', () => {
    const groups = TABS.flatMap((tab) => tab.groups), styles = (slot: string) => groups.find((group) => group.slot === slot)!.options.map((option) => option.style);
    const everyone = [...styles('hair').map((hair) => HUMAN.replace('hair=short', `hair=${hair}`)), ...styles('body').filter(Boolean).map((body) => `skin=${COATS[body]![0]};body=${body},${COATS[body]![1]},${COATS[body]![2]};top=tee,e5243b`)];
    const hidden: string[] = [];
    for (const one of everyone) {
      const parts = readParts(one);
      for (const group of groups.filter((g) => ['hat', 'glasses', 'neck', 'back', 'hand'].includes(g.slot) && fits(g, parts, false))) {
        const without = picture(one);
        for (const { style } of group.options) if (style && picture(writeParts({ ...parts, [group.slot]: [style, '9a7af0', 'ffd23e'] })) === without) hidden.push(`${one} : ${group.slot} ${style}`);
      }
    }
    expect(hidden).toEqual([]);
  }, 60_000);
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
  it('grimpe sur une fenêtre, et part avec elle', () => {
    const puppet = new Puppet({ text: HUMAN });
    const ledge = { left: 200, right: 420, height: 90, wall: true };
    puppet.wake('lively', 7, world(1000));
    live(puppet, 1000, 5, { ledge });
    puppet.ask('climb');
    const up = live(puppet, 1005, 15, { ledge });
    expect(up.some((life) => life.doing === 'climb')).toBe(true);
    const seat = up.at(-1)!;
    expect(seat.height).toBeCloseTo(90, 0);
    for (let i = 1; i <= 40; i++) puppet.update(world(1020 + i / 20, { ledge: { ...ledge, left: 200 + i * 3, right: 420 + i * 3 } }));
    const after = puppet.update(world(1022.05, { ledge: { ...ledge, left: 320, right: 540 } }));
    expect(after.height).toBeCloseTo(90, 0);
    expect(after.x - seat.x).toBeGreaterThan(60);
  });
  it('adopte un animal, qui le suit', () => {
    const puppet = new Puppet({ text: HUMAN });
    puppet.wake('lively', 7, world(1000), 'r=100;');
    expect(live(puppet, 1000, 4).at(-1)!.pet).toBeNull();
    puppet.adopt('fox');
    expect(live(puppet, 1004, 4).at(-1)!.pet).not.toBeNull();
  });
  it('sait dessiner les douze animaux, et les habiller', () => {
    const drawn = SPECIES.map((species) => {
      const beast = new Beast(species, 3);
      const look = (): string => Buffer.from(beast.draw(0.02, 150, 100, 1, 75, 86).data).toString('base64');
      const before = look();
      beast.dress();
      expect(look()).not.toBe(before);
      return before;
    });
    expect(new Set(drawn).size).toBe(SPECIES.length);
    expect(new Set(SPECIES.map((species) => speciesName(species, true))).size).toBe(SPECIES.length);
  });
  it('arrive à chaque instant que montre l’accueil', () => {
    for (const moment of MOMENTS) expect(new Story(moment).reach(), moment.who).toBe(true);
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
