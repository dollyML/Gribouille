// Tous les personnages sont inventés pour Gribouille. Leur apparence tient en une ligne : voir look.ts.
import type { Look } from '../look';

export interface Text {
  fr: string;
  en: string;
}
export type CategoryId = 'anime' | 'foot' | 'cinema' | 'music' | 'games' | 'animals' | 'life' | 'party';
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

// Teintes de peau des joueurs, de la plus claire à la plus foncée
const [P1, P2, P3, P4, P5, P6] = ['fbdcc4', 'f3c9a5', 'dfa97a', 'c08552', '93592f', '6b3f24'] as const;
const [BLACK, BROWN, CHESTNUT, BLOND, GINGER] = ['35303d', '5b3a29', '8a5634', 'eec35a', 'd96a2b'] as const;

const character = (category: CategoryId, genre: string, name: string, fr: string, en: string, look: string): Character => ({
  id: `${category}-${slug(name)}`,
  name,
  role: t(fr, en),
  category,
  genre,
  look: { text: look },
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
  character('anime', 'action', 'Kiro', 'Ninja de minuit', 'Midnight ninja', 'skin=f3c9a5;eyes=big,7a4dff;brows=thick,3f3566;hair=spiky,3f3566;hat=band,e5243b;top=wrap,3d4a6b,e5243b;bottom=joggers,2f3a56;shoes=sandals,35303d;neck=scarf,e5243b;back=sword'),
  character('anime', 'action', 'Hanae', 'Samouraï des cerisiers', 'Cherry blossom samurai', 'skin=fbdcc4;eyes=big,d9487d;hair=highpony,35303d;hat=flowercrown,ff9db5;top=wrap,f7a8c4,8c2f55;bottom=longskirt,8c2f55;shoes=sandals,5b4636;back=sword'),
  character('anime', 'action', 'Dorag', 'Combattant au poing de feu', 'Fire fist fighter', 'skin=dfa97a;eyes=big,ff8a00;brows=thick,8f2419;mouth=teeth;hair=wild,d8402f,ffb02e;hat=headband,35303d;mark=bandage;top=tank,ffb02e,35303d;bottom=baggy,35303d;shoes=sandals,5b4636;neck=chain'),
  character('anime', 'action', 'Voltan', 'Guerrier de la foudre', 'Thunder warrior', 'skin=f3c9a5;eyes=big,2fb5c9;brows=thick,c98a1c;mouth=smirk;hair=saiyan,ffd23e,fff3c9;mark=scar;top=wrap,ff7a1a,24408e;bottom=baggy,ff7a1a;shoes=boots,24408e,ffd23e'),
  character('anime', 'magic', 'Lumi', 'Magicienne des étoiles', 'Star magician', 'skin=fbdcc4;eyes=star,3f9be8;hair=twintails,ff8fc0,c9a7f2;hat=bow,ffd23e;ears=stars,ffd23e;top=sailor,ffffff,5a7be0;bottom=pleated,5a7be0;shoes=boots,ffffff,5a7be0;hand=wand'),
  character('anime', 'magic', 'Orphée', 'Apprenti sorcier', 'Apprentice wizard', 'skin=93592f;eyes=big,46b98a;hair=curly,35303d;hat=wizard,4a3a8c,ffd23e;glasses=round,2c2a35;top=robe,5b48a8,ffd23e;shoes=boots,5b4636;neck=scarf,ffd23e;hand=book'),
  character('anime', 'magic', 'Nyra', 'Fille-chat des toits', 'Rooftop cat girl', 'skin=f3c9a5;eyes=cat,e8a01f;hair=bob,6e7bd9,b9c1ff;hat=catears,6e7bd9,f2a0ad;mark=fangs;top=hoodie,ffd23e,35303d;bottom=shorts,35303d;shoes=hightops,ff9db5;neck=bell'),
  character('anime', 'mecha', 'Zeko', 'Pilote de robot géant', 'Giant robot pilot', 'skin=f3c9a5;eyes=big,2f7fd0;brows=thin,1c4f86;hair=quiff,2f7fd0,8fc7ff;hat=goggles;top=space,ff6a3d,2c3f66;bottom=joggers,ff6a3d;shoes=boots,2c3f66'),
  character('anime', 'mecha', 'Unité Mo', 'Petit robot fidèle', 'Loyal little robot', 'body=robot,5cc8c0,ff6a3d;skin=dfe5ee;neck=scarf,ff6a3d'),
  character('anime', 'mecha', 'Astrid-9', 'Mécanicienne de l’espace', 'Space mechanic', 'skin=c08552;eyes=big,46b98a;hair=buns,f07a3a;hat=bandana,e5243b;mark=freckles;mark=paint,35303d;top=overalls,4d6fa8,ffffff;bottom=jeans,4d6fa8;shoes=boots,8a5634'),
  character('anime', 'school', 'Yuna', 'Présidente du club de lecture', 'Book club president', 'skin=fbdcc4;eyes=big,7a4dff;hair=princess,4b3b70;hat=band,ffffff;glasses=round,2c2a35;top=sailor,ffffff,35406b;bottom=pleated,35406b;shoes=loafers,5b4636;hand=book'),
  character('anime', 'school', 'Taro', 'Champion de volley', 'Volleyball champion', 'skin=dfa97a;eyes=big,8a5634;brows=thick,a85f18;mouth=teeth;hair=spiky,e88b2e;hat=headband,ffffff;top=jersey,ffffff,35303d;pattern=sleeves;number=7;bottom=shorts,35303d;shoes=sneakers,ffffff,e88b2e;hand=ball'),
  character('anime', 'school', 'Miko', 'Nouvelle élève timide', 'Shy new student', 'skin=f3c9a5;eyes=big,46b98a;hair=braids,7a4a2e;mark=freckles;top=sailor,fff4d6,2f8f74;bottom=pleated,2f8f74;shoes=loafers,5b4636;back=backpack,ff9db5'),
  character('anime', 'school', 'Ren', 'Rêveur du dernier rang', 'Back row dreamer', 'skin=fbdcc4;eyes=sleepy,3f7fbf;hair=emo,2f3a56,5cc8c0;ears=hoops,b9bcc6;top=varsity,2f3a56,ffffff;bottom=joggers,4b4f5c;shoes=hightops,ffffff,2f3a56;back=board'),
  character('anime', 'dark', 'Vesper', 'Vampire gourmand', 'Greedy vampire', 'skin=e9e2f2;face=long;eyes=big,d8203a;hair=parted,5e5a70;mark=fangs;top=tuxedo,35303d,ffffff;bottom=leggings,35303d;shoes=loafers,2c2a35;back=cape,35303d,a81f33'),
  character('anime', 'dark', 'Ombeline', 'Chasseuse de démons', 'Demon hunter', 'skin=c08552;eyes=big,a855f7;hair=straight,d9dbe6,a855f7;glasses=eyepatch;top=coat,35303d,7a4dff;bottom=leggings,4b4f5c;shoes=boots,35303d,7a4dff;neck=chain;back=sword'),
  character('anime', 'dark', 'Zizanie', 'Petit démon farceur', 'Prankster imp', 'skin=e8665a;face=elf;eyes=cat,ffc400;mouth=smirk;hair=short,35303d;hat=horns,fff3c9;mark=fangs;top=leather,35303d,ffffff;bottom=ripped,4b4f5c;shoes=boots,35303d;back=batwings,a81f33'),
];

const cinema = [
  character('cinema', 'action', 'Max Boum', 'Cascadeur', 'Stuntman', 'skin=f3c9a5;face=square;hair=pompadour,5b3a29;glasses=sunglasses;mark=bandage;beard=stubble,5b3a29;top=leather,35303d,ffffff;bottom=ripped,46506b;shoes=boots,5b4636'),
  character('cinema', 'action', 'Inès Volt', 'Agente secrète', 'Secret agent', 'skin=dfa97a;eyes=lash;mouth=lips,d8203a;hair=bob,35303d;glasses=sunglasses;ears=studs,ffd23e;top=suit,35303d,e5243b;bottom=joggers,35303d;shoes=loafers,2c2a35'),
  character('cinema', 'action', 'Colibri', 'Super-héroïne éclair', 'Lightning superhero', 'skin=93592f;eyes=big,ffb02e;hair=afro,35303d;mark=star,ffd23e;top=cape,1f8fff,ffd23e;bottom=leggings,1f8fff;shoes=boots,e5243b,ffd23e;back=cape,e5243b'),
  character('cinema', 'space', 'Capitaine Nova', 'Astronaute perdue', 'Lost astronaut', 'skin=f3c9a5;eyes=big,3f9be8;hair=short,d96a2b;hat=helmet,8fb4d9;mark=freckles;top=space,ffffff,ff6a3d;bottom=joggers,ffffff;shoes=boots,ff6a3d'),
  character('cinema', 'space', 'Blip', 'Extraterrestre poli', 'Polite alien', 'skin=8fd66b;face=heart;eyes=big,35303d;hair=bald;hat=propeller,7a4dff,ffd23e;top=space,c9b8ff,7a4dff;bottom=joggers,c9b8ff;shoes=boots,7a4dff;hand=flower'),
  character('cinema', 'space', 'R0-B1', 'Robot de compagnie', 'Companion robot', 'body=robot,f2f4f8,ffc400;skin=dfe5ee;hat=propeller,e5243b,ffd23e'),
  character('cinema', 'horror', 'Boubou', 'Fantôme de placard', 'Closet ghost', 'body=ghost;skin=f4f5fb;hat=bow,ff9db5'),
  character('cinema', 'horror', 'Morgane', 'Sorcière du marais', 'Swamp witch', 'skin=b5d99c;eyes=cat,ffb02e;mouth=smirk;hair=wavy,4a3a5c,8fd66b;hat=witch,35303d,7a4dff;mark=mole;top=robe,4b3d66,8fd66b;shoes=boots,35303d;hand=wand'),
  character('cinema', 'horror', 'Gaspard', 'Zombie fatigué', 'Tired zombie', 'skin=a9c7a0;eyes=sleepy;hair=wild,5b5348;mark=bandage;mark=scar;top=suit,6d6458,8a9a5b;bottom=ripped,6d6458;shoes=loafers,5b4636'),
  character('cinema', 'comedy', 'Tonton Pop', 'Roi du pop-corn', 'Popcorn king', 'skin=f3c9a5;face=chubby;hair=curly,d96a2b;glasses=round,2c2a35;beard=handlebar,d96a2b;top=stripes,ffffff,e5243b;bottom=jeans,4d6fa8;shoes=sneakers,e5243b;neck=bowtie,e5243b;hand=popcorn'),
  character('cinema', 'comedy', 'Zigoto', 'Clown maladroit', 'Clumsy clown', 'skin=fff3ea;face=chubby;hair=afro,ff6a3d;hat=tophat,7a4dff,ffd23e;mark=nose,e5243b;top=overalls,1fa35a,ffd23e;bottom=baggy,1fa35a;shoes=boots,e5243b;neck=bowtie,ffd23e;hand=balloon,e5243b'),
  character('cinema', 'comedy', 'Mamie Turbo', 'Grand-mère à moto', 'Biker grandma', 'skin=fbdcc4;hair=topknot,d5d7df;hat=moto,c2347a;glasses=catseye,7a4dff;top=leather,c2347a,ffffff;bottom=ripped,46506b;shoes=boots,35303d;neck=necklace,ffffff'),
  character('cinema', 'adventure', 'Barbe-Miel', 'Pirate gourmand', 'Sweet-toothed pirate', 'skin=dfa97a;hair=long,a8612a;beard=long,a8612a;hat=pirate,35303d;glasses=eyepatch;ears=hoops,ffd23e;top=coat,a81f33,fff3c9;bottom=baggy,5d6b86;shoes=boots,5b4636;back=sword'),
  character('cinema', 'adventure', 'Rosalie Lasso', 'Shérif du désert', 'Desert sheriff', 'skin=c08552;eyes=lash;hair=braids,5b3a29;hat=cowboy,b5622a,e5243b;top=flannel,e5243b,fff3c9;bottom=jeans,4d6fa8;shoes=boots,8a5634;neck=bandana,ffd23e'),
  character('cinema', 'adventure', 'Professeur Kart', 'Explorateur de temples', 'Temple explorer', 'skin=6b3f24;hair=buzz,35303d;beard=mustache,35303d;hat=fedora,8a6a42,35303d;top=leather,8a5634,ffffff;bottom=cargo,c4a574;shoes=boots,5b4636;back=backpack,6d8a4a;hand=lamp'),
  character('cinema', 'fantasy', 'Sire Gontran', 'Chevalier peureux', 'Timid knight', 'skin=fbdcc4;hat=knight,b4bccb,e5243b;top=armor,b4bccb,e5243b;bottom=leggings,9096a2;shoes=boots,b4bccb;back=cape,e5243b;hand=shield,3f8ae0,ffd23e'),
  character('cinema', 'fantasy', 'Reine Isolde', 'Reine des glaces à la vanille', 'Queen of vanilla ice cream', 'skin=6b3f24;eyes=lash;mouth=lips,c2347a;hair=princess,35303d;hat=crown,ffd23e,e5243b;top=dress,8fc7ff,ffffff;shoes=loafers,ffffff;neck=necklace,ffffff;back=cape,8fc7ff,ffffff'),
  character('cinema', 'fantasy', 'Merlinou', 'Enchanteur étourdi', 'Forgetful enchanter', 'skin=f3c9a5;brows=thick,eceef4;hair=long,eceef4;hat=wizard,1f6fd0,ffd23e;beard=long,eceef4;glasses=round,8a6a42;top=robe,2f7fd0,ffd23e;shoes=slippers,ffd23e;hand=wand'),
  character('cinema', 'fantasy', 'Clochette', 'Fée distraite', 'Absent-minded fairy', 'skin=f3c9a5;face=elf;eyes=star,7a4dff;hair=short,ffd23e;hat=flowercrown,ff9db5;mark=glitter;top=dress,8fdca6,ffffff;shoes=slippers,8fdca6;back=wings,d9f0ff;hand=wand'),
  character('cinema', 'behind', 'Clap', 'Réalisatrice', 'Film director', 'skin=93592f;hair=dreads,35303d;hat=beret,e5243b;glasses=glasses,2c2a35;top=longtee,35303d,ffffff;bottom=cargo,8a6a42;shoes=sneakers,ffffff;neck=scarf,ffd23e;hand=camera'),
  character('cinema', 'behind', 'Gédéon', 'Détective de film noir', 'Film noir detective', 'skin=f3c9a5;face=long;eyes=sleepy;hair=short,4b4f5c;beard=mustache,4b4f5c;hat=fedora,6b6877,35303d;top=coat,a39a86,ffffff;bottom=joggers,4b4f5c;shoes=loafers,35303d;neck=tie,8a2f3f;hand=lamp'),
];

const music = [
  character('music', 'pop', 'Lila Pop', 'Chanteuse à paillettes', 'Glitter singer', 'skin=f3c9a5;eyes=lash;hair=wavy,ff8fc0,c9a7f2;glasses=starglasses,ffd23e;mark=glitter;ears=stars,ffd23e;top=dress,ff4f9a,ffd23e;shoes=boots,ffffff;hand=mic'),
  character('music', 'pop', 'Jun', 'Danseur de boys band', 'Boy band dancer', 'skin=fbdcc4;eyes=big,7a4dff;hair=curtain,c9a7f2;ears=hoops,b9bcc6;top=varsity,c9a7f2,ffffff;bottom=baggy,35303d;shoes=hightops,ffffff,c9a7f2;neck=chain,b9bcc6'),
  character('music', 'pop', 'Solène', 'Voix d’or', 'Golden voice', 'skin=93592f;eyes=lash;mouth=lips,a81f33;hair=afro,8a4a24;ears=hoops,ffd23e;top=dress,ffb02e,e5243b;shoes=loafers,ffd23e;neck=necklace,ffd23e;hand=mic'),
  character('music', 'rap', 'MC Pantoufle', 'Rappeur du dimanche', 'Sunday rapper', 'skin=6b3f24;hair=cornrows,35303d;hat=backcap,e5243b,ffffff;glasses=sunglasses;beard=goatee,35303d;top=hoodie,1fa35a,ffffff;bottom=baggy,46506b;shoes=slippers,e5243b;neck=chain;hand=mic'),
  character('music', 'rap', 'Kaya Flow', 'Reine du freestyle', 'Freestyle queen', 'skin=c08552;eyes=lash;hair=dreads,35303d,ffd23e;hat=beanie,7a4dff,ffd23e;ears=hoops,ffd23e;top=puffer,35303d,ffd23e;bottom=cargo,7a4dff;shoes=hightops,ffd23e;hand=mic'),
  character('music', 'rap', 'Petit Tempo', 'Faiseur de rythmes', 'Beat maker', 'skin=dfa97a;hair=curly,35303d;hat=headphones,ff6a3d,ffffff;top=jersey,ffd23e,35303d;pattern=plain;number=23;bottom=shorts,35303d;shoes=hightops,ffffff,ff6a3d;hand=record'),
  character('music', 'rock', 'Riff', 'Guitariste électrique', 'Electric guitarist', 'skin=f3c9a5;eyes=big,1fa35a;mouth=smirk;hair=mohawk,1fa35a;ears=studs,b9bcc6;top=leather,35303d,e5243b;bottom=ripped,4b4f5c;shoes=boots,35303d;neck=chain,b9bcc6;hand=guitar'),
  character('music', 'rock', 'Roxane', 'Batteuse explosive', 'Explosive drummer', 'skin=fbdcc4;eyes=lash;mouth=teeth;hair=wild,e5243b,35303d;mark=star,ffd23e;top=tank,35303d,e5243b;bottom=ripped,46506b;shoes=boots,35303d;gloves=1;hand=sticks'),
  character('music', 'rock', 'Papi Métal', 'Vétéran du heavy', 'Heavy metal veteran', 'skin=f3c9a5;hair=long,b9bcc6;beard=long,b9bcc6;hat=bandana,35303d,ffffff;glasses=sunglasses;top=denim,46506b,35303d;bottom=ripped,35303d;shoes=boots,35303d;hand=guitar'),
  character('music', 'electro', 'DJ Câlin', 'DJ des siestes', 'Nap time DJ', 'skin=dfa97a;eyes=sleepy;hair=undercut,3fc7d9;hat=headphones,ff4f9a,35303d;top=hoodie,7a4dff,ffffff;bottom=joggers,35303d;shoes=slippers,3fc7d9;hand=record'),
  character('music', 'electro', 'Synthia', 'Robot musicien', 'Robot musician', 'body=robot,c9a7f2,ff4f9a;skin=dfe5ee;hat=headphones,ff4f9a,35303d;hand=record'),
  character('music', 'electro', 'Néon', 'Chat de discothèque', 'Disco cat', 'body=cat,6e7bd9,b9c1ff;skin=6e7bd9;eyes=big,8fd66b;hat=headphones,8fd66b,ff4f9a;glasses=heartglasses,ff4f9a;hand=record'),
  character('music', 'jazz', 'Louison', 'Trompettiste de minuit', 'Midnight trumpeter', 'skin=6b3f24;hair=short,35303d;hat=fedora,35406b,ffd23e;top=suit,35406b,ffd23e;bottom=joggers,35406b;shoes=loafers,ffffff;neck=tie,ffd23e;hand=trumpet'),
  character('music', 'jazz', 'Ella Swing', 'Diva du cabaret', 'Cabaret diva', 'skin=93592f;eyes=lash;mouth=lips,a81f33;mark=mole;hair=lowbun,35303d;hat=tiara,c9ced9,7a4dff;top=dress,a81f33,ffd23e;shoes=loafers,ffd23e;neck=necklace,ffffff;hand=mic'),
  character('music', 'jazz', 'Vieux Blues', 'Conteur à la guitare', 'Guitar storyteller', 'skin=6b3f24;hair=bald;beard=beard,b9bcc6;hat=fedora,8a6a42,e5243b;glasses=round,2c2a35;top=vest,8a6a42,ffffff;bottom=jeans,4d6fa8;shoes=loafers,5b4636;hand=guitar'),
  character('music', 'world', 'Samir', 'Voix du raï', 'Raï singer', 'skin=dfa97a;brows=thick,35303d;hair=quiff,35303d;beard=mustache,35303d;top=suit,ffffff,1fa35a;bottom=joggers,ffffff;shoes=loafers,5b4636;neck=chain;hand=mic'),
  character('music', 'world', 'Maâlem Idir', 'Maître gnaoua', 'Gnawa master', 'skin=6b3f24;hair=bald;beard=beard,b9bcc6;hat=turban,e5243b,ffd23e;top=djellaba,1f6fd0,ffd23e;shoes=slippers,ffd23e;hand=guitar'),
  character('music', 'world', 'Zahra', 'Violoniste andalouse', 'Andalusian violinist', 'skin=dfa97a;eyes=lash;hair=hijab,2f9c8f;top=robe,f7a8c4,2f9c8f;shoes=loafers,2f9c8f;hand=violin'),
  character('music', 'world', 'Younès', 'Conteur de la médina', 'Medina storyteller', 'skin=c08552;eyes=big,8a5634;hair=short,35303d;beard=stubble,35303d;hat=fez,a81f33;top=djellaba,fff3c9,8a5634;shoes=slippers,ffd23e;hand=coffee'),
  character('music', 'classical', 'Wolfi', 'Petit génie du clavecin', 'Harpsichord prodigy', 'skin=fbdcc4;hair=curly,eceef4;top=coat,a81f33,fff3c9;bottom=leggings,ffffff;shoes=loafers,35303d;neck=bowtie,ffffff;hand=book'),
  character('music', 'classical', 'Clémence', 'Violoniste étoile', 'Star violinist', 'skin=f3c9a5;eyes=lash;hair=lowbun,8a5634;ears=studs,ffffff;top=dress,35303d,c9ced9;shoes=loafers,c9ced9;neck=necklace,ffffff;hand=violin'),
];

const games = [
  character('games', 'adventure', 'Pixel', 'Héros à huit bits', 'Eight-bit hero', 'skin=f3c9a5;face=elf;eyes=big,7a4dff;hair=quiff,3fc7d9;hat=headband,ffd23e;top=armor,ff8fc0,7a4dff;bottom=leggings,7a4dff;shoes=boots,ff8fc0;back=sword;hand=shield,7a4dff,ffd23e'),
  character('games', 'adventure', 'Tilda', 'Archère des bois', 'Woodland archer', 'skin=c08552;face=elf;eyes=big,46b98a;hair=braid,d96a2b;hat=hood,2f8f5a;mark=stripes,2f8f5a;top=wrap,2f8f5a,8a5634;bottom=leggings,8a5634;shoes=boots,5b4636;back=cape,2f8f5a'),
  character('games', 'adventure', 'Gluon', 'Gelée apprivoisée', 'Tame jelly', 'body=ghost;skin=7fd8f2;hat=crown,ffd23e,e5243b'),
  character('games', 'builder', 'Brique', 'Bâtisseuse de mondes', 'World builder', 'skin=dfa97a;mouth=teeth;hair=ponytail,5b3a29;hat=hardhat,ffc400,ffffff;mark=paint,8a5634;top=overalls,ff7a1a,ffffff;bottom=jeans,ff7a1a;shoes=boots,8a5634;gloves=1'),
  character('games', 'builder', 'Pioche', 'Mineur optimiste', 'Cheerful miner', 'skin=f3c9a5;face=chubby;hair=bald;beard=long,d96a2b;hat=hardhat,e5243b,ffd23e;top=overalls,4b4f5c,c9ced9;bottom=cargo,4b4f5c;shoes=boots,5b4636;hand=lamp'),
  character('games', 'builder', 'Navet', 'Fermier du dimanche', 'Weekend farmer', 'skin=93592f;hair=short,35303d;hat=straw,e8c86a,1fa35a;top=overalls,4d6fa8,e5243b;bottom=jeans,4d6fa8;shoes=rainboots,1fa35a;neck=bandana,e5243b;hand=flower'),
  character('games', 'race', 'Zoum', 'Pilote de karting', 'Kart racer', 'skin=f3c9a5;eyes=big,3f9be8;hair=short,5b3a29;hat=moto,e5243b,ffffff;top=space,e5243b,ffffff;bottom=track,e5243b,ffffff;shoes=sneakers,ffffff;gloves=1'),
  character('games', 'race', 'Dérapia', 'Reine du virage', 'Queen of drifting', 'skin=6b3f24;eyes=lash;mouth=smirk;hair=twintails,1f8fff,ffd23e;hat=goggles;top=leather,1f8fff,ffd23e;bottom=track,35303d,ffd23e;shoes=hightops,ffd23e;hand=trophy'),
  character('games', 'player', 'Lag', 'Joueur du soir', 'Night gamer', 'skin=fbdcc4;eyes=sleepy;hair=wild,5b3a29;hat=headphones,1f8fff,35303d;glasses=glasses,2c2a35;top=pyjama,8fc7ff,ffffff;bottom=joggers,8fc7ff;shoes=slippers,ffffff;hand=pad'),
  character('games', 'player', 'Combo', 'Championne d’arcade', 'Arcade champion', 'skin=dfa97a;eyes=star,ff4f7b;hair=buns,ff4f7b,ffd23e;mark=hearts,ff4f7b;top=hoodie,ffd23e,ff4f7b;bottom=pleated,35303d;shoes=hightops,ff4f7b;hand=pad'),
  character('games', 'player', 'Kiwi', 'Collectionneur de monstres', 'Monster collector', 'skin=c08552;eyes=big,1fa35a;hair=short,35303d;hat=cap,1fa35a,ffffff;top=varsity,1fa35a,ffd23e;bottom=jeans,46506b;shoes=sneakers,e5243b;back=backpack,ffd23e;gloves=1'),
];

const animals = [
  character('animals', 'home', 'Moustache', 'Chat roux', 'Ginger cat', 'body=cat,f29a4a,fff0dd;skin=f29a4a;eyes=big,6aa84f;neck=bell,ffd23e'),
  character('animals', 'home', 'Réglisse', 'Chat noir', 'Black cat', 'body=cat,4c4859,7b768c;skin=4c4859;eyes=cat,ffd23e;neck=bowtie,e5243b'),
  character('animals', 'home', 'Biscuit', 'Chien fidèle', 'Loyal dog', 'body=dog;skin=d9a066;top=tee,e5243b,ffffff;neck=bandana,3f8ae0'),
  character('animals', 'home', 'Pompon', 'Lapin tout doux', 'Fluffy bunny', 'body=rabbit,efe6e4,ffffff;skin=efe6e4;eyes=big,d9487d;hand=flower'),
  character('animals', 'home', 'Gruyère', 'Souris gourmande', 'Hungry mouse', 'body=mouse,b9bcc6,eef0f5;skin=b9bcc6;neck=scarf,ffd23e'),
  character('animals', 'home', 'Truffe', 'Petit cochon', 'Little pig', 'body=pig,f7b5bd,fbd3d8;skin=f7b5bd;hat=straw,e8c86a,e5243b'),
  character('animals', 'home', 'Noisette', 'Hamster pressé', 'Hurried hamster', 'body=hamster,e0a25c,fff6e6;skin=e0a25c;hat=headband,e5243b'),
  character('animals', 'home', 'Poussinette', 'Poussin curieux', 'Curious chick', 'body=chick,ffd95c,fff3c9;skin=ffd95c;neck=bowtie,ff9db5'),
  character('animals', 'home', 'Coin-Coin', 'Canard sous la pluie', 'Duck in the rain', 'body=duck,ffffff,ffffff;skin=ffffff;hat=sunhat,ffd23e;top=raincoat,ffd23e,ffffff'),
  character('animals', 'forest', 'Caramel', 'Ours câlin', 'Cuddly bear', 'body=bear,a86b3c,dfb48a;skin=a86b3c;top=sweater,e5243b,ffffff'),
  character('animals', 'forest', 'Rusé', 'Renard malin', 'Clever fox', 'body=fox,ee7b30,ffffff;skin=ee7b30;eyes=cat,46b98a;neck=scarf,2f8f5a'),
  character('animals', 'forest', 'Rainette', 'Grenouille zen', 'Zen frog', 'body=frog,72c24f,d9f0b8;skin=72c24f;hat=straw,e8c86a'),
  character('animals', 'forest', 'Chapardeur', 'Raton laveur de nuit', 'Night raccoon', 'body=raccoon,8d92a1,d5d8e0;skin=8d92a1;hat=beanie,35303d;top=longtee,ffffff,35303d;back=backpack,8a6a42'),
  character('animals', 'forest', 'Brume', 'Loup solitaire', 'Lone wolf', 'body=wolf,7d879c,e6e9f0;skin=7d879c;eyes=big,ffc400;neck=scarf,a81f33'),
  character('animals', 'forest', 'Myrtille', 'Biche fleurie', 'Flowery doe', 'body=deer,c98a54,fbe7cf;skin=c98a54;eyes=lash;hat=flowercrown,ff9db5'),
  character('animals', 'forest', 'Hiboulot', 'Hibou savant', 'Wise owl', 'body=owl,9a6b43,f0dcbc;skin=9a6b43;hat=grad,35303d,ffd23e;glasses=round,2c2a35;hand=book'),
  character('animals', 'far', 'Bambou', 'Panda rêveur', 'Dreamy panda', 'body=panda,35303d,ffffff;skin=35303d;neck=scarf,8fdca6'),
  character('animals', 'far', 'Banquise', 'Manchot bien habillé', 'Well-dressed penguin', 'body=penguin,3d4a6b,ffffff;skin=3d4a6b;neck=bowtie,e5243b'),
  character('animals', 'far', 'Majesté', 'Lion coquet', 'Vain lion', 'body=lion,f2bd55,ffe5ad;skin=f2bd55;hat=crown,ffd23e,e5243b'),
  character('animals', 'far', 'Eucalyptus', 'Koala endormi', 'Sleepy koala', 'body=koala,a5adbd,e6e9f0;skin=a5adbd;eyes=sleepy;hat=nightcap,7a4dff'),
  character('animals', 'far', 'Banane', 'Singe farceur', 'Cheeky monkey', 'body=monkey,8a5a3a,f3c9a5;skin=8a5a3a;mouth=teeth;top=tee,ffd23e,1fa35a'),
  character('animals', 'legend', 'Perle', 'Licorne pressée de briller', 'Unicorn eager to shine', 'body=unicorn,fff6fb,ffe3f1;skin=fff6fb;eyes=star,c36be0;mark=glitter'),
  character('animals', 'legend', 'Braise', 'Petit dragon enrhumé', 'Little dragon with a cold', 'body=dragon,4fb477,fff0b8;skin=4fb477;eyes=cat,ff8a00;neck=scarf,e5243b'),
  character('animals', 'legend', 'Crocus', 'Dinosaure végétarien', 'Vegetarian dinosaur', 'body=dino,7ac26b,e8f6c8;skin=7ac26b;back=backpack,ff8a3d'),
];

const life = [
  character('life', 'jobs', 'Gaufrette', 'Cheffe pâtissière', 'Pastry chef', 'skin=dfa97a;face=chubby;eyes=big,8a5634;hair=lowbun,5b3a29;hat=chef,ffffff;top=apron,ff9db5,ffffff;bottom=jeans,46506b;shoes=sneakers,ffffff;neck=bowtie,ff9db5'),
  character('life', 'jobs', 'Lance', 'Pompier au grand cœur', 'Big-hearted firefighter', 'skin=93592f;face=square;mouth=teeth;hair=buzz,35303d;hat=hardhat,e5243b,ffd23e;top=raincoat,ffc400,e5243b;bottom=cargo,35303d;shoes=boots,35303d;gloves=1'),
  character('life', 'jobs', 'Docteure Pansou', 'Vétérinaire des peluches', 'Stuffed animal vet', 'skin=c08552;eyes=lash;hair=ponytail,35303d;glasses=glasses,3f8ae0;mark=bandage;top=coat,ffffff,8fdca6;bottom=joggers,8fdca6;shoes=sneakers,ffffff;hand=teddy'),
  character('life', 'jobs', 'Mirette', 'Peintre du dimanche', 'Sunday painter', 'skin=fbdcc4;eyes=big,3f9be8;hair=buns,d96a2b;hat=beret,35406b;mark=paint,3f8ae0;top=overalls,9bcdff,ffffff;bottom=jeans,9bcdff;shoes=sneakers,ffd23e;hand=brush'),
  character('life', 'jobs', 'Bit', 'Étudiante en informatique', 'Computer science student', 'skin=dfa97a;eyes=big,8a5634;hair=curly,35303d;hat=headphones,7a4dff,ffffff;glasses=round,2c2a35;top=hoodie,35303d,8fdca6;bottom=joggers,4b4f5c;shoes=sneakers,ffffff;back=backpack,3f8ae0;hand=coffee'),
  character('life', 'snow', 'Tuque', 'Roi de la glissade', 'King of sledding', 'skin=f3c9a5;mouth=teeth;hair=short,8a5634;hat=tuque,e5243b,ffffff;mark=freckles;top=puffer,3f8ae0,ffffff;bottom=cargo,46506b;shoes=boots,5b4636;neck=scarf,e5243b;gloves=1'),
  character('life', 'snow', 'Érabelle', 'Reine du sirop d’érable', 'Maple syrup queen', 'skin=fbdcc4;eyes=big,8a5634;hair=braids,d96a2b;hat=earmuffs,ff9db5;top=flannel,e5243b,35303d;bottom=jeans,46506b;shoes=boots,8a5634;neck=scarf,fff3c9;hand=coffee'),
  character('life', 'snow', 'Flocon', 'Patineur étoile', 'Star skater', 'skin=6b3f24;hair=buzz,35303d;hat=band,ffffff;top=sweater,8fc7ff,ffffff;bottom=leggings,35406b;shoes=hightops,ffffff;neck=medal'),
  character('life', 'sun', 'Coraline', 'Surfeuse matinale', 'Early morning surfer', 'skin=c08552;eyes=lash;hair=wavy,eec35a;glasses=sunglasses,ff6a3d;mark=freckles;top=tank,3fc7d9,ffffff;bottom=shorts,ff8a3d;shoes=sandals,5b4636;neck=flowers,ff9db5;back=board'),
  character('life', 'sun', 'Coco', 'Sauveteur de piscine', 'Pool lifeguard', 'skin=93592f;hair=curly,35303d;hat=backcap,e5243b,ffffff;glasses=sunglasses;top=tank,e5243b,ffffff;bottom=shorts,e5243b;shoes=sandals,35303d;neck=medal'),
  character('life', 'sun', 'Marguerite', 'Jardinière patiente', 'Patient gardener', 'skin=fbdcc4;eyes=big,46b98a;hair=braid,d5d7df;hat=sunhat,e8c86a,ff9db5;glasses=round,8a6a42;top=overalls,8fdca6,ffffff;bottom=jeans,8fdca6;shoes=rainboots,ffd23e;hand=flower'),
];

const party = [
  character('party', 'birthday', 'Confetti', 'Fêtard professionnel', 'Professional party-goer', 'skin=dfa97a;mouth=teeth;hair=curly,3f8ae0;hat=party,ff4f9a,ffd23e;glasses=starglasses,ffd23e;top=shirt,8fdca6,ffffff;bottom=shorts,ffffff;shoes=sneakers,ff4f9a;neck=bowtie,ff4f9a;hand=balloon,e5243b'),
  character('party', 'birthday', 'Diplôme', 'Première de promo', 'Top of the class', 'skin=6b3f24;eyes=lash;hair=dreads,35303d;hat=grad,35406b,ffd23e;top=robe,35406b,ffd23e;shoes=loafers,35303d;neck=medal;hand=book'),
  character('party', 'birthday', 'Smoking', 'Marié en avance', 'Early groom', 'skin=f3c9a5;hair=parted,5b3a29;beard=stubble,5b3a29;top=tuxedo,35303d,ffffff;bottom=joggers,35303d;shoes=loafers,2c2a35;neck=bowtie,e5243b;hand=flower'),
  character('party', 'winter', 'Papa Givre', 'Livreur de cadeaux', 'Gift deliverer', 'skin=fbdcc4;face=chubby;brows=thick,ffffff;hair=short,ffffff;beard=long,ffffff;hat=santa,e5243b,ffffff;glasses=round,d9a520;top=coat,e5243b,ffffff;bottom=baggy,e5243b;shoes=boots,35303d;gloves=1'),
  character('party', 'winter', 'Grelot', 'Lutin très occupé', 'Very busy elf', 'skin=f3c9a5;face=elf;eyes=big,1fa35a;hair=bowl,d96a2b;hat=nightcap,1fa35a,e5243b;mark=freckles;top=sweater,1fa35a,ffffff;bottom=leggings,e5243b;shoes=slippers,1fa35a;neck=bell'),
  character('party', 'winter', 'Galette', 'Renne en pull moche', 'Reindeer in an ugly sweater', 'body=deer,a86b3c,f3d9b8;skin=a86b3c;mark=nose,e5243b;top=sweater,e5243b,1fa35a;neck=scarf,ffffff'),
  character('party', 'spooky', 'Citronelle', 'Petite citrouille', 'Little pumpkin', 'skin=f3c9a5;eyes=big,ff8a00;hair=bob,35303d;hat=pumpkin,ff8a3d;top=dress,ff8a3d,35303d;bottom=leggings,35303d;shoes=boots,35303d;back=batwings,35303d'),
  character('party', 'spooky', 'Nuit-Noire', 'Chat de sorcière', 'Witch’s cat', 'body=cat,35303d,5e5a70;skin=35303d;eyes=cat,8fd66b;hat=witch,7a4dff,ffd23e;back=cape,7a4dff'),
  character('party', 'spooky', 'Minuscule', 'Fantôme en chaussettes', 'Ghost in socks', 'body=ghost;skin=e9e2f2;hat=witch,35303d,ff8a3d'),
];

// ————— Football —————
// Les nations dont la première division masculine est dans EA SPORTS FC 27 (liste vérifiée le 31 décembre 2026).
// Couleurs de maillot librement inspirées des pays, sans écusson ni joueur réel.
type Player = [name: string, skin: string, hair: string, hairColor: string];
type Nation = [id: string, fr: string, en: string, main: string, second: string, pattern: string, players: [Player, Player, Player]];
const NATIONS: Nation[] = [
  ['england', 'Angleterre', 'England', 'ffffff', 'c8102e', 'sash', [['Archie', P1, 'quiff', BLOND], ['Tobi', P6, 'short', BLACK], ['Poppy', P2, 'ponytail', GINGER]]],
  ['spain', 'Espagne', 'Spain', 'd3202f', 'ffc83d', 'sleeves', [['Paco', P3, 'curly', BLACK], ['Lucía', P2, 'ponytail', BROWN], ['Nacho', P2, 'short', BROWN]]],
  ['germany', 'Allemagne', 'Germany', 'ffffff', '35303d', 'chest', [['Klaus', P1, 'short', BLOND], ['Bülent', P3, 'quiff', BLACK], ['Greta', P1, 'braids', BLOND]]],
  ['italy', 'Italie', 'Italy', '1f66c9', 'ffffff', 'plain', [['Beppe', P3, 'parted', BLACK], ['Chiara', P2, 'long', BROWN], ['Dino', P2, 'bald', BLACK]]],
  ['france', 'France', 'France', '24408e', 'e5243b', 'chest', [['Malo', P2, 'quiff', CHESTNUT], ['Isidore', P6, 'afro', BLACK], ['Aya', P5, 'braids', BLACK]]],
  ['netherlands', 'Pays-Bas', 'Netherlands', 'ff7a1a', 'ffffff', 'plain', [['Joost', P1, 'long', BLOND], ['Femke', P1, 'ponytail', BLOND], ['Dewi', P5, 'dreads', BLACK]]],
  ['portugal', 'Portugal', 'Portugal', 'c4122f', '1b7a43', 'halves', [['Tiago', P3, 'short', BLACK], ['Benedita', P3, 'bob', BROWN], ['Zeca', P5, 'curly', BLACK]]],
  ['belgium', 'Belgique', 'Belgium', 'd9202e', '35303d', 'hoops', [['Lowie', P1, 'curly', GINGER], ['Fien', P1, 'bob', BLOND], ['Yannis', P5, 'short', BLACK]]],
  ['turkey', 'Turquie', 'Türkiye', 'ffffff', 'e30a17', 'chest', [['Kaan', P3, 'parted', BLACK], ['Defne', P2, 'long', BLACK], ['Cengiz', P3, 'short', BLACK]]],
  ['scotland', 'Écosse', 'Scotland', '1f3a6e', 'ffffff', 'checks', [['Hamish', P1, 'wild', GINGER], ['Isla', P1, 'braids', GINGER], ['Fergus', P1, 'bald', GINGER]]],
  ['austria', 'Autriche', 'Austria', 'e5243b', 'ffffff', 'chest', [['Seppi', P1, 'short', BROWN], ['Liesl', P1, 'buns', BLOND], ['Franzi', P2, 'quiff', BLOND]]],
  ['switzerland', 'Suisse', 'Switzerland', 'e0182d', 'ffffff', 'plain', [['Reto', P2, 'parted', BROWN], ['Noémie', P5, 'curly', BLACK], ['Urs', P1, 'bald', BROWN]]],
  ['denmark', 'Danemark', 'Denmark', 'c8102e', 'ffffff', 'sleeves', [['Asger', P1, 'quiff', BLOND], ['Freja', P1, 'long', BLOND], ['Ejnar', P1, 'short', CHESTNUT]]],
  ['sweden', 'Suède', 'Sweden', 'ffd23e', '1f66c9', 'plain', [['Nils', P1, 'short', BLOND], ['Ebba', P1, 'ponytail', BLOND], ['Sixten', P5, 'dreads', BLACK]]],
  ['norway', 'Norvège', 'Norway', 'd9202e', '24408e', 'sash', [['Torbjørn', P1, 'wild', BLOND], ['Solveig', P1, 'braids', BLOND], ['Odd', P1, 'curly', CHESTNUT]]],
  ['poland', 'Pologne', 'Poland', 'ffffff', 'dc143c', 'halves', [['Bolek', P1, 'short', BROWN], ['Zosia', P1, 'bob', BLOND], ['Łukaszek', P1, 'quiff', BROWN]]],
  ['romania', 'Roumanie', 'Romania', 'ffd000', '1f4fa8', 'sleeves', [['Dragoș', P2, 'curly', BROWN], ['Ilinca', P2, 'long', CHESTNUT], ['Vlad', P1, 'parted', BLACK]]],
  ['ireland', 'Irlande', 'Ireland', '1b8f4c', 'ff8a2e', 'stripes', [['Cillian', P1, 'curly', GINGER], ['Niamh', P1, 'long', GINGER], ['Paddy', P1, 'bald', GINGER]]],
  ['saudi-arabia', 'Arabie saoudite', 'Saudi Arabia', '11723c', 'ffffff', 'plain', [['Fahd', P4, 'short', BLACK], ['Reem', P3, 'hijab', 'ffffff'], ['Turki', P4, 'curly', BLACK]]],
  ['mexico', 'Mexique', 'Mexico', '157a4a', 'd3202f', 'hoops', [['Chava', P4, 'spiky', BLACK], ['Ximena', P3, 'braids', BLACK], ['Beto', P4, 'short', BLACK]]],
  ['usa', 'États-Unis', 'United States', 'ffffff', 'c8203a', 'hoops', [['Tyler', P2, 'short', BLOND], ['Jada', P6, 'buns', BLACK], ['Mateo', P4, 'curly', BLACK]]],
  ['canada', 'Canada', 'Canada', 'e01f2d', 'ffffff', 'halves', [['Zacharie', P2, 'short', BROWN], ['Amara', P6, 'braids', BLACK], ['Kai', P2, 'parted', BLACK]]],
  ['argentina', 'Argentine', 'Argentina', 'ffffff', '7fbfe8', 'stripes', [['Facu', P2, 'long', BROWN], ['Martina', P2, 'ponytail', BROWN], ['Tito', P3, 'curly', BLACK]]],
  ['south-korea', 'Corée du Sud', 'South Korea', 'e8344a', '35303d', 'plain', [['Seo-jun', P2, 'parted', BLACK], ['Ha-eun', P1, 'bob', BLACK], ['Do-yun', P2, 'short', BLACK]]],
  ['china', 'Chine', 'China', 'de2910', 'ffd23e', 'sash', [['Bao', P2, 'short', BLACK], ['Mei', P1, 'buns', BLACK], ['Tao', P2, 'quiff', BLACK]]],
  ['india', 'Inde', 'India', '2f8fe0', 'ff9933', 'sash', [['Arjun', P4, 'quiff', BLACK], ['Priya', P4, 'long', BLACK], ['Dev', P5, 'curly', BLACK]]],
  ['australia', 'Australie', 'Australia', 'ffcd00', '00704a', 'sleeves', [['Banjo', P2, 'wild', BLOND], ['Matilda', P2, 'ponytail', BLOND], ['Jarrah', P6, 'curly', BLACK]]],
];

const KEEPER_COLORS = ['ff9ecb', '7fd8c8', 'c9a7f2', 'ffb35c'];
const IRIS = ['8a5634', '3f7fbf', '46b98a', '5b3a29', '6b8f3f'];
const foot = NATIONS.flatMap(([id, , , main, second, pattern, players], n) =>
  players.map(([name, skin, hair, color], i) => {
    const keeper = i === 2;
    const roles = [t('Avant-centre', 'Striker'), t('Meneuse de jeu', 'Playmaker'), t('Gardien', 'Goalkeeper')];
    // Le deuxième joueur n'est pas toujours une femme, ni le gardien toujours un homme.
    if (['Tobi', 'Bülent', 'Isidore'].includes(name)) roles[1] = t('Meneur de jeu', 'Playmaker');
    if (['Poppy', 'Greta', 'Aya'].includes(name)) roles[2] = t('Gardienne', 'Goalkeeper');
    const woman = roles[i]!.fr.endsWith('se de jeu') || roles[i]!.fr === 'Gardienne';
    const shirt = keeper ? KEEPER_COLORS[n % 4]! : main;
    const shorts = keeper ? '35303d' : second;
    // Un petit détail chacun, pour qu'ils ne se ressemblent pas tous.
    const details = woman ? ['eyes=lash', 'hat=headband,ffffff', 'ears=studs,ffd23e', ''] : hair === 'hijab' ? [''] : ['mouth=teeth', `brows=thick,${color}`, `beard=stubble,${color}`, 'mark=bandage', ''];
    const detail = details[(n + i) % details.length]!;
    const parts = [
      `skin=${skin}`, !detail.startsWith('eyes') && `eyes=big,${IRIS[(n * 2 + i) % (skin === P1 || skin === P2 ? 5 : 1)]}`, `hair=${hair},${color}`, color === GINGER && 'mark=freckles', detail,
      `top=jersey,${shirt},${shorts}`, `pattern=${keeper ? 'plain' : pattern}`, `number=${keeper ? 1 : i === 0 ? 9 : 10}`, keeper && 'gloves=1',
      `bottom=shorts,${shorts}`, `shoes=cleats,${['2c2a35', 'ff6a3d', '8fd66b', 'ffffff'][(n + i) % 4]},${shirt}`, 'hand=ball',
    ];
    return character('foot', id, name, roles[i]!.fr, roles[i]!.en, parts.filter(Boolean).join(';'));
  }),
);

const legend = (name: string, fr: string, en: string, face: string, main: string, second: string, pattern: string, number: number, hand = 'trophy') =>
  character('foot', 'legends', name, fr, en, `${face};top=jersey,${main},${second};pattern=${pattern};number=${number};bottom=shorts,${second};shoes=cleats,ffd23e,${main};neck=medal;hand=${hand}`);
const legends = [
  legend('Le Maestro', 'Icône de la passe parfaite', 'Icon of the perfect pass', 'skin=f3c9a5;eyes=sleepy;hair=parted,b9bcc6;beard=stubble,b9bcc6', '7a4dff', 'ffd23e', 'sash', 10),
  legend('La Muraille', 'Icône de la défense', 'Icon of defending', 'skin=6b3f24;face=square;brows=thick,35303d;hair=bald;beard=beard,35303d;hat=headband,ffd23e', '35303d', 'ffd23e', 'stripes', 4),
  legend('Don Bicyclette', 'Icône du retourné acrobatique', 'Icon of the bicycle kick', 'skin=c08552;mouth=teeth;hair=curly,35303d;beard=handlebar,35303d', 'ffd23e', '1b7a43', 'chest', 11),
  legend('Reine Zéphyr', 'Icône de la vitesse', 'Icon of speed', 'skin=93592f;eyes=lash;hair=braids,35303d,ffd23e;hat=tiara,ffd23e,e5243b', 'ffffff', 'e5243b', 'halves', 7),
  legend('Papy Lucarne', 'Icône du coup franc', 'Icon of the free kick', 'skin=fbdcc4;hair=short,eceef4;beard=mustache,eceef4;glasses=round,2c2a35', '8a2f3f', '8fc7ff', 'sleeves', 8, 'ball'),
  legend('Araignée d’Or', 'Icône des arrêts impossibles', 'Icon of impossible saves', 'skin=dfa97a;eyes=cat,d9a520;hair=long,35303d;hat=cap,35303d,ffd23e;gloves=1', '35303d', 'd9a520', 'plain', 1),
];

export const CATEGORIES: Category[] = [
  { id: 'anime', name: t('Animé', 'Anime'), color: '#ff9db5', genres: [g('action', 'Action', 'Action'), g('magic', 'Magie', 'Magic'), g('mecha', 'Robots', 'Robots'), g('school', 'École', 'School'), g('dark', 'Frissons', 'Spooky')] },
  { id: 'foot', name: t('Foot', 'Football'), color: '#8fdca6', genres: [g('legends', 'Icônes', 'Icons'), ...NATIONS.map(([id, fr, en]) => g(id, fr, en))] },
  { id: 'cinema', name: t('Films', 'Movies'), color: '#ffd95c', genres: [g('action', 'Action', 'Action'), g('space', 'Espace', 'Space'), g('horror', 'Peur', 'Scary'), g('comedy', 'Comédie', 'Comedy'), g('adventure', 'Aventure', 'Adventure'), g('fantasy', 'Contes', 'Fairy tales'), g('behind', 'Enquête et tournage', 'Mystery and film crew')] },
  { id: 'music', name: t('Musique', 'Music'), color: '#c5b0ff', genres: [g('pop', 'Pop', 'Pop'), g('rap', 'Rap', 'Rap'), g('rock', 'Rock', 'Rock'), g('electro', 'Électro', 'Electronic'), g('jazz', 'Jazz et blues', 'Jazz and blues'), g('world', 'Maghreb', 'Maghreb'), g('classical', 'Classique', 'Classical')] },
  { id: 'games', name: t('Jeux vidéo', 'Video games'), color: '#9bcdff', genres: [g('adventure', 'Aventure', 'Adventure'), g('builder', 'Construction', 'Building'), g('race', 'Course', 'Racing'), g('player', 'Joueurs', 'Gamers')] },
  { id: 'animals', name: t('Animaux', 'Animals'), color: '#ffb87f', genres: [g('home', 'À la maison', 'At home'), g('forest', 'En forêt', 'In the forest'), g('far', 'Au bout du monde', 'Far away'), g('legend', 'De légende', 'Mythical')] },
  { id: 'life', name: t('La vraie vie', 'Real life'), color: '#8fe0d6', genres: [g('jobs', 'Métiers', 'Jobs'), g('snow', 'Plein hiver', 'Deep winter'), g('sun', 'Plein été', 'High summer')] },
  { id: 'party', name: t('Fêtes', 'Parties'), color: '#ffcf70', genres: [g('birthday', 'Grands jours', 'Big days'), g('winter', 'Noël', 'Christmas'), g('spooky', 'Halloween', 'Halloween')] },
];

export const CHARACTERS: Character[] = [...anime, ...legends, ...foot, ...cinema, ...music, ...games, ...animals, ...life, ...party];

export const findCharacter = (id: string): Character | undefined => CHARACTERS.find((c) => c.id === id);
export const findCategory = (id: string): Category | undefined => CATEGORIES.find((c) => c.id === id);
export const inGenre = (category: string, genre: string): Character[] => CHARACTERS.filter((c) => c.category === category && c.genre === genre);
