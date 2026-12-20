<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/images/title-dark.png">
    <source media="(prefers-color-scheme: light)" srcset="docs/images/title-light.png">
    <img width="55%" alt="DolbySwitch" src="docs/images/title-light.png">
  </picture>
</p>

<p align="center">
  <a href="../../releases/latest"><img alt="Dernière version" src="https://img.shields.io/github/v/release/FireWall-code/DolbySwitch?color=7c3aed"></a>
  <img alt="Windows 11" src="https://img.shields.io/badge/Windows-11%2022H2%2B-0078D4">
  <img alt="C++20" src="https://img.shields.io/badge/C%2B%2B-20-00599C">
  <img alt="Anglais et français" src="https://img.shields.io/badge/langues-EN%20%7C%20FR-06b6d4">
  <a href="LICENSE"><img alt="Licence" src="https://img.shields.io/badge/licence-GPL--3.0-blue"></a>
</p>

<p align="center">
  <a href="README.md">English</a> | <strong>Français</strong>
</p>

---

**Changez de profil Dolby Access en un clic, sans ouvrir Dolby Access.** Choisissez Jeu, Film, Musique, Voix ou une
préférence depuis la zone de notification ou avec un raccourci clavier, ou laissez le mode Auto mettre Jeu quand vous
jouez et Musique le reste du temps.

Marre d'ouvrir Dolby Access, d'aller dans Paramètres et de cliquer sur un profil à chaque fois que vous passez d'un
jeu à un film ou à de la musique ? Dolby ne propose aucun raccourci pour ça. DolbySwitch le fait pour vous, en environ
50 ms.

<p align="center">
  <a href="../../releases/latest"><img alt="Télécharger pour Windows" src="https://img.shields.io/badge/T%C3%A9l%C3%A9charger_pour_Windows-7c3aed?style=for-the-badge"></a>
</p>

<img alt="Le menu de DolbySwitch à côté de Dolby Access, qui affiche le profil choisi par DolbySwitch" src="docs/images/fr/hero.png">

## Fonctionnalités ✨

- 🖱️ **Un clic** : cliquez sur l'icône dans la zone de notification et choisissez un profil
- ⌨️ **Raccourcis clavier globaux** : `Ctrl+Alt+1` à `Ctrl+Alt+7` pour les profils, `Ctrl+Alt+0` pour le mode Auto
- 🎮 **Mode Auto** : Jeu dès qu'un jeu est au premier plan, Musique quand vous arrêtez de jouer
- ⚡ **Instantané** : le son change en environ 50 ms et Dolby Access reste fermé
- 🔄 **Toujours synchronisé avec Dolby Access** : ouvrez-le ensuite, il affiche le profil choisi ; s'il est déjà ouvert, il change sous vos yeux
- 🎨 **Une icône qui montre le profil en cours**, avec un badge **A** quand le mode Auto est actif
- 🪶 **Ultra léger** : un seul exécutable natif C++ d'environ 300 Ko, environ 5 Mo de mémoire, rien à installer
- 🌍 **Français et anglais**, lancement au démarrage de Windows, notifications désactivables

## En images 🖼️

<table>
  <tr>
    <td align="center"><b>Mode Auto</b></td>
    <td align="center"><b>Choix manuel</b></td>
    <td align="center"><b>Dolby Access suit</b></td>
  </tr>
  <tr>
    <td><img alt="Menu avec le mode Auto activé" src="docs/images/fr/menu-auto.png"></td>
    <td><img alt="Menu après avoir choisi Jeu à la main" src="docs/images/fr/menu-manual.png"></td>
    <td><img alt="Dolby Access affiche le profil choisi par DolbySwitch" src="docs/images/dolby-sync.png"></td>
  </tr>
</table>

L'icône indique le profil actif d'un coup d'œil :

<table>
  <tr>
    <td align="center"><img width="40" alt="Jeu" src="docs/images/icons/game.png"><br>Jeu</td>
    <td align="center"><img width="40" alt="Film" src="docs/images/icons/movie.png"><br>Film</td>
    <td align="center"><img width="40" alt="Musique" src="docs/images/icons/music.png"><br>Musique</td>
    <td align="center"><img width="40" alt="Voix" src="docs/images/icons/voice.png"><br>Voix</td>
    <td align="center"><img width="40" alt="Préférence 1" src="docs/images/icons/custom1.png"><br>Préférences 1-3</td>
    <td align="center"><img width="40" alt="Jeu, mode Auto" src="docs/images/icons/game-auto.png"><br>Mode Auto</td>
  </tr>
</table>

## Installation 📥

1. Installez [Dolby Access](https://apps.microsoft.com/detail/9n0866fs04w8) et activez **Dolby Atmos for Headphones**
   (ou pour haut-parleurs intégrés) sur votre sortie audio.
2. Téléchargez `DolbySwitch.exe` depuis la [dernière version](../../releases/latest) et placez-le où vous voulez.
3. Lancez-le. La première fois, DolbySwitch lit vos 7 profils : Dolby Access s'ouvre environ 25 secondes et passe tout
   seul sur chaque profil. N'y touchez pas avant qu'il se referme.

Il n'y a rien d'autre à installer. L'application n'est pas encore signée, donc Windows SmartScreen peut demander une
confirmation au premier lancement (**Informations complémentaires → Exécuter quand même**).

DolbySwitch vit ensuite dans la zone de notification (regardez sous la flèche `^` et glissez l'icône sur la barre des
tâches pour la garder visible). Un clic gauche ou droit ouvre le menu. Cochez **Lancer au démarrage de Windows** pour
l'avoir tous les jours.

## Bon à savoir 💡

<details>
<summary><b>Comment le mode Auto décide</b></summary>

<br>

Le mode Auto n'utilise que deux profils : **Jeu** quand un jeu est au premier plan, **Musique** le reste du temps.
Film, Voix et les Préférences se choisissent uniquement à la main.

L'application au premier plan compte comme un jeu si elle est dans la liste des jeux détectés par la Xbox Game Bar,
installée dans un dossier de bibliothèque de jeux (Steam, Epic, Riot, Xbox, GOG, Ubisoft, EA, Battle.net, Rockstar…),
dans votre propre liste, ou en plein écran sans être un navigateur, un lecteur ou un outil connu. Un jeu quitté il y a
moins d'une minute et toujours ouvert garde le profil Jeu : un rapide Alt+Tab vers Discord ne change pas votre son.

DolbySwitch vérifie toutes les 2 secondes et bascule quand la situation dure depuis 4 secondes. Choisir un profil à la
main désactive le mode Auto ; réactivez-le depuis le menu ou avec `Ctrl+Alt+0`.

</details>

<details>
<summary><b>Raccourcis clavier</b></summary>

<br>

| Raccourci | Profil |
|---|---|
| `Ctrl+Alt+1` | Jeu |
| `Ctrl+Alt+2` | Film |
| `Ctrl+Alt+3` | Musique |
| `Ctrl+Alt+4` | Voix |
| `Ctrl+Alt+5` / `6` / `7` | Préférence 1 / 2 / 3 |
| `Ctrl+Alt+0` | Mode Auto activé / désactivé |

Ils fonctionnent dans toutes les applications. Si une autre application en utilise déjà un, DolbySwitch vous le
signale au démarrage.

</details>

<details>
<summary><b>Fichier de réglages</b></summary>

<br>

`%LOCALAPPDATA%\DolbySwitch\config.ini` est créé au premier lancement. Relancez DolbySwitch après l'avoir modifié.

```ini
[General]
AutoMode=1
Notifications=1
Language=auto        ; auto (langue de Windows), en ou fr
PollMs=2000          ; fréquence des vérifications du mode Auto
StableMs=4000        ; durée pendant laquelle un jeu (ou son absence) doit durer avant de basculer

[Apps]               ; noms de .exe séparés par des virgules
Games=monjeu.exe              ; toujours considéré comme un jeu
NotGames=outilPleinEcran.exe  ; jamais considéré comme un jeu
```

</details>

<details>
<summary><b>Nouveau casque ou égaliseur modifié</b></summary>

<br>

DolbySwitch rejoue ce que Dolby Access a écrit pour chaque sortie audio lors du premier lancement. Quand vous branchez
une sortie qu'il n'a jamais vue, le premier changement passe par Dolby Access et DolbySwitch propose de
**Recalibrer**. Recalibrez aussi après avoir modifié l'égaliseur d'une Préférence dans Dolby Access.

</details>

<details>
<summary><b>Ligne de commande</b></summary>

<br>

```powershell
.\DolbySwitch.exe --detect 15     # affiche ce que voit le mode Auto, chaque seconde
```

```text
[ 1] Jeu          fragpunk.exe             foreground=fragpunk.exe (game) (fullscreen)
[ 2] Musique                               foreground=discord.exe
```

Pratique pour régler les listes `[Apps]`, ou à joindre à un rapport de bug.

</details>

<details>
<summary><b>Comment ça marche</b></summary>

<br>

Dolby Access n'a ni ligne de commande, ni lien, ni API pour changer de profil : ce projet a donc observé ce qu'il fait
quand on clique sur un profil.

1. **Le son.** Dolby Access (son `CapxComponent.dll`) utilise l'API de réglages des effets audio de Windows 11 : il
   active `IAudioSystemEffectsPropertyStore` sur chaque sortie audio avec l'objet de traitement Dolby
   `{45da5c30-2837-4ac4-b1e2-50acc3865974}`, écrit trois valeurs dans son magasin **utilisateur** et les valide, ce qui
   prévient le moteur audio :
   - `{1b4dab55-b1fb-4d8c-8317-f2d4a96efbb8},2` et `,5` : les paramètres de traitement (binaires, propres à chaque sortie),
   - `{e36464a1-2f4b-440b-a776-8b32b26a7f01},1` : le numéro du profil (1 = Jeu … 7 = Préférence 3).

   Ces paramètres viennent du code de Dolby, donc DolbySwitch ne les calcule pas : au premier lancement, Dolby Access
   applique chaque profil une fois et DolbySwitch enregistre les trois valeurs de chaque sortie. Changer de profil
   revient ensuite à les réécrire avec la même API.
2. **Ce qu'affiche Dolby Access.** Au démarrage, Dolby Access restaure le profil enregistré dans ses réglages
   (`settings.dat`, valeur `LocalState\Common\DapProfile`). DolbySwitch la met à jour avec `RegLoadAppKey` pour que
   l'application s'ouvre sur le bon profil, et sélectionne le profil dans sa fenêtre via UI Automation quand elle est
   déjà ouverte.

Rien n'est modifié ni injecté, et aucun droit administrateur n'est nécessaire.

</details>

<details>
<summary><b>Pour les développeurs</b></summary>

<br>

Nécessite Visual Studio 2022 (les Build Tools suffisent) avec la charge de travail **Développement Desktop en C++**.

```powershell
.\build.ps1                  # build Release -> build\Release\DolbySwitch.exe
.\build.ps1 -Config Debug
```

| Fichier | Rôle |
|---|---|
| `src/dolby_store.*` | Magasin des effets audio, fichier de calibration |
| `src/dolby_app.*` | Réglages de Dolby Access, UI Automation, calibration |
| `src/auto_detect.*` | Détection des jeux pour le mode Auto |
| `src/main.cpp` | Icône de la zone de notification, menu, raccourcis, threads |
| `src/tray_icon.*` | Dessine l'icône de chaque profil |
| `src/config.*`, `src/strings.h` | `config.ini`, textes en anglais et en français |

Pousser un tag `v*` compile l'exécutable sur GitHub Actions et publie la version.

</details>

## Questions fréquentes ❓

**Peut-on changer de profil Dolby Access sans ouvrir l'application ?**
Pas avec Dolby Access seul : il faut l'ouvrir, aller dans Paramètres et cliquer sur un profil. DolbySwitch ajoute un
menu dans la zone de notification, des raccourcis clavier et un mode Auto, et change le son sans l'ouvrir.

**Est-ce que ça remplace Dolby Access ?**
Non. Dolby Access et sa licence Dolby Atmos restent nécessaires : DolbySwitch pilote seulement les profils que vous
avez déjà.

**Est-ce compatible avec Dolby Atmos pour haut-parleurs intégrés ou les PC Dolby Audio ?**
Ça fonctionne avec le traitement Dolby Atmos installé par Dolby Access (casques et haut-parleurs intégrés). Les PC
portables dont le Dolby est fourni avec le pilote audio (Dolby Audio / DAX) utilisent un autre système et ne sont pas
encore pris en charge.

**Pourquoi seulement Windows 11 ?**
L'API de réglages des effets audio qu'il utilise est apparue avec Windows 11 22H2.

**Est-ce que ça ralentit mes jeux ?**
Non. Il regarde l'application au premier plan toutes les 2 secondes, ce qui ne coûte presque rien, et utilise environ
5 Mo de mémoire.

**C'est gratuit ?**
Oui. Ce fork est open source sous licence GPL-3.0 ; le code amont reste sous licence MIT (voir [LICENSE-MIT](LICENSE-MIT)).

## Contribuer 🤝

Les rapports de bug, traductions et idées sont les bienvenus : ouvrez une [issue](../../issues). Si un jeu n'est pas
détecté, la sortie de `DolbySwitch.exe --detect` aide beaucoup.

## Avertissement ⚠️

DolbySwitch est un projet indépendant. Il n'est ni affilié à, ni approuvé, ni sponsorisé par Dolby Laboratories.
Dolby, Dolby Atmos et Dolby Access sont des marques de Dolby Laboratories. Aucun code ni ressource de Dolby n'est
inclus. Utilisation à vos propres risques.

## Licence 📜

Ce fork est publié sous [GNU General Public License v3.0](LICENSE). Il est basé sur
[FireWall-code/DolbySwitch](https://github.com/FireWall-code/DolbySwitch), sous licence MIT ; la notice MIT
originale est conservée dans [LICENSE-MIT](LICENSE-MIT).
