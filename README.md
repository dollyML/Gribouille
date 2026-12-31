# Gribouille

Un petit compagnon personnalisé qui vit sur ta barre de tâches Windows.

Sur le site, on choisit un personnage ou sa propre photo. On télécharge ensuite un `.exe` : une figurine s'assoit à côté de l'horloge, cligne des yeux, fait la sieste et râle quand on clique dessus.

**Le site : https://dollyml.github.io/Gribouille/**

![La page d'accueil de Gribouille](docs/accueil.png)

## Ce que fait le compagnon

![Kiro salue, râle, reçoit une caresse et dit au revoir, filmé sur un vrai Windows](docs/demo.gif)

- Il surgit de derrière la barre des tâches et salue.
- Un clic l'énerve. Trois clics rapides et il boude, les bras croisés.
- Passer et repasser la souris dessus, sans cliquer, est une caresse : il se dandine et des cœurs montent.
- Après 5 minutes sans qu'on le touche, il dort 30 secondes.
- On peut le glisser le long de la barre ; il se souvient de sa place.
- Il se cache pendant un film, un jeu ou une présentation en plein écran.
- Il demande une fois s'il doit revenir au démarrage de l'ordinateur. Sans réponse, c'est non.
- Clic droit, puis « Au revoir » : il tombe en arrière et disparaît.

## Comment ça marche

Il n'y a pas de serveur. Le `.exe` est fabriqué dans le navigateur, et la photo ne quitte jamais l'appareil.

1. **Dessiner.** Une figurine est une fonction TypeScript qui trace des formes au crayon sur un canvas. Chaque animation est une fonction du temps vers une pose (`web/src/draw/pose.ts`).
2. **Découper la tête.** Deux petits modèles MediaPipe tournent en WebAssembly : l'un trouve le visage et les yeux, l'autre suit le contour des cheveux (`web/src/photo/vision.ts`). S'ils ne trouvent rien, on place la tête à la main dans un ovale.
3. **Fabriquer le `.exe`.** Le site télécharge un programme de base identique pour tous, y remplace l'icône, puis colle à la fin les planches d'animation et une description, protégées par un CRC32 (`web/src/exe/`).
4. **S'asseoir.** Au lancement, le programme C++ lit la fin de son propre fichier, décode les images et les affiche dans une fenêtre transparente (`companion/src/win/`).

Le même programme est aussi une application pour le Microsoft Store, qui la signe gratuitement. Dans ce cas, le site donne seulement les données, dans un petit fichier `.gribouille` que l'application ouvre d'un double-clic. Cette voie est prête mais pas encore publiée : on peut la voir sur [le site avec `?apercu`](https://dollyml.github.io/Gribouille/?apercu), et tout est expliqué dans [`store/`](store/README.md).

L'humeur du compagnon (`companion/src/core/behavior.cpp`) ne dépend pas de Windows : l'heure lui est donnée de l'extérieur, donc les tests simulent cinq minutes d'attente instantanément.

| Dossier | Contenu |
| --- | --- |
| `companion/` | Le programme Windows, en C++20 et Win32, sans bibliothèque externe |
| `web/` | Le site, en TypeScript, sans framework |
| `store/` | Le paquet, les textes et les essais pour le Microsoft Store |
| `.github/workflows/` | Compilation, tests et mise en ligne |

## Lancer le projet

Sous Linux (ou WSL), avec Node 22, CMake et `g++-mingw-w64-x86-64-posix` :

```bash
cmake -S companion -B build/win -DCMAKE_TOOLCHAIN_FILE=mingw.cmake && cmake --build build/win
cd web
npm install
npm run prepare-assets   # copie le .exe de base et télécharge les modèles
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

Tous les personnages sont inventés. Police [Shantell Sans](https://shantellsans.com) (SIL Open Font License) et [MediaPipe](https://ai.google.dev/edge/mediapipe) (Apache 2.0).
