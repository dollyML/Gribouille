const STROKE = 14;
const TURNS = 4;
const PAUSE_MS = 500;

/**
 * Reconnaît une caresse : la souris passe et repasse sur le compagnon, sans cliquer.
 * Même règle que companion/src/core/caress.h. `x` est en pixels du dessin.
 */
export class Caress {
  private last = -Infinity;
  private turn = 0;
  private direction = 0;
  private turns = 0;

  move(x: number, now: number): boolean {
    if (now - this.last > PAUSE_MS) {
      this.turns = this.direction = 0;
      this.turn = x;
    }
    this.last = now;
    const travelled = x - this.turn;
    if (this.direction !== 0 && travelled * this.direction > 0) this.turn = x;
    else if (Math.abs(travelled) >= STROKE) {
      this.direction = Math.sign(travelled);
      this.turn = x;
      this.turns++;
    }
    if (this.turns < TURNS) return false;
    this.turns = 0;
    return true;
  }
}
