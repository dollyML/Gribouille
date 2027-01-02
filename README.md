# Gribouille

Un petit compagnon personnalisé qui vit sur ta barre de tâches Windows.

On choisit un personnage, sa propre photo, ou on compose son avatar dans l'atelier, et une figurine s'installe à côté de l'horloge. Elle grimpe sur les fenêtres, danse sur la musique, et devient une amie.

**Le site : https://dollyml.github.io/Gribouille/**

![La page d'accueil de Gribouille](docs/accueil.png)

## Ce que fait le compagnon

![Kiro reçoit une caresse, mange un biscuit puis se fait attraper, filmé sur un vrai Windows](docs/demo.gif)

- **Il vit.** Il balance les jambes, bâille, s'étire, suit la souris des yeux, s'assoit ou se lève, lit, dessine, jongle.
- **Il grimpe sur les fenêtres.** Il monte par un côté ou par l'autre, saute pour attraper celles qui flottent, s'assoit au bord, passe d'une fenêtre à la voisine, s'accroche quand on la déplace, et tombe si on la ferme. On peut aussi l'y poser à la main. Si elles sont toutes agrandies, il escalade le bord de l'écran et redescend en parapluie.

  ![Kiro grimpe sur une fenêtre, s'y assoit et s'accroche quand on la déplace](docs/grimpe.gif)

- **Il danse sur la musique de l'ordinateur.** Il demande d'abord la permission, puis trouve le rythme tout seul, quel que soit le lecteur. Son instrument suit aussi.
- **Il fait comme nous.** On code, il code ; on dessine, il dessine ; on joue, il sort sa manette. Quand un appel arrive, il avertit, puis il se tait.
- **Il rend service, quand on le demande.** « Ton PC » trouve ce qui ralentit l'ordinateur et ferme poliment l'application choisie, programme la mise en veille, empêche l'ordinateur de s'endormir, coupe le micro, et range les fenêtres côte à côte en les faisant glisser.
- **Il garde nos fichiers.** On glisse un fichier sur lui, il le met dans sa poche, et on le reprend ailleurs. Il lit le texte d'une image ou en fait une copie plus légère, range les téléchargements (et sait tout remettre), retrouve les plus gros fichiers et les doublons.
- **Il a des outils.** Une pipette pour les couleurs, un clavier bloqué trente secondes pour le nettoyer, le temps passé par application si on l'allume, la santé de la batterie.
- **Il étudie avec nous** pendant 15, 25 ou 50 minutes, et félicite à la fin.
- **Il a des missions.** Trois par jour, une étoile chacune, et un album de 24 surprises à ouvrir : des tenues, des tours, des animaux.
- **Il adopte un animal.** Il y en a douze, du chat au dragon. Chacun grandit, a son jeu et ses tours, et porte des milliers de looks.
- **Il joue de la musique.** De temps en temps, pendant qu'on travaille, il sort sa guitare, son piano, ses tambours, sa flûte, son violon ou sa trompette. On choisit son instrument dans « Jouer », « Musique ». Ses mains suivent les vraies notes, et on ne l'entend que si on coche « Avec le son ».
- **Il a ses humeurs.** Un clic l'agace, plusieurs le font bouder jusqu'à ce qu'on le console. Une caresse (passer et repasser la souris) le réjouit. Son caractère change sa façon de réagir : timide, énergique, paresseux ou dramatique.
- **Il connaît la barre des tâches.** Après trois minutes sans personne, il part se promener. Au moindre mouvement de souris, il court vers le bord le plus proche et resurgit à sa place.

  ![Kiro se promène sur la barre des tâches, puis revient vite à sa place](docs/promenade.gif)

- **Il s'habille tout seul.** Bonnet de nuit le soir, couverture quand il fait froid (on peut la lui arracher), lunettes de soleil l'été. Si on écrit sa ville dans les réglages, il suit la vraie météo.
- **Il surveille l'ordinateur.** La batterie baisse, il s'inquiète ; on branche le chargeur, il respire.
- **Il devient un ami.** Collations, jeux, câlins : l'amitié grandit et débloque des gestes et des accessoires.
- **Il a une garde-robe.** Ses tenues sont gardées sur l'ordinateur et se remettent d'un clic, dans l'atelier ou dans « Plus », « Ses tenues ».
- **On peut le lancer.** Il rebondit, la tête lui tourne, et il rentre en grommelant.
- Il se cache pendant un film, un jeu ou une présentation en plein écran. Il ne fait aucun bruit, sauf sa musique si on l'a demandé.
- Il demande une fois s'il doit revenir au démarrage de l'ordinateur. Sans réponse, c'est non.

## Comment ça marche

Il n'y a pas de serveur. Le `.exe` est fabriqué dans le navigateur, et la photo ne quitte jamais l'appareil.

1. **Dessiner et penser.** Un seul moteur en C++ (`engine/`) contient le crayon, les vêtements, les poses et le cerveau du compagnon. Il est compilé deux fois : en WebAssembly pour le site, et dans le programme Windows. Ce qu'on voit sur le site est donc exactement ce qu'on reçoit.
2. **Décrire.** Un personnage tient en une ligne de texte, comme `skin=fbdcc4;hair=spiky,3f3566;hat=band,e5243b`. L'atelier ne fait que changer cette ligne.
3. **Découper la tête.** Deux petits modèles MediaPipe tournent en WebAssembly : l'un trouve le visage et les yeux, l'autre suit le contour des cheveux (`web/src/photo/vision.ts`). S'ils ne trouvent rien, on place la tête à la main dans un ovale.
4. **Fabriquer le `.exe`.** Le site télécharge un programme de base identique pour tous, y remplace l'icône, puis colle à la fin la description et la photo découpée, protégées par un CRC32 (`web/src/exe/`).
5. **Vivre.** Au lancement, le programme lit la fin de son propre fichier, puis dessine le compagnon jusqu'à 60 fois par seconde dans une fenêtre transparente (`companion/src/win/`). Assis tranquille, il ralentit pour ménager l'ordinateur.

Le même programme est aussi une application pour le Microsoft Store, qui la signe gratuitement. Dans ce cas, tout se passe dans l'application : elle montre les pages de l'atelier dans sa fenêtre, avec WebView2, et elles lui parlent par messages (`web/src/app.ts`, `companion/src/win/atelier.cpp`). Changer un compagnon déjà assis garde son amitié, ses étoiles et ses animaux. Le site devient alors [une vitrine](https://dollyml.github.io/Gribouille/?apercu), et tout est expliqué dans [`store/`](store/README.md).

Les gros travaux (lire une image, comparer des milliers de fichiers) se font dans un second programme, lancé avec une mémoire limitée et une priorité basse, et qui disparaît dès qu'il a répondu (`companion/src/win/helper.cpp`). Le compagnon, lui, reste sous les 15 Mo.

Le cerveau (`engine/brain.cpp`) ne dépend pas de Windows : l'heure, la souris, les fenêtres, la musique, la batterie et la météo lui sont données de l'extérieur, donc les tests simulent des journées entières instantanément.

### Ce qu'il remarque, et comment

| Il remarque | Comment | Ce qu'il ne fait pas |
| --- | --- | --- |
| Les fenêtres | Leur position et leur ordre, pour calculer les bords visibles où s'asseoir (`core/senses.cpp`) | Il ne lit ni leur titre ni leur contenu |
| La musique | Cent fois par seconde, le son de l'ordinateur devient un seul nombre, « est-ce que ça tape ? ». L'écart qui se répète le plus donne le tempo (`engine/beat.cpp`) | Il n'enregistre rien et n'ouvre jamais le micro |
| L'application de devant | Le nom du programme, comparé à une liste | Il ne regarde pas ce qu'on y fait |
| Les appels | Une application d'appels qui fait du bruit, puis le programme qui se sert du micro (`win/ears.cpp`). Pendant l'appel, il baisse le son des autres | Il ne sait ni qui appelle ni ce qui se dit |

Chacun s'éteint dans « Plus », « Réglages », « Ce qu'il remarque ». Rien n'est envoyé, et il ne garde que le temps par application, sept jours, si on l'active.

| Dossier | Contenu |
| --- | --- |
| `engine/` | Le moteur commun : dessin, poses, cerveau, oreille, animaux, sans aucun appel au système |
| `companion/` | Le programme Windows, en C++20 et Win32. Seule bibliothèque externe : le chargeur de WebView2, pour la fenêtre de l'atelier |
| `web/` | Le site, en TypeScript, sans framework |
| `store/` | Le paquet, les textes et les essais pour le Microsoft Store |
| `.github/workflows/` | Compilation, tests et mise en ligne |

## Lancer le projet

Sous Linux (ou WSL, Ubuntu 24.04), avec Node 22, CMake et ces paquets : `g++-mingw-w64-x86-64-posix clang-18 lld-18 wasi-libc libc++-18-dev-wasm32 libc++abi-18-dev-wasm32 libclang-rt-18-dev-wasm32`.

```bash
cmake -S companion -B build/win -DCMAKE_TOOLCHAIN_FILE=mingw.cmake && cmake --build build/win
cd web
npm install
npm run prepare-assets   # compile le moteur, copie le .exe de base et télécharge les modèles
npm run dev
```

## Tester

```bash
cmake -S companion -B build/tests && cmake --build build/tests && ctest --test-dir build/tests
cd web && npm test && npm run build && npm run e2e
```

`companion/tests/smoke.sh compagnon.exe` lance un vrai compagnon dans Wine et clique dessus ; `smoke_app.sh`, `smoke_outfits.sh`, `smoke_duo.sh`, `smoke_gift.sh`, `smoke_help.sh`, `smoke_files.sh` et `smoke_tools.sh` font de même avec l’application, ses fichiers, sa garde-robe, deux compagnons qui jouent ensemble, un cadeau à déballer, et ses services. À chaque pull request, GitHub installe aussi le paquet du Store sur un vrai Windows, avec une carte son virtuelle, et s'en sert : atelier, garde-robe, menus, deux compagnons ensemble, cadeau, fenêtres à ranger, téléchargements, fenêtre où grimper, musique, météo, promenade (`store/essai.ps1`).

## Limites connues

- Le `.exe` n'est pas signé (un certificat est payant) : Windows affiche un avertissement, et les PC où le Contrôle intelligent des applications est activé le refusent. C'est la raison de l'application du Microsoft Store.
- Windows 10 et 11 seulement, en 64 bits.
- Une fenêtre agrandie, ou collée en haut de l'écran, n'a pas de place où s'asseoir : il escalade alors le bord de l'écran.
- Un appel qui sonne dans un onglet du navigateur ne se remarque qu'une fois décroché, quand le micro s'ouvre.
- Une application absente de la liste est ignorée : il continue simplement sa vie.

## Crédits

Tous les personnages sont inventés. Les airs sont anciens et libres de droits, et le son est calculé note par note (`engine/music.cpp`). Police [Shantell Sans](https://shantellsans.com) (SIL Open Font License) et [MediaPipe](https://ai.google.dev/edge/mediapipe) (Apache 2.0). Météo par [Open-Meteo](https://open-meteo.com) (CC BY 4.0), utilisé gratuitement parce que Gribouille n'a ni publicité ni abonnement.
