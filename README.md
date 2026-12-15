# PulseSave v1.1.0

> **Éditeur de sauvegarde moderne, autonome, 100 % en français et open-source pour FF13 (Switch & PC — `ff13-##.dat`) — disponible en Homebrew natif Nintendo Switch (`.nro`, interface graphique 720p) et en application Windows (`.exe`).**

[![Licence: MIT](https://img.shields.io/badge/Licence-MIT-blue.svg)](LICENSE)
[![Ko-fi](https://img.shields.io/badge/Soutenir-Ko--fi-ff5e5b?logo=ko-fi&logoColor=white)](https://ko-fi.com/oOLuckyOo)

---

## Fonctionnalités

* **100 % en français** sur Windows (`.exe`) comme sur Nintendo Switch (`.nro`).
* **Interface moderne sombre** : barre latérale, cartes arrondies, jauges visuelles (Cristarium, PT, ATB), recherche en direct et notifications toast.
* **Homebrew natif Switch (`PulseSave.nro`)** : interface graphique **1280×720 60fps (SDL2)**, support manette + écran tactile, explorateur SD intégré (raccourcis *JKSV* & *Checkpoint*).
* **Ouverture et sauvegarde directes** de `ff13-##.dat` (300 216 octets) avec recalcul automatique du checksum et **copie de secours `.bak`** automatique.
* **Édition complète** :
  * **Général** : Gils (0–999 999 999), Niveau du Cristarium (1–10), Points Tactiques (0–5000) + actions rapides 1-clic.
  * **Personnages** : PC (CP), PV de base, Force, Magie, Segments ATB (2–6) pour Lightning, Snow, Vanille, Sazh, Hope et Fang.
  * **Armes & Amélioration** : changer l'arme équipée parmi les **24 armes françaises** de chaque personnage (Paliers 1, 2 et 3 Ultime ★), modifier le **Niveau (1–100)** et l'**EXP**, **évoluer en 1 clic** au palier supérieur (*Arme Oméga*, *Save the Queen*, *Nirvana*, *Éclipse totale*, *Nue*, *Lance de Kaïn*) ou ajouter des armes dans le sac.
  * **Équipe** : 6 emplacements, 3 combattants actifs et Leader.
  * **Objets & Matériaux** : modifier les quantités (1–99), **ajouter n'importe quel objet de combat** (Élixir, Queue de Phénix, Fortifiant, Éther...) et **ajouter des matériaux & catalyseurs rares** (Trapézoèdre, Matière noire, Réacteur ultracompact, Os robuste, Lingot de platine...) + **Pack Amélioration Ultime x99**.

---

## Installation & Utilisation

### Nintendo Switch (`.nro`)
1. Exportez votre sauvegarde sur votre carte SD via **JKSV** ou **Checkpoint**.
2. Téléchargez **`PulseSave-v1.1.0-switch.zip`** dans **[Releases](../../releases)** et copiez `switch/PulseSave/PulseSave.nro` sur votre carte SD.
3. Lancez **PulseSave** depuis l'Homebrew Menu, sélectionnez `ff13-##.dat` (en vert), effectuez vos modifications et appuyez sur **`-` (Moins)** pour enregistrer.
4. Réinjectez la sauvegarde avec **JKSV** ou **Checkpoint**.

### Windows (`.exe`)
1. Faites une copie de votre fichier `ff13-##.dat`.
2. Téléchargez **`PulseSave-v1.1.0-win.zip`** dans **[Releases](../../releases)** et lancez `PulseSave.exe`.

---

## Compiler depuis les sources

* **Windows** : lancez `build.bat` (utilise le compilateur C# natif de Windows `.NET Framework 4.x`).
* **Nintendo Switch** : lancez `build_switch.bat` (requiert `devkitPro` + `devkitA64` + `libnx` + `switch-sdl2` + `switch-sdl2_ttf`).

---

## Soutenir le projet

PulseSave est **100 % gratuit et open-source**, sans aucune fonctionnalité payante.  
Si cet outil vous a été utile, vous pouvez soutenir le développement volontairement sur Ko-fi :

👉 **[Soutenir oOLuckyOo sur Ko-fi](https://ko-fi.com/oOLuckyOo)**

---

## Crédits & Mentions légales

* Documentation du format communautaire : **Jappi88**, **Shademp**, **Bucanero**.
* **Mentions légales** : PulseSave est un outil communautaire non officiel et gratuit publié sous licence [MIT](LICENSE). Il n'est **ni affilié, ni approuvé par Square Enix ou Nintendo**. Aucun fichier du jeu, illustration protégée, sauvegarde ou clé console n'est inclus.
