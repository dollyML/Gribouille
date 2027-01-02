# Gribouille dans le Microsoft Store

Microsoft signe gratuitement les applications de son Store. Les PC où le Contrôle intelligent des applications refuse le `.exe` acceptent donc Gribouille quand il vient de là.

Tout se fait dans l'application : son atelier crée le compagnon, le change et garde ses tenues. Le site n'est plus qu'une vitrine qui mène au Store.

## Publier, dans l'ordre

1. **Ouvrir un compte** de développeur individuel, gratuit, en partant de https://storedeveloper.microsoft.com.
2. **Réserver le nom** sur https://aka.ms/submitwindowsapp : *New product*, puis *MSIX or PWA*.
3. **Recopier l'identité** : *Product management*, *Product identity*. Les trois valeurs vont dans [`identity.json`](identity.json), et le *Store ID* dans [`web/src/store.ts`](../web/src/store.ts).
4. **Prendre le paquet** `Gribouille.msix` : il est dans les artefacts de la dernière exécution, onglet *Actions* du dépôt. Il n'est pas signé, c'est normal : le Store s'en charge.
5. **Remplir la fiche** avec les textes de [`fiche.md`](fiche.md).
6. **Commencer par un public privé** (*Pricing and availability*, *Audience*, *Private audience*, avec sa propre adresse Microsoft). On installe alors la vraie application, signée, sur son PC avant tout le monde. On pourra la rendre publique ensuite, mais pas l'inverse.
7. **Essayer** l'application sur son PC : créer un compagnon, le changer, le voir grimper.
8. **Ouvrir à tous** : passer l'application en public, attendre qu'elle soit visible, puis mettre `PUBLISHED` à `true` dans `web/src/store.ts`. Le site devient alors la vitrine pour tout le monde. Avant, on la voit avec https://dollyml.github.io/Gribouille/?apercu.

Pour une mise à jour, augmenter `version` dans `identity.json`. Le dernier des quatre nombres doit rester à 0.

## Ce qu'il y a ici

| Fichier | Rôle |
| --- | --- |
| `AppxManifest.xml` | Ce que l'application déclare à Windows : le fichier `.gribouille`, le démarrage (éteint au départ) |
| `identity.json` | Le nom et l'éditeur donnés par Microsoft. Ce sont les vraies valeurs : ne pas les changer |
| `fiche.md` | Les textes de la page du Store, en français et en anglais, et les réponses au questionnaire |
| `empaqueter.ps1` | Fabrique `Gribouille.msix` (sur Windows, avec son SDK) |
| `essai.ps1` | Installe l'application sur un vrai Windows, s'en sert, puis l'enlève |

`npm run store`, dans `web/`, prépare le contenu du paquet : le programme, les pages de l'atelier, les icônes et la mascotte d'accueil dans les deux langues. Il faut avoir lancé `npm run build` avant.

## Quatre choix à connaître

- **L'atelier.** Ce sont les pages du site, rangées dans le paquet et montrées par WebView2, le navigateur que Windows prête aux applications (`companion/src/win/atelier.cpp`). Elles ne viennent pas d'Internet, et la photo ne quitte jamais l'ordinateur. Sur un PC sans WebView2, l'application ouvre le site à la place.
- **`runFullTrust`.** Une application du Store ordinaire vit dans sa fenêtre. Vivre sur la barre des tâches demande un programme Win32 classique, donc cette autorisation, que Microsoft fait justifier dans *Submission options*.
- **`GribouilleReveil.exe`** est une copie du programme. Windows lance celui-là au démarrage, et le programme sait ainsi qu'il doit montrer seulement les compagnons qui ont demandé à revenir.
- **L'étagère.** L'application garde une copie de chaque compagnon venu sur l'ordinateur, pour qu'on puisse le faire revenir (« Jouer », « Avec un copain »). On les supprime un par un au même endroit. À côté, `garde-robe.txt` contient les tenues, une par ligne. Désinstaller l'application efface tout.
