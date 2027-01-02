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
| Age ratings | Aucune violence, aucun achat, aucun échange entre utilisateurs dans l'application (un cadeau est un fichier que l'utilisateur envoie lui-même, par ses propres moyens, avec un petit mot choisi parmi dix phrases toutes prêtes), aucune position partagée avec d'autres utilisateurs. L'application peut utiliser Internet, seulement pour la météo d'une ville écrite par l'utilisateur |
| Properties, *Does this product access, collect, or transmit personal information?* | Yes : la ville, si l'utilisateur l'écrit. La page de confidentialité l'explique |
| Store logo 1:1 | `logo-300.png`, à côté du paquet |
| Screenshots | Les huit images de [`captures/fr`](captures/fr) pour le français, et les huit de [`captures/en`](captures/en) pour l'anglais, aussi jointes au paquet. Prises sur un vrai Windows, en 1920 × 1080 |

## Pourquoi `runFullTrust` (Submission options, en anglais, 500 caractères au plus)

> Win32 desktop companion: a transparent always-on-top window that walks on the taskbar and climbs on windows. It reads window positions (never titles), the front program, idle time, battery, CPU and memory use. On request it arranges or closes windows, sorts or finds the user's files, mutes the mic, picks a screen color, or locks the keyboard for 30 s. With consent it follows the beat of PC sound. Nothing is recorded or sent. The UWP sandbox has no such features. Not elevated.

## Notes for certification (en anglais)

> No account is needed. 1) Launch Gribouille from Start: the workshop window opens, and a mascot appears on the taskbar, near the clock. 2) In the workshop choose "A character", pick one, then "Let's go!": the companion replaces the mascot on the taskbar. The workshop is made of local pages shown with WebView2 and works offline. 3) Close the workshop. Launch Gribouille again to change the companion or its clothes. Click the companion: it grumbles. Move the mouse back and forth over it: it is happy. Drag it and let go: it falls back onto the taskbar, or sits on a window if you drop it there. Right-click it for its menu: hug, snacks, games, nap, today's missions, "Your PC", "More" (gift, pet, study timer, friendship, outfits, settings) and "Goodbye" to close it. "Your PC" holds the helpers, and none of them acts without a click: what slows the PC down (the five heaviest apps; "Close" sends the same message as the X, never a forced kill), sleep timer with a one-minute warning, stay awake, window layouts with undo, mic mute, files and tools. Files: drag any file from Explorer onto the companion and it remembers where it is, then drag it out from "Pocket"; drop a picture to read its text or save a lighter copy next to it; tidy Downloads into folders with undo; biggest files, duplicates (the user picks which one to keep, the others go to the recycle bin) and recycle bin after a confirmation. Tools: color picker, 30-second keyboard lock for cleaning (the mouse ends it), time per app (off by default), battery health on a laptop. During a call it lowers the other apps' volume and puts it back afterwards. "Play", "Climb" makes it climb a window that is not maximised, such as Notepad, or else the edge of the screen. After about 15 seconds of music, it asks if it may dance. "More", "Settings", "What they notice" turns off windows, music, app in front and calls, one by one. To see two companions: open the workshop, pick another character and choose "They join"; then right-click one, "With" and the other's name, and pick an activity. They also play together on their own now and then. "More", "Give them" saves a .gribouille file in Downloads; the app never sends it, the user does. Opening such a file shows a gift box: click it, then choose whether the companion stays. When nobody touches the computer for 3 minutes, it strolls along the taskbar, and runs back when the mouse moves. Once the workshop is closed, the app has no main window by design. Starting with Windows is off by default and is only turned on if the user answers "Yes" or ticks the box in Settings. Sound is off by default: "Play", "Music", "With sound, softly" lets you hear the short tunes it plays. Weather is off by default: "More", "Settings", "Follow my city's weather", type a city.

## Français

**Description**

> Un petit compagnon dessiné vit sur ta barre des tâches, à côté de l'horloge. Il grimpe sur tes fenêtres, danse sur ta musique et devient ton ami.
>
> Fais-le dans son atelier : prends un personnage, ta propre photo, ou compose ton avatar de la tête aux pieds. Donne-lui un nom et un caractère, et il arrive tout de suite. Change-le quand tu veux : il n'oublie rien de votre amitié. Ses tenues préférées restent dans sa garde-robe, à remettre d'un clic.
>
> Il vit avec toi. Il escalade tes fenêtres, s'assoit au bord, saute de l'une à l'autre et s'accroche quand tu les déplaces. Mets de la musique : si tu dis oui, il trouve le rythme tout seul et danse. Tu codes, il code ; tu joues, il joue. Un appel arrive ? Il t'avertit, puis il se tait pendant que tu parles. Tu as un examen ? Il étudie avec toi pendant 15, 25 ou 50 minutes, et il te félicite à la fin.
>
> Et il te rend service, seulement quand tu le demandes. Il trouve ce qui ralentit ton PC et ferme l'application de ton choix, met l'ordinateur en veille à l'heure que tu veux, range tes fenêtres côte à côte d'un geste de baguette. Glisse un fichier sur lui : il le garde dans sa poche, et tu le reprends où tu veux. Une image ? Il lit le texte dessus, ou t'en fait une copie plus légère. Il range tes téléchargements par genre, retrouve les plus gros fichiers et les doublons, coupe ton micro, choisit une couleur à l'écran, bloque ton clavier le temps de le nettoyer. Presque tout se défait d'un clic.
>
> Et s'ils étaient deux ? Fais-en venir un autre : ils jouent au ballon, font un concert, se racontent des secrets, se font des blagues. Plus ils passent de temps ensemble, plus ils deviennent amis, et plus ils ont d'idées.
>
> Offre-le ! Gribouille fait un petit fichier que tu envoies toi-même à un ami. Chez lui, une boîte tombe du ciel, et ton compagnon en sort. Chaque cadeau reçu compte, et il y a des surprises à gagner.
>
> Chaque jour, trois petites missions te font gagner des étoiles. Elles ouvrent un album de 24 surprises : des tenues, des tours, et des animaux à adopter. Il y en a douze, du chat au dragon. Chacun grandit avec toi, apprend ses tours, et s'habille comme tu veux.
>
> Il balance les jambes, bâille, s'étire et suit ta souris des yeux. Il regarde son téléphone, se taille les ongles, tricote, fait des bulles : une trentaine de petites habitudes, et chacun a ses préférées. De temps en temps, pendant que tu travailles, il sort sa guitare, son piano, ses tambours, sa flûte, son violon ou sa trompette. Quand tu t'absentes, il part se promener sur la barre des tâches, et dès que tu reviens, il court se cacher et reprend sa place comme si de rien n'était.
>
> Il a ses humeurs : clique trop et il boude, console-le et il te pardonne. Caresse-le, nourris-le, joue avec lui, et votre amitié débloque des gestes et des cadeaux. Attrape-le et lance-le : il rebondit, la tête qui tourne.
>
> Il s'habille selon l'heure et la saison : bonnet de nuit le soir, couverture quand il fait froid (tu peux la lui retirer, il n'aime pas ça), lunettes de soleil l'été. Il s'inquiète quand ta batterie est faible. Si tu veux, écris ta ville et il suivra la vraie météo.
>
> Il ne fait aucun bruit, sauf si tu coches « Avec le son » pour entendre ses instruments. Il se cache pendant tes films et tes jeux en plein écran. Pour lui dire au revoir, clique dessus avec le bouton droit de la souris.
>
> Ce qu'il remarque (où sont tes fenêtres, quelle application est devant, le rythme de ta musique, un appel qui sonne) et ce que tu lui demandes de chercher reste sur ton ordinateur. Rien n'est enregistré ni envoyé, et tu peux tout éteindre dans ses réglages.
>
> C'est gratuit, sans compte et sans publicité. Ta photo ne quitte jamais ton appareil. Tous les personnages sont inventés pour Gribouille.

**Product features**

- Grimpe sur tes fenêtres et s'accroche quand tu les déplaces
- Danse au rythme de ta musique, si tu dis oui
- Fait comme toi : il code, dessine, écrit ou joue en même temps que toi
- T'avertit quand on t'appelle, puis se tait pendant que tu parles
- Deux compagnons jouent ensemble et deviennent amis
- S'offre à un ami, dans une boîte à ouvrir
- Trouve ce qui ralentit ton PC, et ferme l'application de ton choix
- Range tes fenêtres et tes téléchargements, et sait tout remettre comme avant
- Garde tes fichiers dans sa poche, lit le texte d'une image ou l'allège
- Met ton PC en veille à l'heure choisie, coupe ton micro, choisit une couleur
- Étudie avec toi pendant 15, 25 ou 50 minutes
- Trois petites missions par jour et un album de 24 surprises
- Douze animaux à adopter, à faire grandir et à habiller
- Plus de 200 personnages inventés, un atelier d'avatar complet, ou ta propre tête sur une figurine
- Une humeur, un caractère et une amitié qui grandit avec toi
- Câlins, collations, jeux, six instruments de musique, et un compagnon qu'on peut lancer
- S'habille selon l'heure, la saison et, si tu veux, la météo de ta ville
- Silencieux au départ, sans voler le clavier, caché pendant le plein écran
- Revient avec Windows seulement si tu dis oui
- N'utilise Internet que si tu lui donnes ta ville

**Short description** : Un petit compagnon dessiné vit sur ta barre des tâches, avec ta tête, celle d'un personnage ou ton avatar.

**Search terms** : compagnon de bureau, barre des tâches, mascotte, figurine, personnage, animal virtuel, photo

## English

**Description**

> A little hand-drawn companion lives on your taskbar, next to the clock. It climbs your windows, dances to your music and becomes your friend.
>
> Make it in its workshop: pick a character, your own photo, or design your avatar from head to toe. Give it a name and a personality, and it arrives right away. Change it whenever you like: it won't forget anything about your friendship. Its favorite outfits stay in its wardrobe, one click away.
>
> It lives with you. It climbs your windows, sits on the edge, jumps from one to the next and holds on when you move them. Play some music: if you say yes, it finds the beat on its own and dances. You code, it codes; you play, it plays. Someone is calling? It lets you know, then stays quiet while you talk. Got an exam? It studies with you for 15, 25 or 50 minutes, and cheers for you at the end.
>
> It lends a hand too, only when you ask. It finds what slows your PC down and closes the app you choose, puts the computer to sleep when you want, tidies your windows side by side with a wave of its wand. Drag a file onto it: it keeps it in its pocket, and you take it back wherever you like. A picture? It reads the text on it, or makes you a lighter copy. It sorts your downloads by kind, finds your biggest files and the duplicates, mutes your mic, picks a color on your screen, locks your keyboard while you clean it. Almost everything can be undone in one click.
>
> What if there were two? Bring another one along: they play ball, give a concert, whisper secrets, play pranks on each other. The more time they spend together, the better friends they become, and the more ideas they have.
>
> Give it to a friend! Gribouille makes a small file that you send yourself. On their PC, a box falls from the sky and your companion pops out. Every gift received counts, and there are surprises to earn.
>
> Every day, three small missions earn you stars. They open an album of 24 surprises: outfits, tricks, and pets to adopt. There are twelve, from the cat to the dragon. Each one grows up with you, learns its tricks, and wears whatever you like.
>
> It swings its legs, yawns, stretches and follows your mouse with its eyes. It scrolls on its phone, trims its nails, knits, blows bubbles: about thirty little habits, and each companion has its favorites. Now and then, while you work, it picks up its guitar, piano, drums, flute, violin or trumpet. When you step away, it goes for a stroll on the taskbar, and as soon as you are back, it runs off and returns to its seat as if nothing had happened.
>
> It has moods: click too much and it sulks, comfort it and it forgives you. Pet it, feed it, play with it, and your friendship unlocks new moves and gifts. Grab it and throw it: it bounces and gets dizzy.
>
> It dresses for the time of day and the season: a nightcap in the evening, a blanket when it is cold (you can pull it off, it won't like that), sunglasses in summer. It worries when your battery is low. If you want, type your city and it will follow the real weather.
>
> It makes no sound, unless you tick "With sound" to hear its instruments. It hides during your full-screen movies and games. To say goodbye, right-click it.
>
> What it notices (where your windows are, which app is in front, the beat of your music, a call that rings) and what you ask it to find stays on your computer. Nothing is recorded or sent, and you can switch it all off in its settings.
>
> It is free, with no account and no ads. Your photo never leaves your device. All the characters were made up for Gribouille.

**Product features**

- Climbs your windows and holds on when you move them
- Dances to the beat of your music, if you say yes
- Does what you do: it codes, draws, writes or plays along with you
- Lets you know when someone calls, then stays quiet while you talk
- Two companions play together and become friends
- Can be given to a friend, in a box to unwrap
- Finds what slows your PC down, and closes the app you choose
- Tidies your windows and your downloads, and can put it all back
- Keeps your files in its pocket, reads the text in a picture or makes it lighter
- Puts your PC to sleep at the time you choose, mutes your mic, picks a color
- Studies with you for 15, 25 or 50 minutes
- Three small missions a day and an album of 24 surprises
- Twelve pets to adopt, raise and dress up
- More than 200 original characters, a full avatar workshop, or your own head on a little figure
- A mood, a personality, and a friendship that grows with you
- Hugs, snacks, games, six musical instruments, and a companion you can throw
- Dresses for the time, the season and, if you want, your city's weather
- Silent by default, never takes the keyboard, hidden during full screen
- Comes back with Windows only if you say yes
- Uses the internet only if you give it your city

**Short description**: A little hand-drawn companion lives on your taskbar, with your face, a character's, or your own avatar.

**Search terms**: desktop companion, taskbar, mascot, desktop pet, character, virtual pet, photo
