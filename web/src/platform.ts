/** Vrai sur un ordinateur Windows, le seul endroit où le .exe peut s'ouvrir. */
export function isWindows(agent = navigator.userAgent): boolean {
  return /Windows NT/.test(agent) && !/Phone|Xbox/.test(agent);
}
