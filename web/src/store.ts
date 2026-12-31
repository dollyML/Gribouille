// L'application Gribouille dans le Microsoft Store.

/** Les 12 caractères de « Store ID », dans Product management > Product identity du Centre partenaires. */
const STORE_ID = '9N6J4KX48X1D';
/** À mettre à `true` une fois l'application visible par tout le monde : le site donne alors les deux étapes. */
const PUBLISHED = false;

/** Avant la publication, on essaie les deux étapes en ajoutant ?apercu à l'adresse du site. */
export const usesStore = (): boolean => PUBLISHED || new URLSearchParams(location.search).has('apercu');

export const STORE_URL = STORE_ID ? `https://apps.microsoft.com/detail/${STORE_ID}` : 'https://apps.microsoft.com/search?query=Gribouille';

const INSTALLED_KEY = 'gribouille-installee';

/** Le site ne peut pas savoir si l'application est là : il retient seulement qu'on a déjà fait cette étape. */
export function wasInstalled(): boolean {
  try {
    return localStorage.getItem(INSTALLED_KEY) !== null;
  } catch {
    return false;
  }
}
export function rememberInstalled(): void {
  try {
    localStorage.setItem(INSTALLED_KEY, '1');
  } catch {
    // Stockage bloqué : l'étape sera reproposée la prochaine fois.
  }
}
