import { t } from '../i18n';
import type { PageMaker } from '../router';
import { h } from '../ui/dom';
import { REPOSITORY, heading } from './parts';

/** Page exigée par le Microsoft Store. Tout ce qu'elle dit doit rester vrai dans le code. */
export const privacyPage: PageMaker = () => ({
  back: '',
  el: h('div', { class: 'reading' }, heading(t.privacyTitle), h('p', { class: 'lead' }, t.privacyLead),
    ...t.privacy.flatMap(([title, text]) => [h('h2', {}, title), h('p', {}, text)]),
    h('h2', {}, t.privacyAskTitle),
    h('p', {}, t.privacyAsk, ' ', h('a', { href: `${REPOSITORY}/issues`, target: '_blank', rel: 'noopener' }, t.privacyAskLink)),
    h('p', { class: 'small' }, t.privacyDate)),
});
