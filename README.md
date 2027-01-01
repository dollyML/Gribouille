# Gribouille

Un petit compagnon personnalisé qui vit sur ta barre de tâches Windows.

Sur le site, on choisit un personnage, sa propre photo, ou on compose son avatar dans l'atelier. On télécharge ensuite un `.exe` : une figurine s'installe à côté de l'horloge, avec ses humeurs, son caractère et ses petites habitudes.

**Le site : https://dollyml.github.io/Gribouille/**

![La page d'accueil de Gribouille](docs/accueil.png)

## Ce que fait le compagnon

![Kiro reçoit une caresse, mange un biscuit puis se fait attraper, filmé sur un vrai Windows](docs/demo.gif)

- **Il vit.** Il balance les jambes, bâille, s'étire, suit la souris des yeux, s'assoit ou se lève, lit, dessine, jongle.
- **Il joue de la musique.** De temps en temps, pendant qu'on travaille, il sort sa guitare, son piano, ses tambours, sa flûte, son violon ou sa trompette. On choisit son instrument dans « Jouer », « Musique ». Ses mains suivent les vraies notes, et on ne l'entend que si on coche « Avec le son ».
- **Il a ses humeurs.** Un clic l'agace, plusieurs le font bouder jusqu'à ce qu'on le console. Une caresse (passer et repasser la souris) le réjouit. Son caractère change sa façon de réagir : timide, énergique, paresseux ou dramatique.
- **Il connaît la barre des tâches.** Après trois minutes sans personne, il part se promener. Au moindre mouvement de souris, il court vers le bord le plus proche et resurgit à sa place.

  ![Kiro se promène sur la barre des tâches, puis revient vite à sa place](docs/promenade.gif)

- **Il s'habille tout seul.** Bonnet de nuit le soir, couverture quand il fait froid (on peut la lui arracher), lunettes de soleil l'été. Si on écrit sa ville dans les réglages, il suit la vraie météo.
- **Il surveille l'ordinateur.** La batterie baisse, il s'inquiète ; on branche le chargeur, il respire.
- **Il devient un ami.** Collations, jeux, câlins : l'amitié grandit et débloque des gestes et des accessoires.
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

Le même programme est aussi une application pour le Microsoft Store, qui la signe gratuitement. Dans ce cas, le site donne seulement la description, dans un petit fichier `.gribouille` que l'application ouvre d'un double-clic. On peut voir cette voie sur [le site avec `?apercu`](https://dollyml.github.io/Gribouille/?apercu), et tout est expliqué dans [`store/`](store/README.md).

Le cerveau (`engine/brain.cpp`) ne dépend pas de Windows : l'heure, la souris, la batterie et la météo lui sont données de l'extérieur, donc les tests simulent des journées entières instantanément.

| Dossier | Contenu |
| --- | --- |
| `engine/` | Le moteur commun : dessin, poses, cerveau, sans aucun appel au système |
| `companion/` | Le programme Windows, en C++20 et Win32, sans bibliothèque externe |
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

`companion/tests/smoke.sh compagnon.exe` lance un vrai compagnon dans Wine et clique dessus ; `smoke_app.sh` fait de même avec l'application et des fichiers `.gribouille`. À chaque pull request, GitHub installe aussi le paquet du Store sur un vrai Windows et s'en sert (`store/essai.ps1`).

## Limites connues

- Le `.exe` n'est pas signé (un certificat est payant) : Windows affiche un avertissement, et les PC où le Contrôle intelligent des applications est activé le refusent. C'est la raison de l'application du Microsoft Store.
- Windows 10 et 11 seulement, en 64 bits.

## Crédits

Tous les personnages sont inventés. Les airs sont anciens et libres de droits, et le son est calculé note par note (`engine/music.cpp`). Police [Shantell Sans](https://shantellsans.com) (SIL Open Font License) et [MediaPipe](https://ai.google.dev/edge/mediapipe) (Apache 2.0). Météo par [Open-Meteo](https://open-meteo.com) (CC BY 4.0), utilisé gratuitement parce que Gribouille n'a ni publicité ni abonnement.
