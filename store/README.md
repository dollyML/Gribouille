# Gribouille dans le Microsoft Store

Microsoft signe gratuitement les applications de son Store. Les PC où le Contrôle intelligent des applications refuse le `.exe` acceptent donc Gribouille quand il vient de là.

On installe l'application une seule fois. Ensuite, le site donne un petit fichier `.gribouille` (la description du personnage, son nom, son caractère), et un double-clic l'ouvre.

## Publier, dans l'ordre

1. **Ouvrir un compte** de développeur individuel, gratuit, en partant de https://storedeveloper.microsoft.com.
2. **Réserver le nom** sur https://aka.ms/submitwindowsapp : *New product*, puis *MSIX or PWA*.
3. **Recopier l'identité** : *Product management*, *Product identity*. Les trois valeurs vont dans [`identity.json`](identity.json), et le *Store ID* dans [`web/src/store.ts`](../web/src/store.ts).
4. **Prendre le paquet** `Gribouille.msix` : il est dans les artefacts de la dernière exécution, onglet *Actions* du dépôt. Il n'est pas signé, c'est normal : le Store s'en charge.
5. **Remplir la fiche** avec les textes de [`fiche.md`](fiche.md).
6. **Commencer par un public privé** (*Pricing and availability*, *Audience*, *Private audience*, avec sa propre adresse Microsoft). On installe alors la vraie application, signée, sur son PC avant tout le monde. On pourra la rendre publique ensuite, mais pas l'inverse.
7. **Essayer** avec les fichiers faits par https://dollyml.github.io/Gribouille/?apercu.
8. **Ouvrir à tous** : passer l'application en public, attendre qu'elle soit visible, puis mettre `PUBLISHED` à `true` dans `web/src/store.ts`. Le site montre alors les deux étapes à tout le monde.

Pour une mise à jour, augmenter `version` dans `identity.json`. Le dernier des quatre nombres doit rester à 0.

## Ce qu'il y a ici

| Fichier | Rôle |
| --- | --- |
| `AppxManifest.xml` | Ce que l'application déclare à Windows : le fichier `.gribouille`, le démarrage (éteint au départ) |
| `identity.json` | Le nom et l'éditeur donnés par Microsoft. Ce sont les vraies valeurs : ne pas les changer |
| `fiche.md` | Les textes de la page du Store, en français et en anglais, et les réponses au questionnaire |
| `empaqueter.ps1` | Fabrique `Gribouille.msix` (sur Windows, avec son SDK) |
| `essai.ps1` | Installe l'application sur un vrai Windows, s'en sert, puis l'enlève |

`npm run store`, dans `web/`, prépare le contenu du paquet : le programme, les icônes et la mascotte d'accueil dans les deux langues.

## Trois choix à connaître

- **`runFullTrust`.** Une application du Store ordinaire vit dans sa fenêtre. Vivre sur la barre des tâches demande un programme Win32 classique, donc cette autorisation, que Microsoft fait justifier dans *Submission options*.
- **`GribouilleReveil.exe`** est une copie du programme. Windows lance celui-là au démarrage, et le programme sait ainsi qu'il doit montrer seulement les compagnons qui ont demandé à revenir.
- **L'étagère.** L'application garde une copie du dernier compagnon ouvert et de ceux qui reviennent avec Windows. Le fichier téléchargé peut donc être effacé. Désinstaller l'application efface les copies.
