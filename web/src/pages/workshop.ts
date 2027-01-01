// L'atelier : composer son compagnon morceau par morceau, le voir vivre tout de suite.
import { COATS, type Group, NATURAL, OUTFITS, PALETTES, TABS, fits, outfitIn, randomParts, wearOutfit } from '../data/wardrobe';
<<<<<<< HEAD
import { t, tr } from '../i18n';
import { type Look, type Part, type Parts, readParts, writeParts } from '../look';
=======
import { inApp } from '../app';
import { saveOutfits } from '../closet';
import type { Nature } from '../engine/engine';
import { lang, t, tr } from '../i18n';
import { type Look, type Part, type Parts, readParts, writeParts } from '../look';
import { keepOutfit, outfitOf } from '../outfits';
>>>>>>> ancien-compagnon
import { type PageMaker, go, link } from '../router';
import { state } from '../state';
import { Stage, Thumb, onBar } from '../ui/actor';
import { h } from '../ui/dom';
import { type IconName, icon } from '../ui/icons';
import { sketch } from '../ui/sketch';
<<<<<<< HEAD
=======
import { settle } from './app';
>>>>>>> ancien-compagnon
import { button, heading } from './parts';

/** On retrouve l'onglet où on était en changeant de langue ou en revenant. */
let lastTab = 'outfits';
let outfitColor = '3f8ae0';
const COLORS: Record<string, string> = { outfits: '#ff9db5', who: '#ffb066', face: '#ffe0c2', hair: '#9b6a4a', hat: '#ff7a6b', glasses: '#9bcdff', top: '#ffd95c', bottom: '#7f9be0', things: '#8fdca6' };
const GESTURES = ['hello', 'dance', 'flip', 'highfive', 'compliment'] as const;

export const workshop: PageMaker = ([from = '']) => {
  const photo = from === 'photo' ? state.photo : null;
  if (from === 'photo' && !photo?.head) return photo ? 'cadrer' : 'photo';
  let parts: Parts = photo ? readParts(`skin=${photo.head!.skin.slice(1)};${photo.clothes}`) : from.includes('=') ? readParts(from) : randomParts();
  parts.skin ??= ['f3c9a5'];
  const past: Parts[] = [];
  const look = (p: Parts): Look => ({ text: writeParts(p), ...(photo && { photo: photo.head! }) });

<<<<<<< HEAD
=======
  const done = h('p', { class: 'done', role: 'status' });
  // Rien à garder tant qu'il ne porte rien, ou si la garde-robe l'a déjà.
  const keep = button(t.keepOutfit, () => {
    saveOutfits(keepOutfit(state.outfits, outfitOf(parts)));
    stage.ask('compliment');
    if (lastTab === 'outfits') open(lastTab);
    else showKept();
  });
  const showKept = () => {
    const outfit = outfitOf(parts), kept = state.outfits.includes(outfit);
    keep.disabled = !outfit || kept;
    keep.querySelector('span')!.textContent = kept ? t.keptOutfit : t.keepOutfit;
  };

>>>>>>> ancien-compagnon
  const stage = new Stage({ look: look(parts), zoom: 1.7, label: t.tryHim });
  const undo = button(t.undo, () => {
    const before = past.pop();
    if (before) apply(before, false);
  });
  const panel = h('div', { class: 'panel', role: 'tabpanel', 'aria-label': t.workshop });
  let refresh: (() => void)[] = [];
  let turn = 0;

  const save = () => {
    const text = writeParts(parts);
    if (photo) photo.clothes = text;
    else history.replaceState(null, '', link(`atelier/${text}`));
  };
  function apply(next: Parts, keep = true): void {
    if (keep) past.push(parts);
    if (past.length > 60) past.shift();
    const shape = (p: Parts) => `${p.body?.[0]}|${p.top?.[0] === 'jersey'}`;
    const reshaped = shape(next) !== shape(parts);
    parts = next;
    undo.disabled = !past.length;
    save();
    stage.setLook(look(parts));
    if (reshaped) open(lastTab);
    else for (const update of refresh) update();
<<<<<<< HEAD
=======
    done.textContent = '';
    showKept();
>>>>>>> ancien-compagnon
  }
  const dice = button(t.random, () => {
    const next = randomParts();
    if (photo) {
      // La tête vient de la photo : on ne tire au sort que le reste.
      for (const slot of ['body', 'eyes', 'face', 'mouth', 'hair', 'mark', 'ears', 'brows', 'beard'] as const) delete next[slot];
      next.skin = parts.skin!;
    }
    apply(next);
    stage.ask(GESTURES[turn++ % GESTURES.length]!);
  });

  const tabs = [{ id: 'outfits', name: t.outfits, groups: [] as Group[] }, ...TABS.map((tab) => ({ ...tab, name: tr(tab.name) }))];
  const available = () => tabs.filter((tab) => (tab.id === 'outfits' ? !['robot', 'ghost'].includes(parts.body?.[0] ?? '') : tab.groups.some((group) => fits(group, parts, Boolean(photo)))));
  const strip = h('div', { class: 'tabs', role: 'tablist', 'aria-label': t.workshop });
  strip.addEventListener('keydown', (e) => {
    const all = [...strip.querySelectorAll<HTMLElement>('[role=tab]')];
    const step = { ArrowRight: 1, ArrowDown: 1, ArrowLeft: -1, ArrowUp: -1 }[e.key];
    const at = all.indexOf(document.activeElement as HTMLElement);
    if (!step || at < 0) return;
    e.preventDefault();
    const next = (at + step + all.length) % all.length;
    all[next]!.click();
    strip.querySelectorAll<HTMLElement>('[role=tab]')[next]?.focus();
  });

  function open(id: string): void {
    const shown = available();
    const tab = shown.find((one) => one.id === id) ?? shown[0]!;
    lastTab = tab.id;
    strip.replaceChildren(...shown.map((one) =>
      h('button', { type: 'button', role: 'tab', class: 'tab', 'aria-selected': String(one === tab), tabindex: one === tab ? '0' : '-1', onclick: () => open(one.id) },
        icon(one.id as IconName, 40, COLORS[one.id]), h('span', {}, one.name))));
    strip.querySelector('[aria-selected=true]')?.scrollIntoView({ block: 'nearest', inline: 'center' });
    refresh = [];
    panel.replaceChildren(...(tab.id === 'outfits' ? outfitsPanel() : tab.groups.filter((group) => fits(group, parts, Boolean(photo))).flatMap(groupPanel)));
    for (const update of refresh) update();
<<<<<<< HEAD
=======
    showKept();
>>>>>>> ancien-compagnon
  }

  /** Une case à cocher ou un bouton radio dessiné. */
  function pickable(type: 'radio' | 'checkbox', group: string, label: string, kind: string, content: HTMLElement, onchange: () => void): { el: HTMLElement; input: HTMLInputElement } {
    const input = h('input', { type, name: group, 'aria-label': label, onchange });
    return { el: h('label', { class: kind }, input, content), input };
  }
  function swatches(name: string, label: string, colors: { value: string; name: string }[], current: () => string | undefined, set: (value: string) => void): HTMLElement {
    const all = colors.map(({ value, name: text }) => {
      const one = pickable('radio', name, text, 'color', sketch(h('span', { class: 'swatch', style: `--marker:#${value}` }), { radius: 12 }), () => set(value));
      refresh.push(() => (one.input.checked = current() === value));
      return one.el;
    });
    const free = h('input', { type: 'color', 'aria-label': t.otherColor });
    free.addEventListener('change', () => set(free.value.slice(1)));
    const freeBox = h('label', { class: 'color free', title: t.otherColor }, free, sketch(h('span', { class: 'swatch' }, '+'), { radius: 12 }));
    refresh.push(() => {
      const value = current();
      if (value) free.value = `#${value}`;
      const own = value !== undefined && !colors.some((color) => color.value === value);
      freeBox.classList.toggle('on', own);
      freeBox.style.setProperty('--marker', own ? `#${value}` : '#ffffff');
    });
    return h('div', { class: 'colors', role: 'radiogroup', 'aria-label': label }, ...all, freeBox);
  }
  const tintList = (kind: keyof typeof PALETTES) => PALETTES[kind].map((tint) => ({ value: tint.value, name: tr(tint.name) }));

  function outfitsPanel(): Node[] {
    const wearing = (outfit: (typeof OUTFITS)[number], color: string) => wearOutfit(parts, readParts(outfitIn(outfit, color)));
    const cards = OUTFITS.map((outfit) => {
      const thumb = new Thumb(look(wearing(outfit, outfitColor)));
      const one = pickable('radio', 'outfit', tr(outfit.name), 'cloth', sketch(h('span', { class: 'cloth-card' }, thumb.canvas, h('span', {}, tr(outfit.name)))), () => {
        apply(wearing(outfit, outfitColor));
        stage.ask('hello');
      });
      refresh.push(() => {
        thumb.setLook(look(wearing(outfit, outfitColor)));
        one.input.checked = writeParts(wearing(outfit, outfitColor)) === writeParts(parts);
      });
      return one.el;
    });
    const recolor = (color: string) => {
      const worn = OUTFITS.find((outfit) => writeParts(wearing(outfit, outfitColor)) === writeParts(parts));
      outfitColor = color;
      if (worn) apply(wearing(worn, color));
      else for (const update of refresh) update();
    };
<<<<<<< HEAD
    return [
=======
    const kept = state.outfits.map((outfit, i) => {
      const worn = (): Parts => wearOutfit(parts, readParts(outfit));
      const name = t.outfitNumber(i + 1);
      const thumb = new Thumb(look(worn()));
      const one = pickable('radio', 'kept', name, 'cloth', sketch(h('span', { class: 'cloth-card' }, thumb.canvas)), () => {
        apply(worn());
        stage.ask('hello');
      });
      refresh.push(() => {
        thumb.setLook(look(worn()));
        one.input.checked = outfitOf(parts) === outfit;
      });
      one.el.append(h('button', { class: 'forget', type: 'button', 'aria-label': `${t.forgetOutfit} (${name})`, title: t.forgetOutfit, onclick: (e: Event) => {
        e.preventDefault();
        saveOutfits(state.outfits.filter((other) => other !== outfit));
        open('outfits');
      } }, '×'));
      return one.el;
    });
    return [
      h('h2', {}, t.wardrobe),
      kept.length ? h('div', { class: 'clothes kept', role: 'radiogroup', 'aria-label': t.wardrobe }, ...kept) : h('p', { class: 'small' }, t.wardrobeEmpty),
      h('h2', {}, t.readyOutfits),
>>>>>>> ancien-compagnon
      swatches('outfit-color', t.chooseColor, tintList('cloth'), () => outfitColor, recolor),
      h('div', { class: 'clothes', role: 'radiogroup', 'aria-label': t.chooseClothes }, ...cards),
    ];
  }

  function groupPanel(group: Group, _: number, all: Group[]): Node[] {
    const { slot } = group;
    const title = tr(group.name);
    const out: Node[] = all.length > 1 ? [h('h2', {}, title)] : []; // seul sous son onglet, il n'a pas besoin de titre
    const now = (): Part | undefined => (slot === 'mark' ? undefined : parts[slot]);

    if (slot === 'number') {
      const field = h('input', { type: 'number', min: '0', max: '99', inputmode: 'numeric', 'aria-label': title, class: 'number' });
      refresh.push(() => document.activeElement !== field && (field.value = now()?.[0] ?? '10'));
      field.addEventListener('input', () => {
        const value = Math.min(99, Math.max(0, Math.round(Number(field.value))));
        if (field.value !== '' && Number.isFinite(value)) apply({ ...parts, number: [String(value)] });
      });
      return [...out, sketch(h('div', { class: 'field short' }, field), { radius: 16 })];
    }
    if (slot === 'skin') {
      const set = (value: string) => {
        const next: Parts = { ...parts, skin: [value] };
        // Le pelage et la peau vont ensemble ; le ventre garde sa couleur.
        if (parts.body && parts.body[0] !== 'robot') next.body = [parts.body[0], value, parts.body[2] ?? 'ffffff'];
        apply(next);
      };
      return [...out, swatches(slot, title, tintList('skin'), () => parts.skin?.[0], set)];
    }

    /** Ce que deviendrait le compagnon avec ce style. */
    const wearing = (style: string): Parts => {
      const next = { ...parts };
      if (slot === 'mark') {
        const marks = parts.mark ?? [];
        const without = marks.filter(([name]) => name !== style);
        const all = without.length < marks.length ? without : [...marks.slice(-2), (style === 'star' ? [style, 'ffd23e'] : style === 'nose' ? [style, 'e5243b'] : style === 'paint' ? [style, '3f8ae0'] : [style]) as Part];
        if (all.length) next.mark = all;
        else delete next.mark;
        return next;
      }
      if (slot === 'body') {
        const coat = COATS[style];
        // Un animal garde sa fourrure : on ne lui laisse que ce qu'il porte vraiment.
        if (coat) {
          next.skin = [coat[0]];
          next.body = [style, coat[1], coat[2]];
          if (style === 'robot' || style === 'ghost' || !parts.body) for (const worn of ['top', 'pattern', 'number', 'bottom', 'shoes', 'hair', 'beard'] as const) delete next[worn];
        } else if (parts.body) {
          delete next.body;
          next.skin = ['f3c9a5'];
          next.hair ??= ['short', '5b3a29'];
          next.top ??= ['tee', 'ff7a3d', 'fff3c9'];
        }
        return next;
      }
      if (!style) delete next[slot];
      else {
        const own = NATURAL[slot];
        // Ce qui n'a pas de couleur à soi garde celle qu'on vient de choisir, sinon il prend la couleur de départ.
        const [main, second] = own?.[style] ?? (own?.[now()?.[0] ?? ''] ? [group.main, group.second] : [now()?.[1] ?? group.main, now()?.[2] ?? group.second]);
        next[slot] = group.tints || slot === 'mouth' ? (second ? [style, main, second] : [style, main]) : [style];
      }
      // Une robe se porte sans pantalon.
      if (slot === 'top' && ['dress', 'robe', 'djellaba'].includes(style)) delete next.bottom;
      if (slot === 'top' && !next.bottom && !next.body && !['dress', 'robe', 'djellaba'].includes(style)) next.bottom = ['jeans', '4a63a8'];
      return next;
    };
    /** La vignette du choix « rien » ou d'une tenue garde tout le reste. */
    const preview = (style: string): Look => {
      const next = slot === 'mark' ? { ...parts, mark: [[style] as Part] } : wearing(style);
      // Un chapeau cacherait la coiffure qu'on choisit.
      if (slot === 'hair') delete next.hat;
      return look(next);
    };
    const several = slot === 'mark';
    const cards = group.options.map((option) => {
      const thumb = new Thumb(preview(option.style), group.view);
      const name = tr(option.name);
      const one = pickable(several ? 'checkbox' : 'radio', slot, name, 'cloth', sketch(h('span', { class: 'cloth-card' }, thumb.canvas, h('span', {}, name))), () => apply(wearing(option.style)));
      refresh.push(() => {
        thumb.setLook(preview(option.style));
        one.input.checked = several ? Boolean(parts.mark?.some(([style]) => style === option.style)) : (now()?.[0] ?? '') === option.style || (slot === 'pattern' && !now() && option.style === 'plain');
      });
      return one.el;
    });
    const grid = h('div', { class: 'clothes', role: several ? 'group' : 'radiogroup', 'aria-label': title }, ...cards);

    const tint = (at: 1 | 2, label: string) => {
      const row = swatches(`${slot}-${at}`, label, tintList(group.colors!), () => now()?.[at], (value) => {
        const [style, main = group.main, second = group.second] = now()!;
        apply({ ...parts, [slot]: at === 2 ? [style, main, value] : second ? [style, value, second] : [style, value] });
      });
      const box = h('div', { class: 'tint' }, group.tints > 1 && h('span', {}, label), row);
      refresh.push(() => (box.hidden = !now()));
      return box;
    };
    if (group.colors && group.tints) out.push(h('div', { class: 'tints' }, tint(1, group.tints > 1 ? t.color1 : t.color), group.tints > 1 && tint(2, t.color2)));
    return [...out, grid];
  }

<<<<<<< HEAD
  const next = button(t.next, () => go(photo ? 'nom/photo' : `nom/${writeParts(parts)}`), 'main');
=======
  const toName = () => go(photo ? 'nom/photo' : `nom/${writeParts(parts)}`);
  const next = h('div', { class: 'actions tight' });
  if (inApp && state.editing && state.mine) {
    // Il est déjà assis sur la barre : il se change devant nous, et on peut continuer.
    const { id } = state.mine;
    const wear = button(t.appDone, () => {
      wear.disabled = true;
      settle({ look: look(parts), name: state.name, nature: state.nature as Nature, lang }, id)
        .then(() => (done.textContent = t.appChanged), (error: unknown) => (console.error(error), (done.textContent = t.appFailed)))
        .finally(() => {
          wear.disabled = false;
          open(lastTab);
        });
    }, 'main');
    next.append(done, button(t.appRename, toName), wear);
  } else next.append(button(t.next, toName, 'main'));
>>>>>>> ancien-compagnon
  undo.disabled = true;
  save();
  open(lastTab);
  return {
<<<<<<< HEAD
    back: photo ? 'photo' : '',
    color: '#8fe0d6',
    el: h('div', { class: 'workshop' },
      h('div', { class: 'workshop-pet' }, onBar(stage), h('div', { class: 'actions tight' }, dice, undo, photo && button(t.reframe, () => go('cadrer')))),
      h('div', { class: 'workshop-choices' }, heading(t.workshopTitle), strip, panel),
=======
    back: photo && !photo.cut ? 'photo' : '',
    color: '#8fe0d6',
    el: h('div', { class: 'workshop' },
      h('div', { class: 'workshop-pet' }, onBar(stage), h('div', { class: 'actions tight' }, keep, dice, undo, photo && !photo.cut && button(t.reframe, () => go('cadrer')))),
      h('div', { class: 'workshop-choices' }, heading(inApp && state.editing ? t.appDress(state.name) : t.workshopTitle), strip, panel),
>>>>>>> ancien-compagnon
      h('div', { class: 'workshop-next' }, next)),
  };
};
