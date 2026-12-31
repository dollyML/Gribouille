type Child = Node | string | null | false | undefined;
type Props = Record<string, unknown>;

/** Petit raccourci pour créer un élément : h('button', { class: 'btn', onclick }, 'Texte'). */
export function h<K extends keyof HTMLElementTagNameMap>(tag: K, props: Props = {}, ...children: Child[]): HTMLElementTagNameMap[K] {
  const el = document.createElement(tag);
  for (const [key, value] of Object.entries(props)) {
    if (value === undefined || value === false) continue;
    if (key.startsWith('on')) el.addEventListener(key.slice(2), value as EventListener);
    else if (key === 'style') el.setAttribute('style', String(value));
    else el.setAttribute(key === 'class' ? 'class' : key, value === true ? '' : String(value));
  }
  el.append(...children.filter((c): c is Node | string => c !== null && c !== false && c !== undefined));
  return el;
}
