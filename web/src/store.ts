// L'application Gribouille dans le Microsoft Store.

/** Les 12 caractères de « Store ID », dans Product management > Product identity du Centre partenaires. */
const STORE_ID = '9N6J4KX48X1D';
/**
 * À mettre à `true` une fois l'application visible par tout le monde : le site devient une vitrine qui mène au Store,
 * et on crée son compagnon dans l'application. Avant, il donne un .exe.
 */
const PUBLISHED = false;

/** Avant la publication, on voit la vitrine en ajoutant ?apercu à l'adresse du site. */
export const isShowcase = (): boolean => PUBLISHED || new URLSearchParams(location.search).has('apercu');

export const STORE_URL = `https://apps.microsoft.com/detail/${STORE_ID}`;
