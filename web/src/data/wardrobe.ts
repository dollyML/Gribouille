// Tout ce qu'on peut porter dans l'atelier. Les styles sont ceux que engine/ sait dessiner ; un test vérifie qu'ils se voient.
import type { Part, Parts, Slot } from '../look';
import type { Text } from './characters';

export interface Option {
  /** Vide : rien du tout. */
  style: string;
  name: Text;
}
export interface Group {
  slot: Slot;
  name: Text;
  options: Option[];
  /** Ce que montre la vignette. */
  view: 'head' | 'sitting' | 'torso' | 'legs';
  colors?: 'skin' | 'hair' | 'eyes' | 'cloth';
  /** Combien de couleurs on peut choisir. */
  tints: 0 | 1 | 2;
  main: string;
  second?: string;
  /** Pour qui : par défaut tout le monde. */
  only?: 'human' | 'face' | 'jersey' | 'body';
}
export interface Tab {
  id: string;
  name: Text;
  groups: Group[];
}

const t = (fr: string, en: string): Text => ({ fr, en });
/** « style:En français:In English » */
const list = (text: string): Option[] =>
  text.trim().split(/\s*\n\s*/).map((line) => {
    const [style = '', fr = '', en = ''] = line.split(':');
    return { style, name: t(fr, en) };
  });
const NOTHING = list(':Rien:Nothing');

const SPECIES = list(`
  :Humain:Human
  cat:Chat:Cat
  dog:Chien:Dog
  rabbit:Lapin:Rabbit
  hamster:Hamster:Hamster
  mouse:Souris:Mouse
  fox:Renard:Fox
  wolf:Loup:Wolf
  bear:Ours:Bear
  panda:Panda:Panda
  koala:Koala:Koala
  raccoon:Raton laveur:Raccoon
  deer:Biche:Deer
  lion:Lion:Lion
  monkey:Singe:Monkey
  pig:Cochon:Pig
  frog:Grenouille:Frog
  penguin:Manchot:Penguin
  owl:Hibou:Owl
  chick:Poussin:Chick
  duck:Canard:Duck
  unicorn:Licorne:Unicorn
  dragon:Dragon:Dragon
  dino:Dinosaure:Dinosaur
  robot:Robot:Robot
  ghost:Fantôme:Ghost`);
/** Pelage et ventre de départ. */
export const COATS: Record<string, [skin: string, main: string, second: string]> = {
  cat: ['f29a4a', 'f29a4a', 'fff0dd'], dog: ['d9a066', 'd9a066', 'f3dcc0'], rabbit: ['efe6e4', 'efe6e4', 'ffffff'], hamster: ['e0a25c', 'e0a25c', 'fff6e6'], mouse: ['b9bcc6', 'b9bcc6', 'eef0f5'],
  fox: ['ee7b30', 'ee7b30', 'ffffff'], wolf: ['7d879c', '7d879c', 'e6e9f0'], bear: ['a86b3c', 'a86b3c', 'dfb48a'], panda: ['35303d', '35303d', 'ffffff'], koala: ['a5adbd', 'a5adbd', 'e6e9f0'],
  raccoon: ['8d92a1', '8d92a1', 'd5d8e0'], deer: ['c98a54', 'c98a54', 'fbe7cf'], lion: ['f2bd55', 'f2bd55', 'ffe5ad'], monkey: ['8a5a3a', '8a5a3a', 'f3c9a5'], pig: ['f7b5bd', 'f7b5bd', 'fbd3d8'],
  frog: ['72c24f', '72c24f', 'd9f0b8'], penguin: ['3d4a6b', '3d4a6b', 'ffffff'], owl: ['9a6b43', '9a6b43', 'f0dcbc'], chick: ['ffd95c', 'ffd95c', 'fff3c9'], duck: ['ffffff', 'ffffff', 'ffffff'],
  unicorn: ['fff6fb', 'fff6fb', 'ffe3f1'], dragon: ['4fb477', '4fb477', 'fff0b8'], dino: ['7ac26b', '7ac26b', 'e8f6c8'], robot: ['dfe5ee', '5cc8c0', 'ff6a3d'], ghost: ['f4f5fb', 'f4f5fb', 'f4f5fb'],
};

/** Une couronne est dorée, une toque est blanche : la couleur de départ des choses qui en ont une à elles. */
export const NATURAL: Partial<Record<Slot, Record<string, [main: string, second?: string]>>> = {
  hat: {
    crown: ['ffd23e', 'e5243b'], tiara: ['c9ced9', '7a4dff'], straw: ['e8c86a', 'e5243b'], sunhat: ['fff3c9', 'ff9db5'], cowboy: ['8a5634', 'e5243b'], fedora: ['8a6a42', '35303d'], chef: ['ffffff', 'ffffff'],
    grad: ['35406b', 'ffd23e'], pirate: ['35303d', 'ffffff'], knight: ['b4bccb', 'e5243b'], halo: ['ffd23e', 'ffd23e'], horns: ['fff3c9', 'ffffff'], pumpkin: ['ff8a3d', '3faf6c'], santa: ['e5243b', 'ffffff'],
    witch: ['35303d', '7a4dff'], wizard: ['4a3a8c', 'ffd23e'], fez: ['a81f33', '35303d'], hardhat: ['ffc400', 'ffffff'], nightcap: ['5b7bd6', 'ffffff'], flowercrown: ['ff9db5', 'ffd23e'], helmet: ['8fb4d9', 'ffffff'],
    catears: ['35303d', 'ff9db5'], bunnyears: ['ffffff', 'ff9db5'], bearears: ['8a5634', 'dfb48a'], party: ['7a4dff', 'ffd23e'], tophat: ['35303d', 'e5243b'], goggles: ['8a5634', '8fc7ff'],
  },
  hand: {
    ball: ['ffffff'], book: ['e5243b'], coffee: ['ffffff'], phone: ['35303d'], pad: ['4b4f5c'], camera: ['4b4f5c'], mic: ['4b4f5c'], guitar: ['e5243b'], violin: ['b5622a'], trumpet: ['ffd23e'], sticks: ['e8c86a'],
    record: ['e5243b'], brush: ['e5243b'], wand: ['ffd23e'], lamp: ['4b4f5c'], shield: ['3f8ae0'], trophy: ['ffd23e'], popcorn: ['e5243b'], balloon: ['e5243b'], flower: ['ff8fc0'], teddy: ['c98a54'],
  },
  neck: { scarf: ['e5243b'], bandana: ['e5243b'], tie: ['35303d'], bowtie: ['e5243b'], necklace: ['ffffff'], chain: ['ffd23e'], medal: ['ffd23e'], flowers: ['ff8fc0'], bell: ['ffd23e'] },
  back: { cape: ['e5243b', 'ffd23e'], backpack: ['3f8ae0', 'ffd23e'], wings: ['ffffff', 'c9ced9'], batwings: ['35303d', '7a4dff'], sword: ['c9ced9', '8a5634'], guitar: ['b5622a', 'ffffff'], board: ['ff8a3d', 'ffffff'] },
  glasses: { heartglasses: ['ff4f9a'], starglasses: ['ffd23e'], goggles: ['8a5634'], monocle: ['d9a520'] },
  shoes: { rainboots: ['ffd23e', 'ffffff'], boots: ['5b4636', 'ffffff'], sandals: ['8a5634', 'ffffff'], loafers: ['5b4636', 'ffffff'], cleats: ['35303d', 'ffffff'] },
};

const HAIR = list(`
  short:Court:Short
  spiky:En pics:Spiky
  wild:En bataille:Wild
  quiff:Houppe:Quiff
  tintin:Mèche relevée:Cowlick
  pompadour:Banane:Pompadour
  parted:Raie sur le côté:Side parting
  curtain:Rideau:Curtains
  undercut:Dégradé:Undercut
  buzz:Tondu:Buzz cut
  bowl:Au bol:Bowl cut
  curly:Bouclé:Curly
  afro:Afro:Afro
  mohawk:Crête:Mohawk
  saiyan:Éclair:Lightning
  emo:Sur l’œil:Over one eye
  mullet:Mulet:Mullet
  bob:Carré:Bob
  straight:Long et lisse:Long and straight
  long:Long:Long
  wavy:Ondulé:Wavy
  princess:Princesse:Princess
  ponytail:Queue de cheval:Ponytail
  highpony:Queue haute:High ponytail
  twintails:Couettes:Pigtails
  braids:Deux tresses:Two braids
  braid:Une tresse:One braid
  buns:Deux chignons:Two buns
  topknot:Chignon haut:Top knot
  lowbun:Chignon bas:Low bun
  dreads:Dreads:Dreads
  cornrows:Tresses collées:Cornrows
  hijab:Hijab:Hijab
  bald:Sans cheveux:No hair`);

const HATS = list(`
  cap:Casquette:Cap
  backcap:Casquette à l’envers:Backwards cap
  bucket:Bob:Bucket hat
  beanie:Bonnet:Beanie
  tuque:Tuque à pompon:Bobble hat
  nightcap:Bonnet de nuit:Nightcap
  headband:Bandeau:Headband
  band:Bandeau de ninja:Ninja band
  bandana:Bandana:Bandana
  bow:Nœud:Bow
  flowercrown:Couronne de fleurs:Flower crown
  headphones:Casque audio:Headphones
  earmuffs:Cache-oreilles:Earmuffs
  straw:Chapeau de paille:Straw hat
  sunhat:Capeline:Sun hat
  cowboy:Cowboy:Cowboy
  fedora:Fedora:Fedora
  beret:Béret:Beret
  tophat:Haut-de-forme:Top hat
  fez:Fez:Fez
  turban:Turban:Turban
  hood:Capuche:Hood
  crown:Couronne:Crown
  tiara:Diadème:Tiara
  pirate:Pirate:Pirate
  witch:Sorcière:Witch
  wizard:Magicien:Wizard
  knight:Heaume:Knight helmet
  helmet:Casque d’astronaute:Space helmet
  moto:Casque de moto:Motorbike helmet
  hardhat:Casque de chantier:Hard hat
  chef:Toque:Chef’s hat
  grad:Diplômé:Graduate
  party:Fête:Party hat
  propeller:Hélice:Propeller hat
  santa:Noël:Santa hat
  pumpkin:Citrouille:Pumpkin
  horns:Petites cornes:Little horns
  catears:Oreilles de chat:Cat ears
  bunnyears:Oreilles de lapin:Bunny ears
  bearears:Oreilles d’ours:Bear ears
  halo:Auréole:Halo`);

const TOPS = list(`
  tee:T-shirt:T-shirt
  longtee:Manches longues:Long sleeves
  polo:Polo:Polo shirt
  tank:Débardeur:Tank top
  stripes:Marinière:Striped top
  hoodie:Coton ouaté:Hoodie
  sweater:Pull:Sweater
  shirt:Chemise:Shirt
  flannel:Chemise à carreaux:Flannel shirt
  vest:Gilet:Waistcoat
  denim:Veste en jean:Denim jacket
  leather:Blouson de cuir:Leather jacket
  jacket:Blouson:Jacket
  varsity:Veste d’université:Varsity jacket
  puffer:Doudoune:Puffer jacket
  raincoat:Ciré:Raincoat
  coat:Manteau:Coat
  suit:Costume:Suit
  tuxedo:Smoking:Tuxedo
  jersey:Maillot:Sports jersey
  dress:Robe:Dress
  sailor:Uniforme marin:Sailor uniform
  overalls:Salopette:Overalls
  apron:Tablier:Apron
  wrap:Kimono:Kimono
  robe:Robe de magicien:Wizard robe
  djellaba:Djellaba:Djellaba
  cape:Super-héros:Superhero
  space:Combinaison spatiale:Space suit
  armor:Armure:Armour
  pyjama:Pyjama:Pyjamas`);

const BOTTOMS = list(`
  jeans:Jean:Jeans
  ripped:Jean troué:Ripped jeans
  joggers:Jogging:Joggers
  track:Survêtement:Tracksuit bottoms
  cargo:Cargo:Cargo trousers
  baggy:Large:Baggy
  leggings:Collant:Leggings
  shorts:Short:Shorts
  skirt:Jupe:Skirt
  pleated:Jupe plissée:Pleated skirt
  kilt:Kilt:Kilt
  longskirt:Jupe longue:Long skirt`);

const SHOES = list(`
  sneakers:Baskets:Trainers
  hightops:Baskets montantes:High-tops
  boots:Bottes:Boots
  rainboots:Bottes de pluie:Rain boots
  cleats:Crampons:Football boots
  sandals:Sandales:Sandals
  slippers:Pantoufles:Slippers
  loafers:Souliers:Dress shoes`);

const HAND = list(`
  ball:Ballon:Ball
  book:Livre:Book
  coffee:Café:Coffee
  phone:Téléphone:Phone
  pad:Manette:Game pad
  camera:Caméra:Camera
  mic:Micro:Microphone
  guitar:Guitare:Guitar
  violin:Violon:Violin
  trumpet:Trompette:Trumpet
  sticks:Baguettes:Drumsticks
  record:Vinyle:Record
  brush:Pinceau:Paintbrush
  wand:Baguette magique:Magic wand
  lamp:Lanterne:Lantern
  shield:Bouclier:Shield
  trophy:Trophée:Trophy
  popcorn:Pop-corn:Popcorn
  balloon:Ballon de fête:Party balloon
  flower:Fleur:Flower
  teddy:Peluche:Teddy bear`);

export const TABS: Tab[] = [
  { id: 'who', name: t('Qui ?', 'Who?'), groups: [
    { slot: 'body', name: t('Humain, animal ou robot', 'Human, animal or robot'), options: SPECIES, view: 'sitting', tints: 0, main: '' },
    { slot: 'skin', name: t('Peau ou pelage', 'Skin or fur'), options: [], view: 'head', colors: 'skin', tints: 1, main: 'f3c9a5' },
  ] },
  { id: 'face', name: t('Visage', 'Face'), groups: [
    { slot: 'eyes', name: t('Yeux', 'Eyes'), options: list(':Points:Dots\nbig:Grands:Big\ncat:De chat:Cat\nstar:Étoilés:Starry\nsleepy:Endormis:Sleepy\ntiny:Minuscules:Tiny\nlash:À longs cils:Long lashes'), view: 'head', colors: 'eyes', tints: 1, main: '8a5634', only: 'face' },
    { slot: 'mouth', name: t('Bouche', 'Mouth'), options: list(':Sourire:Smile\nteeth:Grand sourire:Big grin\nsmirk:En coin:Smirk\ncat:De chat:Cat\nlips:Rouge à lèvres:Lipstick'), view: 'head', tints: 0, main: 'd8203a', only: 'human' },
    { slot: 'face', name: t('Forme du visage', 'Face shape'), options: list(':Rond:Round\nchubby:Joufflu:Chubby\nheart:Pointu:Pointed\nsquare:Carré:Square\nlong:Long:Long\nelf:D’elfe:Elf'), view: 'head', tints: 0, main: '', only: 'human' },
    { slot: 'brows', name: t('Sourcils', 'Eyebrows'), options: list(':Discrets:Light\nthin:Fins:Thin\nthick:Épais:Thick'), view: 'head', colors: 'hair', tints: 1, main: '35303d', only: 'human' },
    { slot: 'beard', name: t('Barbe', 'Beard'), options: [...NOTHING, ...list('stubble:Trois jours:Stubble\nmustache:Moustache:Moustache\nhandlebar:Moustache en guidon:Handlebar\ngoatee:Bouc:Goatee\nbeard:Barbe:Beard\nlong:Longue barbe:Long beard')], view: 'head', colors: 'hair', tints: 1, main: '5b3a29', only: 'human' },
    { slot: 'mark', name: t('Petits détails (jusqu’à trois)', 'Little details (up to three)'), options: list('freckles:Taches de rousseur:Freckles\nmole:Grain de beauté:Beauty spot\nbandage:Pansement:Plaster\nscar:Cicatrice:Scar\nfangs:Petits crocs:Little fangs\nstar:Étoile:Star\nhearts:Cœurs:Hearts\nglitter:Paillettes:Glitter\npaint:Peinture:Paint\nstripes:Peinture de guerre:War paint\nnose:Nez de clown:Clown nose'), view: 'head', tints: 0, main: '', only: 'face' },
  ] },
  { id: 'hair', name: t('Cheveux', 'Hair'), groups: [
    { slot: 'hair', name: t('Coiffure', 'Hairstyle'), options: HAIR, view: 'head', colors: 'hair', tints: 2, main: '5b3a29', only: 'human' },
  ] },
  { id: 'hat', name: t('Chapeaux', 'Hats'), groups: [
    { slot: 'hat', name: t('Sur la tête', 'On the head'), options: [...NOTHING, ...HATS], view: 'head', colors: 'cloth', tints: 2, main: 'e5243b', second: 'ffffff' },
  ] },
  { id: 'glasses', name: t('Bijoux', 'Jewellery'), groups: [
    { slot: 'glasses', name: t('Lunettes', 'Glasses'), options: [...NOTHING, ...list('glasses:Carrées:Square\nround:Rondes:Round\ncatseye:Papillon:Cat-eye\nsunglasses:De soleil:Sunglasses\nheartglasses:Cœurs:Hearts\nstarglasses:Étoiles:Stars\ngoggles:D’aviateur:Goggles\nmonocle:Monocle:Monocle\neyepatch:Cache-œil:Eyepatch\nmask:Masque:Mask')], view: 'head', colors: 'cloth', tints: 1, main: '35303d' },
    { slot: 'ears', name: t('Boucles d’oreilles', 'Earrings'), options: [...NOTHING, ...list('studs:Perles:Studs\nhoops:Anneaux:Hoops\nstars:Étoiles:Stars')], view: 'head', colors: 'cloth', tints: 1, main: 'ffd23e', only: 'human' },
    { slot: 'neck', name: t('Autour du cou', 'Around the neck'), options: [...NOTHING, ...list('scarf:Foulard:Scarf\nbandana:Bandana:Bandana\ntie:Cravate:Tie\nbowtie:Nœud papillon:Bow tie\nnecklace:Collier de perles:Pearl necklace\nchain:Chaîne:Chain\nmedal:Médaille:Medal\nflowers:Collier de fleurs:Flower necklace\nbell:Grelot:Bell')], view: 'torso', colors: 'cloth', tints: 1, main: 'ffd23e' },
  ] },
  { id: 'top', name: t('Hauts', 'Tops'), groups: [
    { slot: 'top', name: t('Sur le dos', 'On top'), options: TOPS, view: 'torso', colors: 'cloth', tints: 2, main: 'ff7a3d', second: 'fff3c9', only: 'body' },
    { slot: 'pattern', name: t('Motif du maillot', 'Jersey pattern'), options: list('plain:Uni:Plain\nstripes:Rayures:Stripes\nhoops:Cerceaux:Hoops\nhalves:Deux moitiés:Halves\nsash:En travers:Sash\nchest:Bande:Band\nchecks:Damier:Checks\nsleeves:Manches:Sleeves'), view: 'torso', tints: 0, main: '', only: 'jersey' },
    { slot: 'number', name: t('Numéro du maillot', 'Jersey number'), options: [], view: 'torso', tints: 0, main: '', only: 'jersey' },
  ] },
  { id: 'bottom', name: t('Bas', 'Bottoms'), groups: [
    { slot: 'bottom', name: t('Bas', 'Bottoms'), options: BOTTOMS, view: 'legs', colors: 'cloth', tints: 1, main: '4a63a8', only: 'human' },
    { slot: 'shoes', name: t('Aux pieds', 'On the feet'), options: SHOES, view: 'legs', colors: 'cloth', tints: 2, main: 'ffffff', second: '4a63a8', only: 'human' },
  ] },
  { id: 'things', name: t('Objets', 'Things'), groups: [
    { slot: 'hand', name: t('Dans la main', 'In the hand'), options: [...NOTHING, ...HAND], view: 'sitting', colors: 'cloth', tints: 1, main: 'e5243b' },
    { slot: 'back', name: t('Dans le dos', 'On the back'), options: [...NOTHING, ...list('cape:Cape:Cape\nbackpack:Sac à dos:Backpack\nwings:Ailes d’ange:Angel wings\nbatwings:Ailes de chauve-souris:Bat wings\nsword:Épée:Sword\nguitar:Guitare:Guitar\nboard:Planche:Board')], view: 'sitting', colors: 'cloth', tints: 2, main: 'e5243b' },
  ] },
];

/** Ce groupe a-t-il un sens pour cette apparence ? */
export function fits(group: Group, parts: Parts, photo: boolean): boolean {
  const body = parts.body?.[0];
  if (photo && (group.slot === 'body' || group.slot === 'skin')) return false;
  switch (group.only) {
    case 'human': return !body && (!photo || ['bottom', 'shoes'].includes(group.slot));
    case 'face': return !photo && body !== 'robot' && body !== 'ghost';
    case 'body': return body !== 'robot' && body !== 'ghost';
    case 'jersey': return parts.top?.[0] === 'jersey';
    default: return body !== 'ghost' || ['hat', 'glasses', 'body', 'skin'].includes(group.slot);
  }
}

// ————— Tenues toutes faites —————

export interface Outfit {
  id: string;
  name: Text;
  /** « * » est remplacé par la couleur choisie. */
  parts: string;
}
const o = (id: string, fr: string, en: string, parts: string): Outfit => ({ id, name: t(fr, en), parts });
export const OUTFITS: Outfit[] = [
  o('hoodie', 'Coton ouaté', 'Hoodie', 'top=hoodie,*,ffffff;bottom=jeans,46506b;shoes=sneakers,ffffff,*'),
  o('stripes', 'Marinière', 'Striped top', 'top=stripes,*,ffffff;bottom=jeans,4d6fa8;shoes=sneakers,ffffff;neck=scarf,*'),
  o('foot', 'Foot', 'Football kit', 'top=jersey,*,ffffff;pattern=chest;number=10;bottom=shorts,ffffff;shoes=cleats,2c2a35,*;hand=ball'),
  o('hero', 'Super-héros', 'Superhero', 'top=cape,*,ffd23e;bottom=leggings,*;shoes=boots,35303d,ffd23e;back=cape,35303d'),
  o('dress', 'Robe', 'Dress', 'top=dress,*,ffffff;shoes=loafers,ffffff;neck=necklace,ffffff'),
  o('suit', 'Costume', 'Suit', 'top=suit,*,ffffff;bottom=joggers,*;shoes=loafers,5b4636;neck=tie,35303d'),
  o('overalls', 'Salopette', 'Overalls', 'top=overalls,*,fff1c9;bottom=jeans,*;shoes=sneakers,ffffff'),
  o('rock', 'Rock', 'Rock', 'top=leather,35303d,*;bottom=ripped,46506b;shoes=boots,35303d;neck=chain,b9bcc6;hand=guitar,*'),
  o('ninja', 'Ninja', 'Ninja', 'top=wrap,*,35303d;bottom=joggers,35303d;shoes=sandals,35303d;neck=scarf,*;back=sword;glasses=mask,35303d'),
  o('space', 'Astronaute', 'Astronaut', 'top=space,*,ffffff;bottom=joggers,*;shoes=boots,ffffff'),
  o('wizard', 'Magicien', 'Wizard', 'hat=wizard,*,ffd23e;top=robe,*,ffd23e;shoes=slippers,ffd23e;hand=wand'),
  o('pyjama', 'Pyjama', 'Pyjamas', 'hat=nightcap,*;top=pyjama,*,ffffff;bottom=joggers,*;shoes=slippers,ffffff;hand=teddy'),
  o('winter', 'Plein hiver', 'Deep winter', 'hat=tuque,*,ffffff;top=puffer,*,ffffff;bottom=cargo,46506b;shoes=boots,5b4636;neck=scarf,ffffff;gloves=1'),
  o('beach', 'À la plage', 'At the beach', 'hat=straw,e8c86a,*;glasses=sunglasses,35303d;top=tank,*,ffffff;bottom=shorts,ffffff;shoes=sandals,8a5634;neck=flowers,ff9db5'),
  o('school', 'Écolier', 'Student', 'top=varsity,*,ffffff;bottom=jeans,46506b;shoes=hightops,ffffff,*;back=backpack,*'),
  o('pirate', 'Pirate', 'Pirate', 'hat=pirate,35303d;glasses=eyepatch;top=coat,*,fff3c9;bottom=baggy,5d6b86;shoes=boots,5b4636;back=sword'),
  o('knight', 'Chevalier', 'Knight', 'top=armor,b4bccb,*;bottom=leggings,9096a2;shoes=boots,b4bccb;back=cape,*;hand=shield,*,ffd23e'),
  o('royal', 'Majesté', 'Royalty', 'hat=crown,ffd23e,*;top=coat,*,ffd23e;bottom=leggings,ffffff;shoes=loafers,35303d;back=cape,*,ffffff'),
  o('djellaba', 'Djellaba', 'Djellaba', 'hat=fez,a81f33;top=djellaba,*,ffd23e;shoes=slippers,ffd23e'),
  o('chef', 'Chef', 'Chef', 'hat=chef,ffffff;top=apron,*,ffffff;bottom=jeans,46506b;shoes=sneakers,ffffff;neck=bandana,*'),
];
<<<<<<< HEAD
const WORN: (keyof Parts)[] = ['hat', 'glasses', 'top', 'pattern', 'number', 'gloves', 'bottom', 'shoes', 'neck', 'back', 'hand'];
=======
export const WORN: Exclude<keyof Parts, 'mark'>[] = ['hat', 'glasses', 'top', 'pattern', 'number', 'gloves', 'bottom', 'shoes', 'neck', 'back', 'hand'];
>>>>>>> ancien-compagnon

/** Enfile une tenue complète par-dessus le visage et les cheveux. */
export function wearOutfit(parts: Parts, outfit: Parts): Parts {
  const next = { ...parts };
  for (const slot of WORN) delete next[slot];
  return { ...next, ...outfit };
}

// ————— Couleurs —————

export interface Tint {
  value: string;
  name: Text;
}
const tints = (text: string): Tint[] =>
  text.trim().split(/\s*\n\s*/).map((line) => {
    const [value = '', fr = '', en = ''] = line.split(':');
    return { value, name: t(fr, en) };
  });
export const PALETTES: Record<NonNullable<Group['colors']>, Tint[]> = {
  cloth: tints(`
    e5243b:Rouge:Red
    ff7a3d:Orange:Orange
    ffd23e:Jaune:Yellow
    3faf6c:Vert:Green
    3fc7d9:Turquoise:Turquoise
    3f8ae0:Bleu:Blue
    35406b:Bleu nuit:Navy
    9a7af0:Violet:Purple
    ff8fc0:Rose:Pink
    a81f33:Bordeaux:Burgundy
    8a5634:Brun:Brown
    fff3c9:Crème:Cream
    ffffff:Blanc:White
    b9bcc6:Gris:Grey
    4b4f5c:Ardoise:Slate
    35303d:Noir:Black`),
  hair: tints(`
    35303d:Noir:Black
    5b3a29:Brun:Brown
    8a5634:Châtain:Chestnut
    d96a2b:Roux:Ginger
    eec35a:Blond:Blond
    fff3c9:Platine:Platinum
    b9bcc6:Gris:Grey
    ffffff:Blanc:White
    e5243b:Rouge:Red
    ff8fc0:Rose:Pink
    9a7af0:Violet:Purple
    3f8ae0:Bleu:Blue
    3fc7d9:Turquoise:Turquoise
    3faf6c:Vert:Green`),
  eyes: tints(`
    8a5634:Brun:Brown
    5b3a29:Brun foncé:Dark brown
    3f7fbf:Bleu:Blue
    46b98a:Vert:Green
    7d879c:Gris:Grey
    7a4dff:Violet:Purple
    ff8a00:Ambre:Amber
    d8203a:Rouge:Red
    ff4f9a:Rose:Pink
    35303d:Noir:Black`),
  skin: tints(`
    fbdcc4:Très claire:Very light
    f3c9a5:Claire:Light
    dfa97a:Dorée:Golden
    c08552:Mate:Tan
    93592f:Brune:Brown
    6b3f24:Foncée:Dark
    b5d99c:Verte:Green
    9bcdff:Bleue:Blue
    e8665a:Rouge:Red
    c9a7f2:Violette:Purple
    ffd95c:Jaune:Yellow
    dfe5ee:Argent:Silver
    ee7b30:Rousse:Fox red
    4c4859:Noire:Black
    ffffff:Blanche:White`),
};

/** Deux couleurs trop proches se confondraient. */
const gap = (a: string, b: string): number => [0, 2, 4].reduce((sum, at) => sum + Math.abs(parseInt(a.slice(at, at + 2), 16) - parseInt(b.slice(at, at + 2), 16)), 0);

/** La tenue dans cette couleur. Si l'accent se confond avec elle, il devient jaune (ou rouge sur du jaune). */
export function outfitIn(outfit: Outfit, color: string): string {
  return outfit.parts.split(';').map((part) => {
    if (!part.includes('*')) return part;
    return part.split(',').map((piece, i) => (piece === '*' ? color : i > 0 && gap(piece, color) < 120 ? (gap(color, 'ffd23e') < 160 ? 'e5243b' : 'ffd23e') : piece)).join(',');
  }).join(';');
}

// ————— Au hasard —————

export function randomParts(random: () => number = Math.random): Parts {
  const pick = <T>(from: readonly T[]): T => from[Math.floor(random() * from.length)]!;
  const chance = (p: number) => random() < p;
  const group = (slot: Slot) => TABS.flatMap((tab) => tab.groups).find((g) => g.slot === slot)!;
  const style = (slot: Slot) => pick(group(slot).options.filter((option) => option.style)).style;
  const cloth = () => pick(PALETTES.cloth).value;
  const color = cloth();
  const accent = pick(PALETTES.cloth.filter((tint) => gap(tint.value, color) > 200)).value;
  const part = (slot: Slot, main = chance(0.6) ? color : accent, second = accent): Part => [style(slot), main, second];
  const parts: Parts = {};
  if (chance(0.22)) {
    const species = pick(Object.keys(COATS).filter((id) => id !== 'ghost'));
    const [skin, main, second] = COATS[species]!;
    Object.assign(parts, { skin: [skin], body: [species, main, second] });
    if (chance(0.5)) parts.hat = part('hat');
    if (chance(0.5)) parts.neck = part('neck');
    if (species !== 'robot' && chance(0.4)) parts.top = part('top');
    return parts;
  }
  const hair = pick(PALETTES.hair).value;
  parts.skin = [pick(chance(0.92) ? PALETTES.skin.slice(0, 6) : PALETTES.skin.slice(6, 11)).value];
  parts.eyes = [chance(0.55) ? 'big' : pick(['star', 'lash', 'cat', 'sleepy']), pick(PALETTES.eyes).value];
  if (chance(0.4)) parts.face = [style('face')];
  if (chance(0.3)) parts.mouth = [pick(['teeth', 'smirk', 'cat'])];
  parts.hair = [style('hair'), hair, chance(0.25) ? cloth() : hair];
  if (parts.hair[2] === hair) parts.hair.length = 2;
  if (chance(0.4)) parts.hat = part('hat');
  if (chance(0.3)) parts.glasses = [style('glasses'), chance(0.6) ? '35303d' : accent];
  if (chance(0.3)) parts.mark = [[style('mark')]];
  if (chance(0.25)) parts.ears = [style('ears'), 'ffd23e'];
  parts.top = part('top', color);
  if (parts.top[0] === 'jersey') Object.assign(parts, { pattern: [style('pattern')], number: [String(1 + Math.floor(random() * 30))] });
  if (!['dress', 'robe', 'djellaba'].includes(parts.top[0])) parts.bottom = [style('bottom'), chance(0.5) ? '46506b' : accent];
  parts.shoes = [style('shoes'), pick(['ffffff', '35303d', '5b4636', accent]), color];
  if (chance(0.4)) parts.neck = part('neck', accent);
  if (chance(0.3)) parts.back = part('back');
  if (chance(0.55)) parts.hand = part('hand');
  return parts;
}
