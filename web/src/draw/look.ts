// À quoi ressemble un compagnon. Rien que des données : un personnage tient en une ligne.

export type Hair =
  | 'short' | 'spiky' | 'bob' | 'long' | 'ponytail' | 'twintails' | 'buns' | 'curly' | 'afro'
  | 'mohawk' | 'quiff' | 'parted' | 'dreads' | 'braids' | 'hijab' | 'bald' | 'wild';
export type Hat =
  | 'pirate' | 'cowboy' | 'beanie' | 'cap' | 'witch' | 'crown' | 'headphones' | 'band' | 'helmet'
  | 'fedora' | 'beret' | 'chef' | 'tophat' | 'hood' | 'knight' | 'tiara' | 'turban' | 'horns' | 'catears' | 'halo' | 'hardhat';
export type Extra =
  | 'glasses' | 'sunglasses' | 'eyepatch' | 'mustache' | 'beard' | 'freckles' | 'mask' | 'star' | 'fangs' | 'makeup' | 'monocle' | 'bandage';
export type Outfit =
  | 'tee' | 'stripes' | 'hoodie' | 'suit' | 'dress' | 'jersey' | 'cape' | 'wrap' | 'space' | 'pyjama'
  | 'overalls' | 'jacket' | 'sailor' | 'armor' | 'robe' | 'coat' | 'metal' | 'none';
export type JerseyPattern = 'plain' | 'stripes' | 'hoops' | 'halves' | 'sash' | 'chest' | 'sleeves' | 'checks';
export type Prop =
  | 'mic' | 'guitar' | 'ball' | 'pad' | 'wand' | 'sword' | 'popcorn' | 'trophy' | 'trumpet' | 'camera' | 'book' | 'brush' | 'lamp' | 'sticks' | 'record' | 'violin';
export type Species = 'cat' | 'dog' | 'rabbit' | 'bear' | 'panda' | 'fox' | 'frog' | 'penguin' | 'lion' | 'koala' | 'mouse' | 'pig';

/** Visage découpé dans une photo. Les positions sont en fraction de l'image. */
export interface PhotoHead {
  image: ImageBitmap | HTMLCanvasElement | HTMLImageElement;
  skin: string;
  eyes: { x: number; y: number }[];
}

export interface Look {
  skin: string;
  hair?: [Hair, string];
  hat?: [Hat, string, string?];
  extras?: Extra[];
  iris?: string;
  outfit: [Outfit, string, string];
  jersey?: { pattern: JerseyPattern; number: number; keeper?: boolean };
  prop?: Prop;
  animal?: Species;
  robot?: boolean;
  ghost?: boolean;
  photo?: PhotoHead;
}
