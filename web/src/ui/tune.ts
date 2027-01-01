// Un petit air inventé, calculé sur place : de quoi le faire danser sans rien télécharger.
const TEMPO = 60 / 112;
const BARS = 8;
const RATE = 24000; // assez pour des haut-parleurs d'ordinateur, et deux fois plus vite calculé

/** La fréquence d'une note, en demi-tons depuis le la du milieu. */
const pitch = (n: number): number => 440 * 2 ** (n / 12);
// Une ligne par mesure, une case par demi-temps. `_` : silence.
const _ = null;
const MELODY = [
  [7, _, 10, 12, _, 10, 7, 5], [3, _, 5, 7, _, _, 5, _], [12, _, 10, 12, _, 15, 12, 10], [10, _, 7, 5, _, _, _, _],
  [7, _, 10, 12, _, 10, 7, 5], [3, _, 5, 7, _, 10, 7, 5], [0, 3, _, 5, 3, _, 5, 7], [3, _, _, _, 15, _, 10, _],
];
// Do, la mineur, fa, sol… : la basse, puis la tierce de l'accord.
const CHORDS = [[-21, 4], [-24, 3], [-16, 4], [-14, 4], [-21, 4], [-24, 3], [-16, 4], [-21, 4]] as const;

/** Le morceau entier, en mono, prêt à tourner en boucle. */
export function compose(rate: number): Float32Array<ArrayBuffer> {
  const out = new Float32Array(Math.round(BARS * 4 * TEMPO * rate));
  let seed = 9;
  const noise = (): number => ((seed = (seed * 1664525 + 1013904223) % 4294967296) / 2147483648 - 1);
  const add = (beat: number, seconds: number, wave: (t: number) => number): void => {
    const from = Math.round(beat * TEMPO * rate);
    // Ce qui dépasse la fin revient au début : la boucle ne s'entend pas.
    for (let i = 0; i < seconds * rate; i++) out[(from + i) % out.length]! += wave(i / rate);
  };
  const tau = Math.PI * 2;
  for (let bar = 0; bar < BARS; bar++) {
    const [root, third] = CHORDS[bar]!;
    for (let b = 0; b < 4; b++) {
      const at = bar * 4 + b;
      if (b % 2 === 0) add(at, 0.3, (t) => 0.5 * Math.sin(tau * (48 * t + 3.2 * (1 - Math.exp(-t * 32)))) * Math.exp(-t * 11));
      else add(at, 0.16, (t) => (0.2 * noise() + 0.12 * Math.sin(tau * 185 * t)) * Math.exp(-t * 24));
      add(at + 0.5, 0.05, (t) => 0.07 * noise() * Math.exp(-t * 80));
      for (const [when, up] of [[0, 0], [0.75, 12]] as const)
        add(at + when, 0.24, (t) => 0.2 * (Math.sin(tau * pitch(root + up) * t) + 0.3 * Math.sin(tau * 2 * pitch(root + up) * t)) * Math.exp(-t * 7) * Math.min(1, t * 200));
    }
    for (const note of [12, 12 + third, 19])
      for (const when of [1.5, 3.5]) add(bar * 4 + when, 0.2, (t) => 0.05 * Math.sin(tau * pitch(root + note) * t) * Math.exp(-t * 12) * Math.min(1, t * 200));
    MELODY[bar]!.forEach((note, i) => {
      if (note === null) return;
      const f = pitch(note);
      add(bar * 4 + i / 2, 0.5, (t) => 0.13 * (Math.sin(tau * f * t) * Math.exp(-t * 6) + 0.35 * Math.sin(tau * 4 * f * t) * Math.exp(-t * 26)) * Math.min(1, t * 300));
    });
  }
  return out;
}

/** La musique de la démonstration. Elle ne joue que si on l'a demandée. */
export class Tune {
  private context: AudioContext | null = null;
  private source: AudioBufferSourceNode | null = null;
  private startedAt = 0;

  play(): void {
    this.stop();
    const context = (this.context ??= new AudioContext());
    void context.resume();
    const source = context.createBufferSource();
    const samples = compose(RATE);
    source.buffer = context.createBuffer(1, samples.length, RATE);
    source.buffer.copyToChannel(samples, 0);
    source.loop = true;
    const volume = context.createGain();
    volume.gain.value = 0.55;
    source.connect(volume).connect(context.destination);
    this.startedAt = context.currentTime + 0.05;
    source.start(this.startedAt);
    this.source = source;
  }
  stop(): void {
    this.source?.stop();
    this.source = null;
  }
  /** Les temps battus, tels qu'on les entend ; rien quand elle se tait. */
  get now(): { beat: number; tempo: number } | undefined {
    if (!this.source || !this.context) return undefined;
    const late = (this.context.outputLatency || 0) + this.context.baseLatency;
    return { beat: Math.max(0, this.context.currentTime - this.startedAt - late) / TEMPO, tempo: TEMPO };
  }
}
