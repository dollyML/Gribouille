import type { Text } from './data/characters';

export type Lang = 'fr' | 'en';

const fr = {
  title: 'Gribouille, un compagnon sur ta barre des tâches',
  description: 'Choisis un personnage ou ta photo : Gribouille en fait une petite figurine qui s’assoit à côté de l’horloge de ton PC Windows.',
  otherLang: 'English',
  home: 'Retour au début',
  back: 'Retour',
  headline: 'Un petit compagnon s’assoit sur ta barre des tâches',
  intro: 'Choisis qui tu veux, télécharge-le, et il s’installe à côté de l’horloge. Il cligne des yeux, il fait la sieste, et il râle si tu cliques dessus.',
  demoHint: 'Clique dessus !',
  demoLabel: 'Exemple de compagnon assis sur une barre des tâches. Clique pour le voir râler.',
  myPhoto: 'Ma photo',
  myPhotoText: 'Ta tête sur une figurine',
  aCharacter: 'Un personnage',
  aCharacterText: 'Ninja, footballeuse, chat…',
  notWindows: 'Gribouille marche sur un ordinateur Windows. Tu peux préparer ton compagnon ici, puis ouvrir son lien sur ton PC.',
  footer: 'Gratuit, sans compte. Ta photo ne quitte jamais ton appareil.',
  madeBy: 'Fait par Haitam Magdoul',
  code: 'Voir le code',

  whichPhoto: 'Où est ta photo ?',
  gallery: 'Galerie',
  camera: 'Appareil photo',
  files: 'Fichiers',
  photoPrivate: 'Ta photo reste sur ton appareil. Personne d’autre ne la voit.',
  photoTip: 'Une photo où on voit bien le visage, de face, marche le mieux.',
  searchingFace: 'Je cherche ton visage…',
  cutting: 'Je découpe…',
  notAnImage: 'Je n’arrive pas à ouvrir ce fichier. Choisis une photo JPG ou PNG.',
  smile: 'Souris !',
  takePhoto: 'Prendre la photo',
  openingCamera: 'J’allume l’appareil photo…',
  cameraBlocked: 'Ton navigateur bloque l’appareil photo. Clique sur le cadenas à côté de l’adresse, autorise l’appareil photo, puis réessaie.',
  cameraMissing: 'Je ne trouve pas d’appareil photo ici. Choisis plutôt une photo déjà prise.',
  tryAgain: 'Réessayer',
  otherPhoto: 'Choisir une autre photo',

  frameHead: 'Place la tête dans l’ovale',
  frameText: 'Glisse la photo avec ton doigt ou ta souris.',
  noFace: 'Je n’ai pas trouvé de visage, alors montre-moi où est la tête. Glisse la photo dans l’ovale.',
  smaller: 'Plus petit',
  bigger: 'Plus grand',
  frameLabel: 'Photo à placer dans l’ovale. Utilise les flèches pour la déplacer, plus et moins pour l’agrandir ou la réduire.',
  done: 'C’est bon',

  chooseClothes: 'Choisis ses vêtements',
  chooseColor: 'Et la couleur',
  reframe: 'Mieux placer la tête',
  next: 'Continuer',

  findCharacter: 'Tu sais qui tu veux ?',
  searchByName: 'Chercher par nom',
  searchByNameText: 'Écris un nom ou un mot',
  browse: 'Voir les catégories',
  browseText: 'Animé, foot, films, musique…',
  searchTitle: 'Cherche un personnage',
  searchPlaceholder: 'Ninja, Kiro, pirate…',
  searchIdeas: 'Quelques idées',
  results: (n: number) => (n === 0 ? 'Aucun personnage trouvé' : n === 1 ? '1 personnage' : `${n} personnages`),
  noResult: (q: string) => `Personne ne s’appelle « ${q} » ici : tous nos personnages sont inventés. Essaie un mot comme « ninja » ou « chat », ou utilise une photo.`,
  chooseCategory: 'Choisis une catégorie',
  chooseGenre: 'Quel genre ?',
  chooseNation: 'Quel pays ?',
  chooseCharacter: 'Qui veux-tu ?',

  nameTitle: 'Donne-lui un nom',
  nameLabel: 'Son nom',
  nameEmpty: 'Écris un nom pour continuer.',
  namePhoto: 'Mini-moi',
  make: 'Fabriquer mon compagnon',
  tryHim: 'Clique dessus pour le voir râler.',

  making: 'Je dessine ton compagnon…',
  makeFailed: 'Le téléchargement du programme a échoué. Vérifie ta connexion, puis réessaie.',
  ready: (n: string) => `${n} est prêt !`,
  readyText: (f: string) => `Le fichier ${f} est dans tes téléchargements. Fais ces trois choses :`,
  downloadAgain: 'Rien ne s’est téléchargé ? Clique ici',
  step1: 'Ouvre le fichier',
  step1Text: (f: string) => `Clique sur ${f} en haut à droite de ton navigateur. S’il dit que le fichier est rare, choisis « Conserver ».`,
  step2: 'Clique sur « Informations complémentaires »',
  step2Text: 'Windows montre une fenêtre bleue parce qu’il ne connaît pas encore ce programme.',
  step3: 'Clique sur « Exécuter quand même »',
  step3Text: 'Ton compagnon sort de derrière la barre des tâches et te salue.',
  winTitle: 'Windows a protégé votre ordinateur',
  winMore: 'Informations complémentaires',
  winRun: 'Exécuter quand même',
  winDont: 'Ne pas exécuter',
  goodbyeTitle: 'Pour lui dire au revoir',
  goodbyeText: 'Clique dessus avec le bouton droit de la souris, puis sur « Au revoir ». Pour l’effacer, supprime son fichier.',
  blockedTitle: 'Il n’y a pas de bouton « Exécuter quand même » ?',
  blockedText: 'Ton PC utilise le Contrôle intelligent des applications, qui refuse tous les programmes sans signature payante. Cette protection est utile : garde-la, et essaie plutôt sur un autre PC.',
  safeTitle: 'Est-ce que c’est sûr ?',
  safeText: 'Le programme n’utilise pas Internet et ne lit pas tes fichiers. Son code est public, tout le monde peut le vérifier.',
  another: 'En faire un autre',

  phoneTitle: (n: string) => `${n} t’attend sur ton PC`,
  phoneText: 'Les compagnons vivent sur Windows. Envoie-toi ce lien, puis ouvre-le sur ton ordinateur.',
  phonePhotoText: 'Les compagnons vivent sur Windows, et ta photo ne quitte pas cet appareil. Ouvre ce lien sur ton ordinateur et choisis la même photo.',
  share: 'Envoyer le lien',
  copy: 'Copier le lien',
  copied: 'Lien copié',

  bubble: {
    hello: (n: string) => `Salut, moi c’est ${n} !`,
    question: 'Je reviens quand tu allumes l’ordinateur ?',
    yes: 'Oui',
    no: 'Non',
    bye: 'Au revoir',
    auto: 'Revenir avec Windows',
  },
};

const en: typeof fr = {
  title: 'Gribouille, a companion on your taskbar',
  description: 'Pick a character or your own photo: Gribouille turns it into a little figure that sits next to the clock on your Windows PC.',
  otherLang: 'Français',
  home: 'Back to start',
  back: 'Back',
  headline: 'A little companion sits on your taskbar',
  intro: 'Pick anyone you like, download them, and they settle next to the clock. They blink, take naps, and grumble when you click on them.',
  demoHint: 'Click on me!',
  demoLabel: 'Example companion sitting on a taskbar. Click to see it grumble.',
  myPhoto: 'My photo',
  myPhotoText: 'Your head on a little figure',
  aCharacter: 'A character',
  aCharacterText: 'Ninja, footballer, cat…',
  notWindows: 'Gribouille runs on a Windows computer. You can get your companion ready here, then open its link on your PC.',
  footer: 'Free, no account. Your photo never leaves your device.',
  madeBy: 'Made by Haitam Magdoul',
  code: 'See the code',

  whichPhoto: 'Where is your photo?',
  gallery: 'Gallery',
  camera: 'Camera',
  files: 'Files',
  photoPrivate: 'Your photo stays on your device. Nobody else sees it.',
  photoTip: 'A photo with a clear face, looking straight ahead, works best.',
  searchingFace: 'Looking for your face…',
  cutting: 'Cutting it out…',
  notAnImage: 'I can’t open this file. Choose a JPG or PNG photo.',
  smile: 'Smile!',
  takePhoto: 'Take the photo',
  openingCamera: 'Turning the camera on…',
  cameraBlocked: 'Your browser is blocking the camera. Click the padlock next to the address, allow the camera, then try again.',
  cameraMissing: 'I can’t find a camera here. Choose a photo you already have instead.',
  tryAgain: 'Try again',
  otherPhoto: 'Choose another photo',

  frameHead: 'Put the head inside the oval',
  frameText: 'Drag the photo with your finger or mouse.',
  noFace: 'I couldn’t find a face, so show me where the head is. Drag the photo inside the oval.',
  smaller: 'Smaller',
  bigger: 'Bigger',
  frameLabel: 'Photo to place inside the oval. Use the arrow keys to move it, plus and minus to make it bigger or smaller.',
  done: 'Looks good',

  chooseClothes: 'Choose the clothes',
  chooseColor: 'And the colour',
  reframe: 'Reposition the head',
  next: 'Continue',

  findCharacter: 'Do you know who you want?',
  searchByName: 'Search by name',
  searchByNameText: 'Type a name or a word',
  browse: 'See the categories',
  browseText: 'Anime, football, movies, music…',
  searchTitle: 'Search for a character',
  searchPlaceholder: 'Ninja, Kiro, pirate…',
  searchIdeas: 'A few ideas',
  results: (n) => (n === 0 ? 'No character found' : n === 1 ? '1 character' : `${n} characters`),
  noResult: (q) => `Nobody is called “${q}” here: all our characters are made up. Try a word like “ninja” or “cat”, or use a photo.`,
  chooseCategory: 'Choose a category',
  chooseGenre: 'Which kind?',
  chooseNation: 'Which country?',
  chooseCharacter: 'Who do you want?',

  nameTitle: 'Give them a name',
  nameLabel: 'Name',
  nameEmpty: 'Type a name to continue.',
  namePhoto: 'Mini-me',
  make: 'Make my companion',
  tryHim: 'Click on them to see them grumble.',

  making: 'Drawing your companion…',
  makeFailed: 'The program could not be downloaded. Check your connection, then try again.',
  ready: (n) => `${n} is ready!`,
  readyText: (f) => `The file ${f} is in your downloads. Do these three things:`,
  downloadAgain: 'Nothing downloaded? Click here',
  step1: 'Open the file',
  step1Text: (f) => `Click ${f} at the top right of your browser. If it says the file is uncommon, choose “Keep”.`,
  step2: 'Click “More info”',
  step2Text: 'Windows shows a blue window because it doesn’t know this program yet.',
  step3: 'Click “Run anyway”',
  step3Text: 'Your companion pops up from behind the taskbar and waves at you.',
  winTitle: 'Windows protected your PC',
  winMore: 'More info',
  winRun: 'Run anyway',
  winDont: 'Don’t run',
  goodbyeTitle: 'To say goodbye',
  goodbyeText: 'Right-click your companion, then click “Goodbye”. To remove it, delete its file.',
  blockedTitle: 'Is there no “Run anyway” button?',
  blockedText: 'Your PC uses Smart App Control, which refuses every program without a paid signature. That protection is useful: keep it on, and try another PC instead.',
  safeTitle: 'Is it safe?',
  safeText: 'The program doesn’t use the internet and doesn’t read your files. Its code is public, so anyone can check it.',
  another: 'Make another one',

  phoneTitle: (n) => `${n} is waiting on your PC`,
  phoneText: 'Companions live on Windows. Send yourself this link, then open it on your computer.',
  phonePhotoText: 'Companions live on Windows, and your photo never leaves this device. Open this link on your computer and choose the same photo.',
  share: 'Send the link',
  copy: 'Copy the link',
  copied: 'Link copied',

  bubble: {
    hello: (n) => `Hi, I’m ${n}!`,
    question: 'Should I come back when you turn on the computer?',
    yes: 'Yes',
    no: 'No',
    bye: 'Goodbye',
    auto: 'Come back with Windows',
  },
};

const STORAGE_KEY = 'gribouille-lang';
const texts = { fr, en };

function initialLang(): Lang {
  try {
    const saved = localStorage.getItem(STORAGE_KEY);
    if (saved === 'fr' || saved === 'en') return saved;
  } catch {
    // Stockage bloqué : on se fie à la langue du navigateur.
  }
  return navigator.language.toLowerCase().startsWith('fr') ? 'fr' : 'en';
}

export let lang: Lang = initialLang();
export let t: typeof fr = texts[lang];

export function setLang(next: Lang): void {
  lang = next;
  t = texts[next];
  try {
    localStorage.setItem(STORAGE_KEY, next);
  } catch {
    // Tant pis : le choix vaudra pour cette visite.
  }
}

export const tr = (text: Text): string => text[lang];
