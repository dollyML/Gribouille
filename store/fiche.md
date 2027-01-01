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
| Screenshots | Les huit images de [`captures/fr`](captures/fr) pour le français, et les huit de [`captures/en`](captures/en) pour l'anglais, aussi jointes au paquet. Prises sur un vrai Windows, en 1920 × 1080 |

## Pourquoi `runFullTrust` (Submission options, en anglais, 500 caractères au plus)

<<<<<<< HEAD
> Gribouille is a classic Win32 desktop companion. It draws a small transparent, always-on-top window that sits and walks on the edge of the taskbar, climbs on top of the user's open windows, follows the taskbar and those windows when they move, and hides while a full-screen app is running. It reacts to the mouse position, the time since the last input, the clock, the battery level and the processor load. To climb, it reads where open windows are, never their titles or content. To do what the user does, it reads the name of the program in front. If the user says yes, it follows the beat of the sound the PC is playing (WASAPI loopback, analysed in memory, never recorded). To announce a call, it checks whether a calling app is making a sound and which program is using the microphone; it never opens the microphone itself. Each of these can be turned off in the app, stays on the PC, and is never stored or sent. These Win32 features are not available to an app running in the UWP sandbox. The app does not run elevated, never reads what the user types outside its own bubbles, and only reads the .gribouille files the user opens. It uses the network only if the user types a city in its settings: it then asks the Open-Meteo weather service (HTTPS) for that city's weather about once an hour. This is off by default.
=======
> Win32 desktop companion: a small transparent always-on-top window that walks on the taskbar and climbs on open windows. It reads window positions (never titles or content), the front program's name, mouse position, idle time, battery and CPU load. If the user agrees, it follows the beat of PC sound (never recorded). It sees which app uses the mic, but never opens the mic. All stays on the PC. These Win32 features are not available in the UWP sandbox. Not elevated.
>>>>>>> ancien-compagnon

## Notes for certification (en anglais)

> No account is needed. 1) Launch Gribouille from Start: a mascot appears on the taskbar, near the clock, and offers to open our website. 2) On https://dollyml.github.io/Gribouille/?apercu choose a character, then "Make my companion", then the second button to download a .gribouille file. 3) Open the file: the companion replaces the mascot. Click it: it grumbles. Move the mouse back and forth over it: it is happy. Drag it and let go: it falls back onto the taskbar, or sits on a window if you drop it there. Right-click it for its menu: hug, snacks, games, nap, today's missions, "More" (pet, study timer, friendship, settings) and "Goodbye" to close it. "Play", "Climb" makes it climb a window that is not maximised, such as Notepad, or else the edge of the screen. After about 15 seconds of music, it asks if it may dance. "More", "Settings", "What they notice" turns off windows, music, app in front and calls, one by one. When nobody touches the computer for 3 minutes, it strolls along the taskbar, and runs back when the mouse moves. The app has no main window by design. Starting with Windows is off by default and is only turned on if the user answers "Yes" or ticks the box in Settings. Sound is off by default: "Play", "Music", "With sound, softly" lets you hear the short tunes it plays. Weather is off by default: "More", "Settings", "Follow my city's weather", type a city.

## Français

**Description**

> Un petit compagnon dessiné vit sur ta barre des tâches, à côté de l'horloge. Il grimpe sur tes fenêtres, danse sur ta musique et devient ton ami.
>
> Pour choisir ton compagnon, il te faut le site gratuit https://dollyml.github.io/Gribouille/ : prends un personnage, ta propre photo, ou compose ton avatar de la tête aux pieds. Donne-lui un nom et un caractère, et reçois son petit fichier. Ouvre-le, et il s'installe.
>
> Il vit avec toi. Il grimpe sur tes fenêtres, s'assoit au bord et s'accroche quand tu les déplaces. Mets de la musique : si tu dis oui, il trouve le rythme tout seul et danse. Tu codes, il code ; tu joues, il joue. Un appel arrive ? Il t'avertit, puis il se tait pendant que tu parles. Tu as un examen ? Il étudie avec toi pendant 15, 25 ou 50 minutes, et il te félicite à la fin.
>
> Chaque jour, trois petites missions te font gagner des étoiles. Elles ouvrent un album de 24 surprises : des tenues, des tours, et des animaux à adopter. Il y en a douze, du chat au dragon. Chacun grandit avec toi, apprend ses tours, et s'habille comme tu veux.
>
> Il balance les jambes, bâille, s'étire et suit ta souris des yeux. De temps en temps, pendant que tu travailles, il sort sa guitare, son piano, ses tambours, sa flûte, son violon ou sa trompette. Quand tu t'absentes, il part se promener sur la barre des tâches, et dès que tu reviens, il court se cacher et reprend sa place comme si de rien n'était.
>
> Il a ses humeurs : clique trop et il boude, console-le et il te pardonne. Caresse-le, nourris-le, joue avec lui, et votre amitié débloque des gestes et des cadeaux. Attrape-le et lance-le : il rebondit, la tête qui tourne.
>
> Il s'habille selon l'heure et la saison : bonnet de nuit le soir, couverture quand il fait froid (tu peux la lui retirer, il n'aime pas ça), lunettes de soleil l'été. Il s'inquiète quand ta batterie est faible. Si tu veux, écris ta ville et il suivra la vraie météo.
>
> Il ne fait aucun bruit, sauf si tu coches « Avec le son » pour entendre ses instruments. Il se cache pendant tes films et tes jeux en plein écran. Pour lui dire au revoir, clique dessus avec le bouton droit de la souris.
>
> Ce qu'il remarque (où sont tes fenêtres, quelle application est devant, le rythme de ta musique, un appel qui sonne) reste sur ton ordinateur. Rien n'est enregistré ni envoyé, et tu peux tout éteindre dans ses réglages.
>
> C'est gratuit, sans compte et sans publicité. Ta photo ne quitte jamais ton appareil. Tous les personnages sont inventés pour Gribouille.

**Product features**

- Grimpe sur tes fenêtres et s'accroche quand tu les déplaces
- Danse au rythme de ta musique, si tu dis oui
- Fait comme toi : il code, dessine, écrit ou joue en même temps que toi
- T'avertit quand on t'appelle, puis se tait pendant que tu parles
- Étudie avec toi pendant 15, 25 ou 50 minutes
- Trois petites missions par jour et un album de 24 surprises
- Douze animaux à adopter, à faire grandir et à habiller
- Plus de 200 personnages inventés, un atelier d'avatar complet, ou ta propre tête sur une figurine
- Une humeur, un caractère et une amitié qui grandit avec toi
- Câlins, collations, jeux, six instruments de musique, et un compagnon qu'on peut lancer
- Se promène quand tu t'absentes et revient en courant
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
> To choose your companion you need the free website https://dollyml.github.io/Gribouille/ : pick a character, your own photo, or design your avatar from head to toe. Give it a name and a personality, and get its small file. Open it, and it settles in.
>
> It lives with you. It climbs your windows, sits on the edge and holds on when you move them. Play some music: if you say yes, it finds the beat on its own and dances. You code, it codes; you play, it plays. Someone is calling? It lets you know, then stays quiet while you talk. Got an exam? It studies with you for 15, 25 or 50 minutes, and cheers for you at the end.
>
> Every day, three small missions earn you stars. They open an album of 24 surprises: outfits, tricks, and pets to adopt. There are twelve, from the cat to the dragon. Each one grows up with you, learns its tricks, and wears whatever you like.
>
> It swings its legs, yawns, stretches and follows your mouse with its eyes. Now and then, while you work, it picks up its guitar, piano, drums, flute, violin or trumpet. When you step away, it goes for a stroll on the taskbar, and as soon as you are back, it runs off and returns to its seat as if nothing had happened.
>
> It has moods: click too much and it sulks, comfort it and it forgives you. Pet it, feed it, play with it, and your friendship unlocks new moves and gifts. Grab it and throw it: it bounces and gets dizzy.
>
> It dresses for the time of day and the season: a nightcap in the evening, a blanket when it is cold (you can pull it off, it won't like that), sunglasses in summer. It worries when your battery is low. If you want, type your city and it will follow the real weather.
>
> It makes no sound, unless you tick "With sound" to hear its instruments. It hides during your full-screen movies and games. To say goodbye, right-click it.
>
> What it notices (where your windows are, which app is in front, the beat of your music, a call that rings) stays on your computer. Nothing is recorded or sent, and you can switch it all off in its settings.
>
> It is free, with no account and no ads. Your photo never leaves your device. All the characters were made up for Gribouille.

**Product features**

- Climbs your windows and holds on when you move them
- Dances to the beat of your music, if you say yes
- Does what you do: it codes, draws, writes or plays along with you
- Lets you know when someone calls, then stays quiet while you talk
- Studies with you for 15, 25 or 50 minutes
- Three small missions a day and an album of 24 surprises
- Twelve pets to adopt, raise and dress up
- More than 200 original characters, a full avatar workshop, or your own head on a little figure
- A mood, a personality, and a friendship that grows with you
- Hugs, snacks, games, six musical instruments, and a companion you can throw
- Strolls while you are away and runs back when you return
- Dresses for the time, the season and, if you want, your city's weather
- Silent by default, never takes the keyboard, hidden during full screen
- Comes back with Windows only if you say yes
- Uses the internet only if you give it your city

**Short description**: A little hand-drawn companion lives on your taskbar, with your face, a character's, or your own avatar.

**Search terms**: desktop companion, taskbar, mascot, desktop pet, character, virtual pet, photo
