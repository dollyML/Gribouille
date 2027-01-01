# Fiche du Microsoft Store

À recopier dans le Centre partenaires. Tout ce qui est écrit ici doit rester vrai dans le code.

## Réglages

| Page | Réponse |
| --- | --- |
| Pricing and availability | Gratuit, tous les marchés. Public privé d'abord, voir [README.md](README.md) |
| Properties, Category | Personalization (ou Entertainment si elle n'est pas proposée) |
| Privacy policy URL | `https://dollyml.github.io/Gribouille/#/confidentialite` |
| Website | `https://dollyml.github.io/Gribouille/` |
| Support contact info | `https://github.com/dollyML/Gribouille/issues` |
| Age ratings | Aucune violence, aucun achat, aucun échange entre utilisateurs, aucune position partagée avec d'autres utilisateurs. L'application peut utiliser Internet, seulement pour la météo d'une ville écrite par l'utilisateur |
| Properties, *Does this product access, collect, or transmit personal information?* | Yes : la ville, si l'utilisateur l'écrit. La page de confidentialité l'explique |
| Store logo 1:1 | `logo-300.png`, à côté du paquet |
| Screenshots | Les cinq du dossier [`captures`](captures), aussi jointes au paquet, prises sur un vrai Windows en 1920 × 1080 |

## Pourquoi `runFullTrust` (Submission options, en anglais)

> Gribouille is a classic Win32 desktop companion. It draws a small transparent, always-on-top window that sits and walks on the edge of the taskbar, follows the taskbar when it moves, and hides while a full-screen app is running. It reacts to the mouse position, the time since the last input, the clock and the battery level. These Win32 features (layered windows, taskbar position, full-screen detection, system-wide cursor position and idle time) are not available to an app running in the UWP sandbox. The app does not run elevated, never reads what the user types outside its own bubble, and only reads the .gribouille files the user opens. It uses the network only if the user types a city in its settings: it then asks the Open-Meteo weather service (HTTPS) for that city's weather about once an hour. This is off by default.

## Notes for certification (en anglais)

> No account is needed. 1) Launch Gribouille from Start: a mascot appears on the taskbar, near the clock, and offers to open our website. 2) On https://dollyml.github.io/Gribouille/?apercu choose a character, then "Make my companion", then the second button to download a .gribouille file. 3) Open the file: the companion replaces the mascot. Click it: it grumbles. Move the mouse back and forth over it: it is happy. Drag it and let go: it falls back onto the taskbar. Right-click it for its menu: hug, snacks, games, nap, "More" (friendship, settings and so on), and "Goodbye" to close it. When nobody touches the computer for 3 minutes, it strolls along the taskbar, and runs back when the mouse moves. The app has no main window by design. Starting with Windows is off by default and is only turned on if the user answers "Yes" or ticks the box in Settings. Sound is off by default: "Play", "Music", "With sound, softly" lets you hear the short tunes it plays. Weather is off by default: "More", "Settings", "Follow my city's weather", type a city.

## Français

**Description**

> Un petit compagnon dessiné vit sur ta barre des tâches, à côté de l'horloge.
>
> Pour choisir ton compagnon, il te faut le site gratuit https://dollyml.github.io/Gribouille/ : prends un personnage, ta propre photo, ou compose ton avatar de la tête aux pieds. Donne-lui un nom et un caractère, et reçois son petit fichier. Ouvre-le, et il s'installe.
>
> Il balance les jambes, bâille, s'étire et suit ta souris des yeux. Il lit, dessine, jongle. De temps en temps, pendant que tu travailles, il sort sa guitare, son piano, ses tambours, sa flûte, son violon ou sa trompette : tu choisis son instrument. Quand tu t'absentes, il part se promener sur la barre des tâches, et dès que tu reviens, il court se cacher et reprend sa place comme si de rien n'était.
>
> Il a ses humeurs : clique trop et il boude, console-le et il te pardonne. Caresse-le, nourris-le, joue avec lui, et votre amitié débloque des gestes et des cadeaux. Attrape-le et lance-le : il rebondit, la tête qui tourne.
>
> Il s'habille selon l'heure et la saison : bonnet de nuit le soir, couverture quand il fait froid (tu peux la lui retirer, il n'aime pas ça), lunettes de soleil l'été. Il s'inquiète quand ta batterie est faible. Si tu veux, écris ta ville et il suivra la vraie météo.
>
> Il ne fait aucun bruit, sauf si tu coches « Avec le son » pour entendre sa musique. Il se cache pendant tes films et tes jeux en plein écran. Pour lui dire au revoir, clique dessus avec le bouton droit de la souris.
>
> C'est gratuit, sans compte et sans publicité. Ta photo ne quitte jamais ton appareil. Tous les personnages sont inventés pour Gribouille.

**Product features**

- Plus de 200 personnages inventés, un atelier d'avatar complet, ou ta propre tête sur une figurine
- Une humeur, un caractère et une amitié qui grandit avec toi
- Se promène quand tu t'absentes et revient en courant
- Câlins, collations, jeux, et un compagnon qu'on peut lancer
- Joue de six instruments pendant que tu travailles, en silence ou avec le son
- S'habille selon l'heure, la saison et, si tu veux, la météo de ta ville
- Réagit à ta batterie et suit ta souris des yeux
- Silencieux au départ, sans voler le clavier, caché pendant le plein écran
- Revient avec Windows seulement si tu dis oui
- N'utilise Internet que si tu lui donnes ta ville

**Short description** : Un petit compagnon dessiné vit sur ta barre des tâches, avec ta tête, celle d'un personnage ou ton avatar.

**Search terms** : compagnon de bureau, barre des tâches, mascotte, figurine, personnage, animal virtuel, photo

## English

**Description**

> A little hand-drawn companion lives on your taskbar, next to the clock.
>
> To choose your companion you need the free website https://dollyml.github.io/Gribouille/ : pick a character, your own photo, or design your avatar from head to toe. Give it a name and a personality, and get its small file. Open it, and it settles in.
>
> It swings its legs, yawns, stretches and follows your mouse with its eyes. It reads, draws and juggles. Now and then, while you work, it picks up its guitar, piano, drums, flute, violin or trumpet: you choose the instrument. When you step away, it goes for a stroll on the taskbar, and as soon as you are back, it runs off and returns to its seat as if nothing had happened.
>
> It has moods: click too much and it sulks, comfort it and it forgives you. Pet it, feed it, play with it, and your friendship unlocks new moves and gifts. Grab it and throw it: it bounces and gets dizzy.
>
> It dresses for the time of day and the season: a nightcap in the evening, a blanket when it is cold (you can pull it off, it won't like that), sunglasses in summer. It worries when your battery is low. If you want, type your city and it will follow the real weather.
>
> It makes no sound, unless you tick "With sound" to hear its music. It hides during your full-screen movies and games. To say goodbye, right-click it.
>
> It is free, with no account and no ads. Your photo never leaves your device. All the characters were made up for Gribouille.

**Product features**

- More than 200 original characters, a full avatar workshop, or your own head on a little figure
- A mood, a personality, and a friendship that grows with you
- Strolls while you are away and runs back when you return
- Hugs, snacks, games, and a companion you can throw
- Plays six instruments while you work, silently or with sound
- Dresses for the time, the season and, if you want, your city's weather
- Reacts to your battery and follows your mouse with its eyes
- Silent by default, never takes the keyboard, hidden during full screen
- Comes back with Windows only if you say yes
- Uses the internet only if you give it your city

**Short description**: A little hand-drawn companion lives on your taskbar, with your face, a character's, or your own avatar.

**Search terms**: desktop companion, taskbar, mascot, desktop pet, character, virtual pet, photo
