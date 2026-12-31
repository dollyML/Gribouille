export interface Page {
  el: HTMLElement;
  /** Couleur de feutre de la page. */
  color?: string;
  back?: string;
  leave?: () => void;
}
/** Une page, ou l'adresse vers laquelle repartir s'il manque une étape. */
export type PageMaker = (args: string[]) => Page | string;

export const go = (path: string): void => {
  location.hash = `#/${path}`;
};
export const link = (path: string): string => `#/${path}`;

/** Adresse complète d'un personnage, à ouvrir sur un autre appareil. */
export const shareUrl = (path: string): string => `${location.href.split('#')[0]}${path && link(path)}`;

export function currentPath(): string[] {
  return location.hash
    .replace(/^#\/?/, '')
    .split('/')
    .map((part) => {
      // Une adresse abîmée (« %E0%A4 ») ramène simplement à l'accueil.
      try {
        return decodeURIComponent(part);
      } catch {
        return '';
      }
    });
}
