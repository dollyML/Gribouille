// Tous les personnages sont inventés pour Gribouille.
import type { Hair, JerseyPattern, Look, Prop } from '../draw/look';

export interface Text {
  fr: string;
  en: string;
}
export type CategoryId = 'anime' | 'foot' | 'cinema' | 'music' | 'games' | 'animals';
export interface Genre {
  id: string;
  name: Text;
}
export interface Category {
  id: CategoryId;
  name: Text;
  color: string;
  genres: Genre[];
}
export interface Character {
  id: string;
  name: string;
  role: Text;
  category: CategoryId;
  genre: string;
  look: Look;
}

const t = (fr: string, en: string): Text => ({ fr, en });
const g = (id: string, fr: string, en: string): Genre => ({ id, name: t(fr, en) });

// Teintes de peau, de la plus claire à la plus foncée
const [P1, P2, P3, P4, P5, P6] = ['#fbdcc4', '#f3c9a5', '#dfa97a', '#c08552', '#93592f', '#6b3f24'] as const;
const [BLACK, BROWN, CHESTNUT, BLOND, GINGER, GREY] = ['#35303d', '#5b3a29', '#8a5634', '#eec35a', '#d96a2b', '#b9bcc6'] as const;

const character = (category: CategoryId, genre: string, name: string, fr: string, en: string, look: Look): Character => ({
  id: `${category}-${slug(name)}`,
  name,
  role: t(fr, en),
  category,
  genre,
  look,
});

/** Minuscules sans accents, pour les identifiants et la recherche. */
export function slug(text: string): string {
  return text
    .normalize('NFD')
    .replace(/[\u0300-\u036f]/g, '')
    .replace(/ø/gi, 'o')
    .replace(/ł/gi, 'l')
    .toLowerCase()
    .replace(/[^a-z0-9]+/g, '-')
    .replace(/^-|-$/g, '');
}

const anime = [
  character('anime', 'action', 'Kiro', 'Ninja de minuit', 'Midnight ninja', { skin: P2, hair: ['spiky', '#3f3566'], hat: ['band', '#e5243b'], iris: '#7a4dff', outfit: ['wrap', '#3d4a6b', '#e5243b'], prop: 'sword' }),
  character('anime', 'action', 'Hanae', 'Samouraï des cerisiers', 'Cherry blossom samurai', { skin: P1, hair: ['ponytail', BLACK], iris: '#d9487d', outfit: ['wrap', '#f7a8c4', '#8c2f55'], prop: 'sword' }),
  character('anime', 'action', 'Dorag', 'Combattant au poing de feu', 'Fire fist fighter', { skin: P3, hair: ['wild', '#d8402f'], iris: '#ff8a00', extras: ['bandage'], outfit: ['wrap', '#ffb02e', '#35303d'] }),
  character('anime', 'magic', 'Lumi', 'Magicienne des étoiles', 'Star magician', { skin: P1, hair: ['twintails', '#ff8fc0'], iris: '#3f9be8', outfit: ['sailor', '#ffffff', '#5a7be0'], prop: 'wand' }),
  character('anime', 'magic', 'Orphée', 'Apprenti sorcier', 'Apprentice wizard', { skin: P5, hair: ['curly', BLACK], hat: ['witch', '#4a3a8c', '#ffd23e'], iris: '#46b98a', outfit: ['robe', '#5b48a8', '#ffd23e'], prop: 'book' }),
  character('anime', 'magic', 'Nyra', 'Fille-chat des toits', 'Rooftop cat girl', { skin: P2, hair: ['bob', '#6e7bd9'], hat: ['catears', '#6e7bd9', '#f2a0ad'], iris: '#e8a01f', extras: ['fangs'], outfit: ['hoodie', '#ffd23e', '#35303d'] }),
  character('anime', 'mecha', 'Zeko', 'Pilote de robot géant', 'Giant robot pilot', { skin: P2, hair: ['quiff', '#2f7fd0'], iris: '#2f7fd0', outfit: ['space', '#ff6a3d', '#2c3f66'] }),
  character('anime', 'mecha', 'Unité Mo', 'Petit robot fidèle', 'Loyal little robot', { skin: '#dfe5ee', robot: true, outfit: ['metal', '#5cc8c0', '#ff6a3d'] }),
  character('anime', 'mecha', 'Astrid-9', 'Mécanicienne de l’espace', 'Space mechanic', { skin: P4, hair: ['buns', '#f07a3a'], iris: '#46b98a', extras: ['freckles'], outfit: ['overalls', '#4d6fa8', '#ffffff'] }),
  character('anime', 'school', 'Yuna', 'Présidente du club de lecture', 'Book club president', { skin: P1, hair: ['long', '#4b3b70'], iris: '#7a4dff', extras: ['glasses'], outfit: ['sailor', '#ffffff', '#35406b'], prop: 'book' }),
  character('anime', 'school', 'Taro', 'Champion de volley', 'Volleyball champion', { skin: P3, hair: ['spiky', '#e88b2e'], iris: '#8a5634', outfit: ['tee', '#f5f5f5', '#35303d'] }),
  character('anime', 'school', 'Miko', 'Nouvelle élève timide', 'Shy new student', { skin: P2, hair: ['braids', '#7a4a2e'], iris: '#46b98a', outfit: ['sailor', '#fff4d6', '#2f8f74'] }),
  character('anime', 'dark', 'Vesper', 'Vampire gourmand', 'Greedy vampire', { skin: '#e9e2f2', hair: ['parted', '#5e5a70'], iris: '#d8203a', extras: ['fangs'], outfit: ['cape', '#35303d', '#a81f33'] }),
  character('anime', 'dark', 'Ombeline', 'Chasseuse de démons', 'Demon hunter', { skin: P4, hair: ['long', '#d9dbe6'], iris: '#a855f7', extras: ['eyepatch'], outfit: ['coat', '#35303d', '#7a4dff'], prop: 'sword' }),
  character('anime', 'dark', 'Zizanie', 'Petit démon farceur', 'Prankster imp', { skin: '#e8665a', hair: ['short', BLACK], hat: ['horns', '#fff3c9'], iris: '#ffc400', extras: ['fangs'], outfit: ['tee', '#35303d', '#ffffff'] }),
];

const cinema = [
  character('cinema', 'action', 'Max Boum', 'Cascadeur', 'Stuntman', { skin: P2, hair: ['quiff', BROWN], extras: ['sunglasses', 'bandage'], outfit: ['jacket', '#35303d', '#ffffff'] }),
  character('cinema', 'action', 'Inès Volt', 'Agente secrète', 'Secret agent', { skin: P3, hair: ['bob', BLACK], extras: ['sunglasses'], outfit: ['suit', '#35303d', '#e5243b'] }),
  character('cinema', 'action', 'Colibri', 'Super-héroïne éclair', 'Lightning superhero', { skin: P5, hair: ['afro', BLACK], extras: ['star'], outfit: ['cape', '#1f8fff', '#e5243b'] }),
  character('cinema', 'space', 'Capitaine Nova', 'Astronaute perdue', 'Lost astronaut', { skin: P2, hair: ['short', GINGER], hat: ['helmet', '#8fb4d9'], outfit: ['space', '#ffffff', '#ff6a3d'] }),
  character('cinema', 'space', 'Blip', 'Extraterrestre poli', 'Polite alien', { skin: '#8fd66b', hat: ['band', '#7a4dff'], iris: '#35303d', outfit: ['space', '#c9b8ff', '#7a4dff'] }),
  character('cinema', 'space', 'R0-B1', 'Robot de compagnie', 'Companion robot', { skin: '#dfe5ee', robot: true, outfit: ['metal', '#f2f4f8', '#ffc400'] }),
  character('cinema', 'horror', 'Boubou', 'Fantôme de placard', 'Closet ghost', { skin: '#f4f5fb', ghost: true, outfit: ['none', '#f4f5fb', '#f4f5fb'] }),
  character('cinema', 'horror', 'Morgane', 'Sorcière du marais', 'Swamp witch', { skin: '#b5d99c', hair: ['long', '#4a3a5c'], hat: ['witch', '#35303d', '#7a4dff'], outfit: ['robe', '#4b3d66', '#8fd66b'], prop: 'wand' }),
  character('cinema', 'horror', 'Gaspard', 'Zombie fatigué', 'Tired zombie', { skin: '#a9c7a0', hair: ['wild', '#5b5348'], extras: ['bandage'], outfit: ['suit', '#6d6458', '#8a9a5b'] }),
  character('cinema', 'comedy', 'Tonton Pop', 'Roi du pop-corn', 'Popcorn king', { skin: P2, hair: ['curly', GINGER], extras: ['glasses'], outfit: ['stripes', '#ffffff', '#e5243b'], prop: 'popcorn' }),
  character('cinema', 'comedy', 'Zigoto', 'Clown maladroit', 'Clumsy clown', { skin: '#fff3ea', hair: ['afro', '#ff6a3d'], extras: ['makeup'], outfit: ['overalls', '#1fa35a', '#ffd23e'] }),
  character('cinema', 'comedy', 'Mamie Turbo', 'Grand-mère à moto', 'Biker grandma', { skin: P1, hair: ['buns', GREY], extras: ['glasses'], outfit: ['jacket', '#c2347a', '#ffffff'] }),
  character('cinema', 'adventure', 'Barbe-Miel', 'Pirate gourmand', 'Sweet-toothed pirate', { skin: P3, hair: ['long', '#a8612a'], hat: ['pirate', '#35303d'], extras: ['eyepatch', 'beard'], outfit: ['coat', '#a81f33', '#fff3c9'], prop: 'sword' }),
  character('cinema', 'adventure', 'Rosalie Lasso', 'Shérif du désert', 'Desert sheriff', { skin: P4, hair: ['braids', BROWN], hat: ['cowboy', '#b5622a', '#e5243b'], outfit: ['stripes', '#fff3c9', '#c98d4f'] }),
  character('cinema', 'adventure', 'Professeur Kart', 'Explorateur de temples', 'Temple explorer', { skin: P6, hair: ['short', BLACK], hat: ['fedora', '#8a6a42', '#35303d'], extras: ['mustache'], outfit: ['coat', '#c4a574', '#ffffff'], prop: 'lamp' }),
  character('cinema', 'fantasy', 'Sire Gontran', 'Chevalier peureux', 'Timid knight', { skin: P1, hat: ['knight', '#b4bccb', '#e5243b'], outfit: ['armor', '#b4bccb', '#e5243b'], prop: 'sword' }),
  character('cinema', 'fantasy', 'Reine Isolde', 'Reine des glaces à la vanille', 'Queen of vanilla ice cream', { skin: P6, hair: ['long', BLACK], hat: ['crown', '#ffd23e', '#e5243b'], outfit: ['dress', '#8fc7ff', '#ffffff'] }),
  character('cinema', 'fantasy', 'Merlinou', 'Enchanteur étourdi', 'Forgetful enchanter', { skin: P2, hair: ['long', '#eceef4'], hat: ['witch', '#1f6fd0', '#ffd23e'], extras: ['beard'], outfit: ['robe', '#2f7fd0', '#ffd23e'], prop: 'wand' }),
  character('cinema', 'behind', 'Clap', 'Réalisatrice', 'Film director', { skin: P5, hair: ['dreads', BLACK], hat: ['beret', '#e5243b'], extras: ['glasses'], outfit: ['tee', '#35303d', '#ffffff'], prop: 'camera' }),
  character('cinema', 'behind', 'Gédéon', 'Détective de film noir', 'Film noir detective', { skin: P2, hair: ['short', '#4b4f5c'], hat: ['fedora', '#6b6877', '#35303d'], extras: ['mustache'], outfit: ['coat', '#a39a86', '#ffffff'], prop: 'lamp' }),
];

const music = [
  character('music', 'pop', 'Lila Pop', 'Chanteuse à paillettes', 'Glitter singer', { skin: P2, hair: ['long', '#ff8fc0'], extras: ['star'], outfit: ['dress', '#ff4f9a', '#ffd23e'], prop: 'mic' }),
  character('music', 'pop', 'Jun', 'Danseur de boys band', 'Boy band dancer', { skin: P1, hair: ['parted', '#c9a7f2'], iris: '#7a4dff', outfit: ['jacket', '#ffffff', '#c9a7f2'] }),
  character('music', 'pop', 'Solène', 'Voix d’or', 'Golden voice', { skin: P5, hair: ['afro', '#8a4a24'], outfit: ['dress', '#ffb02e', '#e5243b'], prop: 'mic' }),
  character('music', 'rap', 'MC Pantoufle', 'Rappeur du dimanche', 'Sunday rapper', { skin: P6, hair: ['short', BLACK], hat: ['cap', '#e5243b', '#ffffff'], extras: ['sunglasses'], outfit: ['hoodie', '#1fa35a', '#ffffff'], prop: 'mic' }),
  character('music', 'rap', 'Kaya Flow', 'Reine du freestyle', 'Freestyle queen', { skin: P4, hair: ['braids', BLACK], hat: ['beanie', '#7a4dff', '#ffd23e'], outfit: ['hoodie', '#35303d', '#ffd23e'], prop: 'mic' }),
  character('music', 'rap', 'Petit Tempo', 'Faiseur de rythmes', 'Beat maker', { skin: P3, hair: ['curly', BLACK], hat: ['headphones', '#ff6a3d', '#ffffff'], outfit: ['tee', '#ffd23e', '#35303d'] }),
  character('music', 'rock', 'Riff', 'Guitariste électrique', 'Electric guitarist', { skin: P2, hair: ['mohawk', '#1fa35a'], outfit: ['jacket', '#35303d', '#e5243b'], prop: 'guitar' }),
  character('music', 'rock', 'Roxane', 'Batteuse explosive', 'Explosive drummer', { skin: P1, hair: ['wild', '#e5243b'], extras: ['star'], outfit: ['tee', '#35303d', '#ffffff'], prop: 'sticks' }),
  character('music', 'rock', 'Papi Métal', 'Vétéran du heavy', 'Heavy metal veteran', { skin: P2, hair: ['long', GREY], extras: ['beard', 'sunglasses'], outfit: ['jacket', '#5b3a29', '#35303d'], prop: 'guitar' }),
  character('music', 'electro', 'DJ Câlin', 'DJ des siestes', 'Nap time DJ', { skin: P3, hair: ['quiff', '#3fc7d9'], hat: ['headphones', '#ff4f9a', '#35303d'], outfit: ['hoodie', '#7a4dff', '#ffffff'], prop: 'record' }),
  character('music', 'electro', 'Synthia', 'Robot musicien', 'Robot musician', { skin: '#dfe5ee', robot: true, outfit: ['metal', '#c9a7f2', '#ff4f9a'] }),
  character('music', 'electro', 'Néon', 'Chat de discothèque', 'Disco cat', { skin: '#6e7bd9', animal: 'cat', hat: ['headphones', '#8fd66b', '#ff4f9a'], outfit: ['none', '#6e7bd9', '#b9c1ff'], prop: 'record' }),
  character('music', 'jazz', 'Louison', 'Trompettiste de minuit', 'Midnight trumpeter', { skin: P6, hair: ['short', BLACK], hat: ['fedora', '#35406b', '#ffd23e'], outfit: ['suit', '#35406b', '#ffd23e'], prop: 'trumpet' }),
  character('music', 'jazz', 'Ella Swing', 'Diva du cabaret', 'Cabaret diva', { skin: P5, hair: ['bob', BLACK], hat: ['tiara', '#c9ced9', '#7a4dff'], outfit: ['dress', '#a81f33', '#ffd23e'], prop: 'mic' }),
  character('music', 'jazz', 'Vieux Blues', 'Conteur à la guitare', 'Guitar storyteller', { skin: P6, hair: ['bald', GREY], hat: ['fedora', '#8a6a42', '#e5243b'], extras: ['beard', 'glasses'], outfit: ['overalls', '#4d6fa8', '#ffffff'], prop: 'guitar' }),
  character('music', 'world', 'Samir', 'Voix du raï', 'Raï singer', { skin: P3, hair: ['quiff', BLACK], extras: ['mustache'], outfit: ['suit', '#ffffff', '#1fa35a'], prop: 'mic' }),
  character('music', 'world', 'Maâlem Idir', 'Maître gnaoua', 'Gnawa master', { skin: P6, hat: ['turban', '#e5243b', '#ffd23e'], extras: ['beard'], hair: ['bald', GREY], outfit: ['robe', '#1f6fd0', '#ffd23e'], prop: 'guitar' }),
  character('music', 'world', 'Zahra', 'Violoniste andalouse', 'Andalusian violinist', { skin: P3, hair: ['hijab', '#2f9c8f'], outfit: ['robe', '#f7a8c4', '#2f9c8f'], prop: 'violin' }),
  character('music', 'classical', 'Wolfi', 'Petit génie du clavecin', 'Harpsichord prodigy', { skin: P1, hair: ['curly', '#eceef4'], outfit: ['coat', '#a81f33', '#fff3c9'], prop: 'book' }),
  character('music', 'classical', 'Clémence', 'Violoniste étoile', 'Star violinist', { skin: P2, hair: ['buns', CHESTNUT], outfit: ['dress', '#35303d', '#c9ced9'], prop: 'violin' }),
];

const games = [
  character('games', 'adventure', 'Pixel', 'Héros à huit bits', 'Eight-bit hero', { skin: P2, hair: ['quiff', '#3fc7d9'], outfit: ['armor', '#ff8fc0', '#7a4dff'], prop: 'sword' }),
  character('games', 'adventure', 'Tilda', 'Archère des bois', 'Woodland archer', { skin: P4, hair: ['ponytail', GINGER], hat: ['hood', '#2f8f5a'], iris: '#46b98a', outfit: ['wrap', '#2f8f5a', '#8a5634'] }),
  character('games', 'adventure', 'Gluon', 'Gelée apprivoisée', 'Tame jelly', { skin: '#7fd8f2', ghost: true, outfit: ['none', '#7fd8f2', '#7fd8f2'] }),
  character('games', 'builder', 'Brique', 'Bâtisseuse de mondes', 'World builder', { skin: P3, hair: ['bob', BROWN], hat: ['hardhat', '#ffc400', '#ffffff'], outfit: ['overalls', '#ff7a1a', '#ffffff'] }),
  character('games', 'builder', 'Pioche', 'Mineur optimiste', 'Cheerful miner', { skin: P2, hat: ['hardhat', '#e5243b', '#ffd23e'], extras: ['beard'], hair: ['bald', GINGER], outfit: ['stripes', '#c9ced9', '#4b4f5c'], prop: 'lamp' }),
  character('games', 'builder', 'Navet', 'Fermier du dimanche', 'Weekend farmer', { skin: P5, hair: ['short', BLACK], hat: ['cowboy', '#e8c86a', '#1fa35a'], outfit: ['overalls', '#4d6fa8', '#e5243b'] }),
  character('games', 'race', 'Zoum', 'Pilote de karting', 'Kart racer', { skin: P2, hat: ['helmet', '#e5243b'], hair: ['short', BROWN], outfit: ['space', '#e5243b', '#ffffff'] }),
  character('games', 'race', 'Dérapia', 'Reine du virage', 'Queen of drifting', { skin: P6, hair: ['twintails', '#1f8fff'], outfit: ['jacket', '#1f8fff', '#ffd23e'], prop: 'trophy' }),
  character('games', 'player', 'Lag', 'Joueur du soir', 'Night gamer', { skin: P1, hair: ['wild', BROWN], hat: ['headphones', '#1f8fff', '#35303d'], extras: ['glasses'], outfit: ['pyjama', '#8fc7ff', '#ffffff'], prop: 'pad' }),
  character('games', 'player', 'Combo', 'Championne d’arcade', 'Arcade champion', { skin: P3, hair: ['buns', '#ff4f7b'], outfit: ['hoodie', '#ffd23e', '#ff4f7b'], prop: 'pad' }),
];

const fur = (skin: string, belly: string): Pick<Look, 'skin' | 'outfit'> => ({ skin, outfit: ['none', skin, belly] });
const animals = [
  character('animals', 'home', 'Moustache', 'Chat roux', 'Ginger cat', { ...fur('#f29a4a', '#fff0dd'), animal: 'cat' }),
  character('animals', 'home', 'Réglisse', 'Chat noir', 'Black cat', { ...fur('#4c4859', '#7b768c'), animal: 'cat', iris: '#ffd23e' }),
  character('animals', 'home', 'Biscuit', 'Chien fidèle', 'Loyal dog', { skin: '#d9a066', animal: 'dog', outfit: ['tee', '#e5243b', '#ffffff'] }),
  character('animals', 'home', 'Pompon', 'Lapin tout doux', 'Fluffy bunny', { ...fur('#efe6e4', '#ffffff'), animal: 'rabbit' }),
  character('animals', 'home', 'Gruyère', 'Souris gourmande', 'Hungry mouse', { ...fur('#b9bcc6', '#eef0f5'), animal: 'mouse' }),
  character('animals', 'home', 'Truffe', 'Petit cochon', 'Little pig', { ...fur('#f7b5bd', '#fbd3d8'), animal: 'pig' }),
  character('animals', 'forest', 'Caramel', 'Ours câlin', 'Cuddly bear', { ...fur('#a86b3c', '#dfb48a'), animal: 'bear' }),
  character('animals', 'forest', 'Rusé', 'Renard malin', 'Clever fox', { ...fur('#ee7b30', '#ffffff'), animal: 'fox' }),
  character('animals', 'forest', 'Rainette', 'Grenouille zen', 'Zen frog', { ...fur('#72c24f', '#d9f0b8'), animal: 'frog' }),
  character('animals', 'far', 'Bambou', 'Panda rêveur', 'Dreamy panda', { ...fur('#35303d', '#ffffff'), animal: 'panda' }),
  character('animals', 'far', 'Banquise', 'Manchot bien habillé', 'Well-dressed penguin', { ...fur('#3d4a6b', '#ffffff'), animal: 'penguin' }),
  character('animals', 'far', 'Majesté', 'Lion coquet', 'Vain lion', { ...fur('#f2bd55', '#ffe5ad'), animal: 'lion' }),
  character('animals', 'far', 'Eucalyptus', 'Koala endormi', 'Sleepy koala', { ...fur('#a5adbd', '#e6e9f0'), animal: 'koala' }),
];

// ————— Football —————
// Les nations dont la première division masculine est dans EA SPORTS FC 27 (liste vérifiée le 31 décembre 2026).
// Couleurs de maillot librement inspirées des pays, sans écusson ni joueur réel.
type Player = [name: string, skin: string, hair: Hair, hairColor: string];
type Nation = [id: string, fr: string, en: string, main: string, second: string, pattern: JerseyPattern, players: [Player, Player, Player]];
const NATIONS: Nation[] = [
  ['england', 'Angleterre', 'England', '#ffffff', '#c8102e', 'sash', [['Archie', P1, 'quiff', BLOND], ['Tobi', P6, 'short', BLACK], ['Poppy', P2, 'ponytail', GINGER]]],
  ['spain', 'Espagne', 'Spain', '#d3202f', '#ffc83d', 'sleeves', [['Paco', P3, 'curly', BLACK], ['Lucía', P2, 'ponytail', BROWN], ['Nacho', P2, 'short', BROWN]]],
  ['germany', 'Allemagne', 'Germany', '#ffffff', '#35303d', 'chest', [['Klaus', P1, 'short', BLOND], ['Bülent', P3, 'quiff', BLACK], ['Greta', P1, 'braids', BLOND]]],
  ['italy', 'Italie', 'Italy', '#1f66c9', '#ffffff', 'plain', [['Beppe', P3, 'parted', BLACK], ['Chiara', P2, 'long', BROWN], ['Dino', P2, 'bald', BLACK]]],
  ['france', 'France', 'France', '#24408e', '#e5243b', 'chest', [['Malo', P2, 'quiff', CHESTNUT], ['Isidore', P6, 'afro', BLACK], ['Aya', P5, 'braids', BLACK]]],
  ['netherlands', 'Pays-Bas', 'Netherlands', '#ff7a1a', '#ffffff', 'plain', [['Joost', P1, 'long', BLOND], ['Femke', P1, 'ponytail', BLOND], ['Dewi', P5, 'dreads', BLACK]]],
  ['portugal', 'Portugal', 'Portugal', '#c4122f', '#1b7a43', 'halves', [['Tiago', P3, 'short', BLACK], ['Benedita', P3, 'bob', BROWN], ['Zeca', P5, 'curly', BLACK]]],
  ['belgium', 'Belgique', 'Belgium', '#d9202e', '#35303d', 'hoops', [['Lowie', P1, 'curly', GINGER], ['Fien', P1, 'bob', BLOND], ['Yannis', P5, 'short', BLACK]]],
  ['turkey', 'Turquie', 'Türkiye', '#ffffff', '#e30a17', 'chest', [['Kaan', P3, 'parted', BLACK], ['Defne', P2, 'long', BLACK], ['Cengiz', P3, 'short', BLACK]]],
  ['scotland', 'Écosse', 'Scotland', '#1f3a6e', '#ffffff', 'checks', [['Hamish', P1, 'wild', GINGER], ['Isla', P1, 'braids', GINGER], ['Fergus', P1, 'bald', GINGER]]],
  ['austria', 'Autriche', 'Austria', '#e5243b', '#ffffff', 'chest', [['Seppi', P1, 'short', BROWN], ['Liesl', P1, 'buns', BLOND], ['Franzi', P2, 'quiff', BLOND]]],
  ['switzerland', 'Suisse', 'Switzerland', '#e0182d', '#ffffff', 'plain', [['Reto', P2, 'parted', BROWN], ['Noémie', P5, 'curly', BLACK], ['Urs', P1, 'bald', BROWN]]],
  ['denmark', 'Danemark', 'Denmark', '#c8102e', '#ffffff', 'sleeves', [['Asger', P1, 'quiff', BLOND], ['Freja', P1, 'long', BLOND], ['Ejnar', P1, 'short', CHESTNUT]]],
  ['sweden', 'Suède', 'Sweden', '#ffd23e', '#1f66c9', 'plain', [['Nils', P1, 'short', BLOND], ['Ebba', P1, 'ponytail', BLOND], ['Sixten', P5, 'dreads', BLACK]]],
  ['norway', 'Norvège', 'Norway', '#d9202e', '#24408e', 'sash', [['Torbjørn', P1, 'wild', BLOND], ['Solveig', P1, 'braids', BLOND], ['Odd', P1, 'curly', CHESTNUT]]],
  ['poland', 'Pologne', 'Poland', '#ffffff', '#dc143c', 'halves', [['Bolek', P1, 'short', BROWN], ['Zosia', P1, 'bob', BLOND], ['Łukaszek', P1, 'quiff', BROWN]]],
  ['romania', 'Roumanie', 'Romania', '#ffd000', '#1f4fa8', 'sleeves', [['Dragoș', P2, 'curly', BROWN], ['Ilinca', P2, 'long', CHESTNUT], ['Vlad', P1, 'parted', BLACK]]],
  ['ireland', 'Irlande', 'Ireland', '#1b8f4c', '#ff8a2e', 'stripes', [['Cillian', P1, 'curly', GINGER], ['Niamh', P1, 'long', GINGER], ['Paddy', P1, 'bald', GINGER]]],
  ['saudi-arabia', 'Arabie saoudite', 'Saudi Arabia', '#11723c', '#ffffff', 'plain', [['Fahd', P4, 'short', BLACK], ['Reem', P3, 'hijab', '#ffffff'], ['Turki', P4, 'curly', BLACK]]],
  ['mexico', 'Mexique', 'Mexico', '#157a4a', '#d3202f', 'hoops', [['Chava', P4, 'spiky', BLACK], ['Ximena', P3, 'braids', BLACK], ['Beto', P4, 'short', BLACK]]],
  ['usa', 'États-Unis', 'United States', '#ffffff', '#c8203a', 'hoops', [['Tyler', P2, 'short', BLOND], ['Jada', P6, 'buns', BLACK], ['Mateo', P4, 'curly', BLACK]]],
  ['canada', 'Canada', 'Canada', '#e01f2d', '#ffffff', 'halves', [['Zacharie', P2, 'short', BROWN], ['Amara', P6, 'braids', BLACK], ['Kai', P2, 'parted', BLACK]]],
  ['argentina', 'Argentine', 'Argentina', '#ffffff', '#7fbfe8', 'stripes', [['Facu', P2, 'long', BROWN], ['Martina', P2, 'ponytail', BROWN], ['Tito', P3, 'curly', BLACK]]],
  ['south-korea', 'Corée du Sud', 'South Korea', '#e8344a', '#35303d', 'plain', [['Seo-jun', P2, 'parted', BLACK], ['Ha-eun', P1, 'bob', BLACK], ['Do-yun', P2, 'short', BLACK]]],
  ['china', 'Chine', 'China', '#de2910', '#ffd23e', 'sash', [['Bao', P2, 'short', BLACK], ['Mei', P1, 'buns', BLACK], ['Tao', P2, 'quiff', BLACK]]],
  ['india', 'Inde', 'India', '#2f8fe0', '#ff9933', 'sash', [['Arjun', P4, 'quiff', BLACK], ['Priya', P4, 'long', BLACK], ['Dev', P5, 'curly', BLACK]]],
  ['australia', 'Australie', 'Australia', '#ffcd00', '#00704a', 'sleeves', [['Banjo', P2, 'wild', BLOND], ['Matilda', P2, 'ponytail', BLOND], ['Jarrah', P6, 'curly', BLACK]]],
];

const KEEPER_COLORS = ['#ff9ecb', '#7fd8c8', '#c9a7f2', '#ffb35c'];
const foot = NATIONS.flatMap(([id, , , main, second, pattern, players], n) =>
  players.map(([name, skin, hair, color], i) => {
    const keeper = i === 2;
    const roles = [t('Avant-centre', 'Striker'), t('Meneuse de jeu', 'Playmaker'), t('Gardien', 'Goalkeeper')];
    // Le deuxième joueur n'est pas toujours une femme, ni le gardien toujours un homme.
    if (['Tobi', 'Bülent', 'Isidore'].includes(name)) roles[1] = t('Meneur de jeu', 'Playmaker');
    if (['Poppy', 'Greta', 'Aya'].includes(name)) roles[2] = t('Gardienne', 'Goalkeeper');
    const look: Look = {
      skin,
      hair: [hair, color],
      outfit: ['jersey', keeper ? KEEPER_COLORS[n % 4]! : main, keeper ? '#35303d' : second],
      jersey: { pattern: keeper ? 'plain' : pattern, number: keeper ? 1 : i === 0 ? 9 : 10, keeper },
      prop: 'ball',
    };
    return character('foot', id, name, roles[i]!.fr, roles[i]!.en, look);
  }),
);

const legend = (name: string, fr: string, en: string, look: Omit<Look, 'outfit' | 'jersey'>, main: string, second: string, pattern: JerseyPattern, number: number, prop: Prop = 'trophy') =>
  character('foot', 'legends', name, fr, en, { ...look, outfit: ['jersey', main, second], jersey: { pattern, number }, prop });
const legends = [
  legend('Le Maestro', 'Icône de la passe parfaite', 'Icon of the perfect pass', { skin: P2, hair: ['parted', GREY] }, '#7a4dff', '#ffd23e', 'sash', 10),
  legend('La Muraille', 'Icône de la défense', 'Icon of defending', { skin: P6, hair: ['bald', BLACK], extras: ['beard'] }, '#35303d', '#ffd23e', 'stripes', 4),
  legend('Don Bicyclette', 'Icône du retourné acrobatique', 'Icon of the bicycle kick', { skin: P4, hair: ['curly', BLACK], extras: ['mustache'] }, '#ffd23e', '#1b7a43', 'chest', 11),
  legend('Reine Zéphyr', 'Icône de la vitesse', 'Icon of speed', { skin: P5, hair: ['braids', BLACK], hat: ['tiara', '#ffd23e', '#e5243b'] }, '#ffffff', '#e5243b', 'halves', 7),
  legend('Papy Lucarne', 'Icône du coup franc', 'Icon of the free kick', { skin: P1, hair: ['short', '#eceef4'], extras: ['glasses', 'mustache'] }, '#8a2f3f', '#8fc7ff', 'sleeves', 8, 'ball'),
  legend('Araignée d’Or', 'Icône des arrêts impossibles', 'Icon of impossible saves', { skin: P3, hair: ['long', BLACK], hat: ['cap', '#35303d', '#ffd23e'] }, '#35303d', '#d9a520', 'plain', 1),
];

export const CATEGORIES: Category[] = [
  { id: 'anime', name: t('Animé', 'Anime'), color: '#ff9db5', genres: [g('action', 'Action', 'Action'), g('magic', 'Magie', 'Magic'), g('mecha', 'Robots', 'Robots'), g('school', 'École', 'School'), g('dark', 'Frissons', 'Spooky')] },
  { id: 'foot', name: t('Foot', 'Football'), color: '#8fdca6', genres: [g('legends', 'Icônes', 'Icons'), ...NATIONS.map(([id, fr, en]) => g(id, fr, en))] },
  { id: 'cinema', name: t('Films', 'Movies'), color: '#ffd95c', genres: [g('action', 'Action', 'Action'), g('space', 'Espace', 'Space'), g('horror', 'Peur', 'Scary'), g('comedy', 'Comédie', 'Comedy'), g('adventure', 'Aventure', 'Adventure'), g('fantasy', 'Contes', 'Fairy tales'), g('behind', 'Enquête et tournage', 'Mystery and film crew')] },
  { id: 'music', name: t('Musique', 'Music'), color: '#c5b0ff', genres: [g('pop', 'Pop', 'Pop'), g('rap', 'Rap', 'Rap'), g('rock', 'Rock', 'Rock'), g('electro', 'Électro', 'Electronic'), g('jazz', 'Jazz et blues', 'Jazz and blues'), g('world', 'Maghreb', 'Maghreb'), g('classical', 'Classique', 'Classical')] },
  { id: 'games', name: t('Jeux vidéo', 'Video games'), color: '#9bcdff', genres: [g('adventure', 'Aventure', 'Adventure'), g('builder', 'Construction', 'Building'), g('race', 'Course', 'Racing'), g('player', 'Joueurs', 'Gamers')] },
  { id: 'animals', name: t('Animaux', 'Animals'), color: '#ffb87f', genres: [g('home', 'À la maison', 'At home'), g('forest', 'En forêt', 'In the forest'), g('far', 'Au bout du monde', 'Far away')] },
];

export const CHARACTERS: Character[] = [...anime, ...legends, ...foot, ...cinema, ...music, ...games, ...animals];

export const findCharacter = (id: string): Character | undefined => CHARACTERS.find((c) => c.id === id);
export const findCategory = (id: string): Category | undefined => CATEGORIES.find((c) => c.id === id);
export const inGenre = (category: string, genre: string): Character[] => CHARACTERS.filter((c) => c.category === category && c.genre === genre);
