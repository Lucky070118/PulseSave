# Guide de publication (GitHub + Ko-fi + Communautés)

Suivez ces étapes dans l'ordre pour mettre **PulseSave** en ligne proprement, sans risque juridique inutile, et avec votre lien de don **Ko-fi**.

---

## Étape 1 — Créer votre page Ko-fi (5 minutes)

1. Rendez-vous sur [ko-fi.com](https://ko-fi.com) et créez un compte avec votre **pseudonyme**.
2. Connectez votre moyen de paiement (**Stripe** est recommandé pour mieux protéger votre nom civil sur les reçus ; évitez PayPal personnel si vous souhaitez garder votre anonymat).
3. Ne créez **aucun contenu payant / réservé aux abonnés** : laissez uniquement les dons libres (« Buy a coffee »).
4. Copiez-collez cette bio neutre sur votre page Ko-fi :

> **Texte prêt à copier-coller (Ko-fi — Bio)**
> ```
> Développeur indépendant passionné de jeux vidéo et d'outils open-source gratuits.
> Tous mes utilitaires sont 100 % gratuits et publiés en open-source sur GitHub.
> Si l'un de mes outils vous a été utile, vous pouvez soutenir mon temps de développement ici — merci beaucoup !
>
> Independent developer building free, open-source gaming utilities.
> All my tools are 100% free with no paywalls. If they helped you out, feel free to support my work here — thank you!
> ```

---

## Étape 2 — Vérifier les liens (déjà configurés pour `oOLuckyOo`)

Vos liens `https://ko-fi.com/oOLuckyOo` et `https://github.com/Lucky070118/PulseSave` sont déjà intégrés et compilés dans :
- `release/PulseSave.exe` et `release/PulseSave-v1.0.0-win.zip`
- `src/MainForm.cs` (`DonationUrl` et `RepoUrl`)
- `.github/FUNDING.yml` et `README.md`

*(Si vous modifiez le code plus tard, relancez simplement **`build.bat`** pour regénérer `release/PulseSave.exe`.)*

---

## Étape 3 — Publier sur GitHub

1. Créez un compte sur [github.com](https://github.com) (si ce n'est pas déjà fait) et créez un nouveau dépôt public nommé **`PulseSave`**.
2. Importez les fichiers de ce dossier dans le dépôt (**ne mettez jamais** de fichier `.dat`, `.bak` ou `KV.bin` — le `.gitignore` est déjà configuré pour les bloquer).
3. Dans l'onglet **Releases** de GitHub -> **Draft a new release** :
   - Tag : `v1.1.0`
   - Titre : `PulseSave v1.1.0 (Switch NRO + Windows EXE — 100 % FR)`
   - Joignez vos deux archives :
     - **`release/PulseSave-v1.1.0-switch.zip`** (contient `switch/PulseSave/PulseSave.nro`)
     - **`release/PulseSave-v1.1.0-win.zip`** (contient `PulseSave.exe`)
   - Publiez la release !
4. Vérifiez que le bouton **♥ Sponsor** apparaît bien en haut du dépôt GitHub (grâce à `.github/FUNDING.yml`).

---

## Étape 4 — Partager l'outil (textes prêts à copier-coller)

### Pour GBAtemp (section Switch / Utilities) ou Nexus Mods

**Titre :**
```
[Release] PulseSave v1.0.0 — Free Open-Source Save Editor for FF13 (Switch / PC)
```

**Corps du message :**
```
Hi everyone,

I built **PulseSave**, a lightweight, 100% free and open-source standalone save editor for `ff13-##.dat` save files (Switch / PC).

### Features
- Direct open & save of `ff13-##.dat` (no external decrypter or legacy wrappers needed)
- Automatic checksum verification & recalculation
- Automatic `.bak` backup before saving
- Edit Gil, Crystarium Stage (1–10), TP (0–5000)
- Edit Character stats (CP, Base HP, Base STR, Base MAG, ATB segments 2–6) for all 6 characters
- Edit Party roster (6 slots), active battle team (3 slots), and Leader
- Edit owned Consumable Items & Components quantities (1–99)
- English / French UI toggle

### Download & Source Code
GitHub Releases & full C# source code (MIT License):
https://github.com/Lucky070118/PulseSave

*(Always back up your save files before editing!)*

This is a free unofficial community tool, not affiliated with Square Enix or Nintendo.
If you find it helpful, there's an optional Ko-fi link on the GitHub page. Feedback and bug reports are welcome!
```

---

## Rappel sécurité & fiscalité
- Ne partagez **jamais** de fichiers de sauvegarde du jeu, d'images/icônes extraites du jeu ou de clés console (`KV.bin`).
- Gardez l'outil **100 % gratuit sans aucune fonctionnalité bloquée**.
- En France, pensez à déclarer vos revenus si les dons deviennent significatifs ou réguliers.
