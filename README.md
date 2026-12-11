<p align="center"><img src="app/resources/MultiBroadcast.png" width="120" alt="MultiBroadcast logo"></p>

<h1 align="center">MultiBroadcast</h1>

<p align="center">
Go live on <b>YouTube, TikTok, Instagram</b> (and any RTMP platform) <b>at the same time</b> from your Windows PC.<br>
Passez en direct sur <b>YouTube, TikTok, Instagram</b> (et toute plateforme RTMP) <b>en même temps</b> depuis votre PC Windows.
</p>

<p align="center"><a href="#english">English</a> · <a href="#français">Français</a></p>

> ⚠️ **Status: early development (milestones 1–2).** Things will change quickly.
> **État : début de développement (étapes 1–2).** Les choses vont évoluer rapidement.

---

## English

### Features
- **Multistreaming:** YouTube, TikTok, Instagram and "custom RTMP" platforms at the same time. Turn each one on or off separately, with its own status (live, connecting, error), automatic reconnection and a **Reconnect** button.
- **Two layouts at once:** a **horizontal 16:9** layout (YouTube) and a **vertical 9:16** layout (TikTok, Instagram). They use the same sources, but you arrange each layout separately.
- **Scenes:** "Starting soon", "Main", "Break", "Ending" are created for you. Switch with one click (or Ctrl+1…9) with a smooth transition.
- **Sources:** entire screen, one window, webcam, pictures, background picture, text/titles, scrolling banner, color, video file.
- **Edit with the mouse:** click a source in a preview, drag to move, drag a corner to resize, Alt + drag a corner to crop. Arrow keys nudge it.
- **Audio:** microphone (with noise reduction) and desktop audio, each with a level meter, volume and mute (Ctrl+M mutes the mic).
- **GPU encoding** (NVIDIA, AMD, Intel) chosen automatically, with x264 (processor) as a fallback.
- **Local recording** (MKV or MP4) of the 16:9 layout, the 9:16 layout, or both.
- **Stream keys are encrypted** on your PC (Windows DPAPI) and a **built-in guide** explains how to get them.
- Interface in **English and French**.

Coming in the next milestones: upload-speed / PC test with recommended settings, unified chat (YouTube, TikTok, Instagram) with an on-stream overlay, alerts, timers, webcam background blur/removal, automatic update check.

### Install
1. Open the [**Releases**](https://github.com/linviteur/MultiBroadcast/releases) page and download `MultiBroadcast-Setup-x.y.z.exe`.
2. Run it. Windows may show **"Windows protected your PC"**, because the app is not code-signed (signing costs money). Click **More info → Run anyway**.
3. Follow the installer. You get a Start menu entry, an optional desktop shortcut and a normal uninstaller (Settings → Apps).

Requirements: Windows 10 (1809+) or 11, 64-bit, a DirectX 11 graphics card.

### How to get your stream keys
A **stream key** is a secret code that tells a platform "this video is mine". The **server URL** is where the video is sent. Never share your key. In the app, click **☰ → How to get stream keys** for step-by-step help.

| Platform | Where | Notes |
|---|---|---|
| YouTube | [YouTube Studio](https://studio.youtube.com) → Create → Go live → Stream → copy *Stream key* | First time: phone verification and a 24-hour wait. Key can stay the same. |
| TikTok | [TikTok LIVE Center](https://livecenter.tiktok.com) → Stream key | Only for eligible accounts. The key can change for each live. |
| Instagram | [instagram.com](https://www.instagram.com) → + Create → Live video | Professional account. New key for every live; keep the browser tab open. |
| Other | The platform's "streaming software / encoder" settings | Any `rtmp://` or `rtmps://` URL + key. |

### Troubleshooting
- **"The platform refused the stream"**: the key is wrong or expired. Paste a fresh one (Instagram and TikTok change it).
- **Could not connect**: check your internet, the server URL, and that your firewall/antivirus allows MultiBroadcast.
- **Dropped frames / choppy live**: your upload is too slow for all platforms at once. Lower the bitrates in **Settings → Streaming** (the window shows the upload speed you need), or turn one platform off.
- **Encoder error**: in **Settings → Streaming**, choose another encoder (e.g. "x264").
- **Black screen capture**: on laptops with two graphics cards, Windows may need MultiBroadcast set to the same GPU as the screen (Windows Settings → Display → Graphics).
- **Logs**: ☰ → Open log files folder. Attach the latest file when reporting a problem in [Issues](https://github.com/linviteur/MultiBroadcast/issues).

### Code signing / SmartScreen
The installer is not signed, so Windows SmartScreen warns the first time. Options: keep clicking *Run anyway* (free), use [SignPath Foundation](https://signpath.org) (free for open-source projects), Azure Artifact Signing (about $10/month), or a classic code-signing certificate (about $200–400/year).

### License and credits
MultiBroadcast is free software under the **GNU GPL v2 or later** (see [LICENSE](LICENSE)). It is built on the engine of [OBS Studio](https://obsproject.com) (libobs and its plugins, GPL-2.0-or-later), with FFmpeg, x264 and Qt. MultiBroadcast is not affiliated with OBS, YouTube, TikTok or Instagram.

---

## Français

### Fonctionnalités
- **Multidiffusion :** YouTube, TikTok, Instagram et plateformes « RTMP personnalisé » en même temps. Chaque plateforme s'active séparément, avec son propre état (en direct, connexion, erreur), une reconnexion automatique et un bouton **Reconnecter**.
- **Deux dispositions à la fois :** **horizontale 16:9** (YouTube) et **verticale 9:16** (TikTok, Instagram). Elles utilisent les mêmes sources, mais vous organisez chacune séparément.
- **Scènes :** « Ça commence bientôt », « Principal », « Pause », « Fin » sont créées pour vous. Changez en un clic (ou Ctrl+1…9) avec une transition douce.
- **Sources :** écran entier, une fenêtre, webcam, images, image de fond, texte/titres, bandeau défilant, couleur, fichier vidéo.
- **Modification à la souris :** cliquez une source dans un aperçu, glissez pour la déplacer, tirez un coin pour la redimensionner, Alt + tirer un coin pour rogner. Les flèches du clavier l'ajustent.
- **Audio :** micro (avec réduction du bruit) et son du PC, chacun avec vumètre, volume et coupure (Ctrl+M coupe le micro).
- **Encodage par la carte graphique** (NVIDIA, AMD, Intel) choisi automatiquement, avec x264 (processeur) en secours.
- **Enregistrement local** (MKV ou MP4) de la disposition 16:9, 9:16, ou des deux.
- **Clés de stream chiffrées** sur votre PC (DPAPI Windows) et **guide intégré** pour les obtenir.
- Interface en **anglais et français**.

Dans les prochaines étapes : test du débit et du PC avec réglages conseillés, chat unifié (YouTube, TikTok, Instagram) avec affichage sur le direct, alertes, minuteurs, flou/suppression de l'arrière-plan de la webcam, vérification des mises à jour.

### Installation
1. Ouvrez la page [**Releases**](https://github.com/linviteur/MultiBroadcast/releases) et téléchargez `MultiBroadcast-Setup-x.y.z.exe`.
2. Lancez-le. Windows peut afficher **« Windows a protégé votre ordinateur »**, car l'application n'est pas signée (la signature est payante). Cliquez sur **Informations complémentaires → Exécuter quand même**.
3. Suivez l'installation : raccourci dans le menu Démarrer, raccourci sur le bureau (optionnel) et désinstallation normale (Paramètres → Applications).

Configuration : Windows 10 (1809+) ou 11, 64 bits, carte graphique DirectX 11.

### Obtenir vos clés de stream
Une **clé de stream** est un code secret qui dit à la plateforme « cette vidéo est à moi ». L'**URL du serveur** est l'adresse où la vidéo est envoyée. Ne partagez jamais votre clé. Dans l'application : **☰ → Comment obtenir les clés de stream**.

| Plateforme | Où | Remarques |
|---|---|---|
| YouTube | [YouTube Studio](https://studio.youtube.com) → Créer → Passer en direct → Streaming → copier la *Clé de stream* | La 1re fois : vérification par téléphone et 24 h d'attente. La clé peut rester la même. |
| TikTok | [TikTok LIVE Center](https://livecenter.tiktok.com) → Clé de stream | Seulement pour les comptes éligibles. La clé peut changer à chaque direct. |
| Instagram | [instagram.com](https://www.instagram.com) → + Créer → Vidéo en direct | Compte professionnel. Nouvelle clé à chaque direct ; gardez l'onglet ouvert. |
| Autre | Réglages « logiciel de streaming / encodeur » de la plateforme | Toute URL `rtmp://` ou `rtmps://` + clé. |

### Dépannage
- **« La plateforme a refusé le direct »** : la clé est fausse ou expirée. Collez-en une nouvelle (Instagram et TikTok la changent).
- **Connexion impossible** : vérifiez internet, l'URL du serveur, et que le pare-feu/antivirus autorise MultiBroadcast.
- **Images perdues / direct saccadé** : votre débit montant est trop faible pour toutes les plateformes. Baissez les débits dans **Paramètres → Diffusion** (la fenêtre indique le débit nécessaire), ou désactivez une plateforme.
- **Erreur d'encodeur** : dans **Paramètres → Diffusion**, choisissez un autre encodeur (par ex. « x264 »).
- **Capture d'écran noire** : sur les PC portables à deux cartes graphiques, réglez MultiBroadcast sur la même carte que l'écran (Paramètres Windows → Affichage → Graphiques).
- **Journaux** : ☰ → Ouvrir le dossier des journaux. Joignez le dernier fichier pour signaler un problème dans [Issues](https://github.com/linviteur/MultiBroadcast/issues).

### Signature du code / SmartScreen
L'installateur n'est pas signé : Windows SmartScreen avertit la première fois. Options : continuer avec *Exécuter quand même* (gratuit), [SignPath Foundation](https://signpath.org) (gratuit pour les projets open source), Azure Artifact Signing (environ 10 $/mois), ou un certificat classique (environ 200–400 $/an).

### Licence et crédits
MultiBroadcast est un logiciel libre sous licence **GNU GPL v2 ou ultérieure** (voir [LICENSE](LICENSE)). Il utilise le moteur d'[OBS Studio](https://obsproject.com) (libobs et ses plugins, GPL-2.0 ou ultérieure), ainsi que FFmpeg, x264 et Qt. MultiBroadcast n'est affilié ni à OBS, ni à YouTube, TikTok ou Instagram.

---

### For developers / Pour les développeurs
The app lives in `app/`. CI (`.github/workflows/build.yml`) downloads OBS Studio's source at the version in `obs-version.txt`, replaces its `frontend` folder with `app/` (`scripts/prepare-obs.ps1`), builds with OBS's CMake preset, then packages with Inno Setup (`installer/`). Push a tag `vX.Y.Z` to publish a release.
