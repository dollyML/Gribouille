type Child = Node | string | null | false | undefined;
type Props = Record<string, unknown>;

/** En français, « ? », « ! » et les guillemets ne passent jamais seuls à la ligne. */
const glue = (text: string): string => text.replace(/« /g, '«\u00a0').replace(/ ([»?!:;])/g, '\u00a0$1');

/** Petit raccourci pour créer un élément : h('button', { class: 'btn', onclick }, 'Texte'). */
export function h<K extends keyof HTMLElementTagNameMap>(tag: K, props: Props = {}, ...children: Child[]): HTMLElementTagNameMap[K] {
  const el = document.createElement(tag);
  for (const [key, value] of Object.entries(props)) {
    if (value === undefined || value === false) continue;
    if (key.startsWith('on')) el.addEventListener(key.slice(2), value as EventListener);
    else if (key === 'style') el.setAttribute('style', String(value));
    else el.setAttribute(key === 'class' ? 'class' : key, value === true ? '' : String(value));
  }
  for (const c of children) if (c !== null && c !== false && c !== undefined) el.append(typeof c === 'string' ? glue(c) : c);
  return el;
}
