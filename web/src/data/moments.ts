// Les instants de sa vie que montre l'accueil : ce qui l'entoure, et ce qu'il doit être en train de faire.
import { type Act, type Ask, type Life, Puppet, type World, calmWorld } from '../engine/engine';
import { findCharacter } from './characters';

interface Moment {
  who: string;
  /** Le hasard de sa vie, toujours le même : on sait donc qu'il arrivera jusqu'à l'image. */
  seed: number;
  /** Ce qui l'entoure, selon l'heure. */
  world?: (now: number) => Partial<World>;
  ask?: Ask;
  /** L'image qu'on attend, et combien de secondes la laisser vivre avant de la montrer. */
  until: (life: Life) => boolean;
  after: number;
  /** Ses souvenirs : des étoiles, une tenue de l'album… */
  memory?: string;
  /** Ce qu'on lui demande quand on revient le voir, chacun son tour. */
  again?: readonly Ask[];
}
const START = 100;
const STEP = 1 / 30;
const PATIENCE = 40; // secondes de sa vie, calculées en un clin d'œil
const TEMPO = 0.53;
const APPS = ['code', 'game', 'draw', 'film', 'write'] as const;

const doing = (act: Act) => (life: Life): boolean => life.doing === act;

export const MOMENTS: readonly Moment[] = [
  { who: 'anime-kiro', seed: 16, world: () => ({ ledge: { left: 300, right: 900, height: 90, wall: true }, home: 700 }), ask: 'climb', until: ({ height, doing }) => height > 80 && (doing === 'sit' || doing === 'swing'), after: 1.2 },
  { who: 'music-kaya-flow', seed: 14, world: (now) => ({ music: { beat: now / TEMPO, tempo: TEMPO } }), until: doing('groove'), after: 2.1 },
  { who: 'animals-ruse', seed: 4, world: (now) => ({ app: APPS[Math.floor(now / 24) % APPS.length] }), until: doing('work'), after: 2 },
  { who: 'cinema-clochette', seed: 32, world: (now) => ({ ringing: (now - START) % 50 > 6 }), until: doing('ring'), after: 0.9 },
  { who: 'animals-bambou', seed: 28, world: () => ({ studying: true }), until: doing('read'), after: 3 },
  { who: 'life-tuque', seed: 46, ask: 'magic', until: doing('magic'), after: 2.4, memory: 'r=100;w=3;', again: ['bubbles', 'moonwalk', 'float', 'spin', 'magic'] },
];

/** Sa vie dans cet instant, qu'on fait avancer à la vitesse qu'on veut. */
export class Story {
  readonly puppet: Puppet;
  private readonly base = calmWorld();
  private time = START;
  private visits = 0;

  constructor(private readonly moment: Moment) {
    this.puppet = new Puppet(findCharacter(moment.who)!.look);
    this.puppet.wake('lively', this.moment.seed, this.world(), moment.memory ?? '');
  }
  private world(): World {
    return { ...this.base, now: this.time, ...this.moment.world?.(this.time) };
  }
  live(seconds: number): Life {
    this.time += seconds;
    return this.puppet.update(this.world());
  }
  again(): void {
    const { again } = this.moment;
    if (again) this.puppet.ask(again[this.visits++ % again.length]!);
  }
  /** Avance jusqu'au bon moment. Faux s'il n'est jamais venu. */
  reach(): boolean {
    let asked = false;
    for (let t = 0; t < PATIENCE; t += STEP) {
      const life = this.live(STEP);
      if (!asked && t > 5 && this.moment.ask) {
        asked = true;
        this.puppet.ask(this.moment.ask);
      }
      if (!this.moment.until(life)) continue;
      for (let s = 0; s < this.moment.after; s += STEP) this.live(STEP);
      return true;
    }
    return false;
  }
}
