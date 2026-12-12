<p align="center"><img src="app/resources/MultiBroadcast.png" width="120" alt="MultiBroadcast logo"></p>

<h1 align="center">MultiBroadcast</h1>

<p align="center">
Go live on <b>YouTube, TikTok, Instagram</b> (and any RTMP platform) <b>at the same time</b> from your Windows PC.<br>
Passez en direct sur <b>YouTube, TikTok, Instagram</b> (et toute plateforme RTMP) <b>en même temps</b> depuis votre PC Windows.
</p>

<p align="center"><a href="#english">English</a> · <a href="#français">Français</a></p>

> ⚠️ **Version 1.0 – first public version.** Please report problems in [Issues](https://github.com/linviteur/MultiBroadcast/issues).
> **Version 1.0 – première version publique.** Signalez les problèmes dans [Issues](https://github.com/linviteur/MultiBroadcast/issues).

---

## English

### Features
**Going live**
- **Multistreaming:** YouTube, TikTok, Instagram and "custom RTMP" platforms at the same time. Turn each one on or off, with its own status (live, connecting, error), automatic reconnection and a **Reconnect** button.
- **Two layouts at once:** **horizontal 16:9** (YouTube) and **vertical 9:16** (TikTok, Instagram), with the same sources arranged separately.
- Big **Go Live** button with a 3-2-1 countdown, and a confirmation before ending the live.
- **Test mode:** a one-minute run that sends nothing to the platforms, then a report (is your PC fast enough?).
- **Check my PC and connection:** measures your upload speed and recommends resolution, FPS and bitrates.
- **Stream health window:** dropped frames, PC load and network per platform, explained in plain words.
- **GPU encoding** (NVIDIA, AMD, Intel) chosen automatically, x264 as a fallback.
- **Live title and description:** write them once, copy them for each app, or let the app set them on YouTube (optional, see below).

**Production**
- **Scenes** with smooth transitions, plus **templates**: Just chatting, Gaming, Tutorial, Starting soon / Break / Ending (in English or French).
- **Sources:** screen, window, webcam, pictures, text, scrolling banner, color, video file, **timers** (countdown, until a time, live duration, clock).
- **Webcam background blur or removal** (no green screen needed).
- **Edit with the mouse** in both previews: move, resize, crop (Alt + drag).
- **Audio:** microphone with noise reduction, desktop sound, level meters, and **"Lower when I talk"** (music gets quieter while you speak).

**Chat**
- **One chat for YouTube and TikTok** in the app (or in a separate window).
- Show it **on your stream**, **pin a comment** (double-click it), and show **alerts** for follows, gifts, new members and Super Chats.
- Instagram does not allow other apps to read live comments: a button opens Instagram instead.

**Tablet remote and soundboard**
- **Use your Android tablet (or phone) as a control panel** on your home Wi-Fi: go live everywhere (with a pre-live checklist where you paste the new TikTok key), stop all, start/stop each platform, live timer and health per platform, scenes, mixer with level meters, mute, noise reduction, sound pads and the chat (tap to pin). Nothing to install: scan a QR code from **☰ → Tablet remote**.
- **Soundboard:** up to 12 sounds (applause, jingles…) played on every platform at once (**☰ → Soundboard**).

**Other**
- **Hotkeys that work everywhere**, even in a game (go live, record, mute mic, next/previous scene, unpin).
- **Local recording** (MKV or MP4) of either layout or both, in separate files.
- **Export / import your setup** (scenes and settings) to move to another PC.
- **Update notice** when a new version is out (nothing installs by itself).
- **Stream keys and API keys are encrypted** on your PC (Windows DPAPI), with a **built-in guide** to find your keys.
- Interface in **English and French**.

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

### Chat setup
- **YouTube:** in the **Chat** tab, click ⚙ and type your channel name (like `@mychannel`). No login is needed: the app finds your live and reads its public chat.
- **TikTok:** TikTok has no public way to read the chat, so the app uses [Euler Stream](https://www.eulerstream.com), a separate service. Create a free account there, copy your **API key** and paste it in ⚙ with your TikTok name. The free plan has limits.
- Both are **unofficial**: if YouTube or TikTok change their website, the chat may stop working until an update fixes it. Your live itself is not affected.

### Set the YouTube title automatically (optional)
Click **📝 Title**. Copy buttons always work. To let the app change the title on YouTube by itself, you need a free Google "client ID" (about 10 minutes, once): the steps are in the window. Google may show "app not verified" because it is your own private client: click *Continue*. You can remove the access any time in your Google account.

### Tablet remote
1. On the PC: **☰ → Tablet remote**, tick *Allow my tablet…*. If Windows asks, allow **Private networks**.
2. Tablet on the same Wi-Fi: scan the QR code with the camera, it opens in Chrome. Chrome menu → **Add to Home screen**.
3. The link holds a secret code. **New code** in the same window disconnects every tablet. The connection is not encrypted, so use it on your home Wi-Fi only, not on public Wi-Fi.
4. To keep the tablet screen on during a live, set a long screen timeout in Android settings.

### Troubleshooting
- **"The platform refused the stream"**: the key is wrong or expired. Paste a fresh one (Instagram and TikTok change it).
- **Could not connect**: check your internet, the server URL, and that your firewall/antivirus allows MultiBroadcast.
- **Dropped frames / choppy live**: your upload is too slow for all platforms at once. Lower the bitrates in **Settings → Streaming** (the window shows the upload speed you need), or turn one platform off.
- **Encoder error**: in **Settings → Streaming**, choose another encoder (e.g. "x264").
- **Black screen capture**: on laptops with two graphics cards, Windows may need MultiBroadcast set to the same GPU as the screen (Windows Settings → Display → Graphics).
- **Chat not connecting**: check the name in the Chat ⚙ window. For TikTok, "API key refused" means the Euler Stream key is wrong.
- **A hotkey does not work**: another program uses it. Choose another one in **Settings → Hotkeys**.
- **Logs**: ☰ → Open log files folder. Attach the latest file when reporting a problem in [Issues](https://github.com/linviteur/MultiBroadcast/issues).

### Code signing / SmartScreen
The installer is not signed, so Windows SmartScreen warns the first time. Options: keep clicking *Run anyway* (free), use [SignPath Foundation](https://signpath.org) (free for open-source projects), Azure Artifact Signing (about $10/month), or a classic code-signing certificate (about $200–400/year).

### License and credits
MultiBroadcast is free software under the **GNU GPL v2 or later** (see [LICENSE](LICENSE)). It is built on the engine of [OBS Studio](https://obsproject.com) (libobs and its plugins, GPL-2.0-or-later), with FFmpeg, x264 and Qt. Webcam background effects use [obs-backgroundremoval](https://github.com/royshil/obs-backgroundremoval) by Roy Shilkrot (GPL-2.0) with ONNX Runtime. TikTok chat uses the [Euler Stream](https://www.eulerstream.com) service. QR codes are made with [QR Code generator](https://github.com/nayuki/QR-Code-generator) by Project Nayuki (MIT). MultiBroadcast is not affiliated with OBS, YouTube, TikTok, Instagram or Euler Stream.

---

## Français

### Fonctionnalités
**Passer en direct**
- **Multidiffusion :** YouTube, TikTok, Instagram et plateformes « RTMP personnalisé » en même temps. Chaque plateforme s'active séparément, avec son état (en direct, connexion, erreur), une reconnexion automatique et un bouton **Reconnecter**.
- **Deux dispositions à la fois :** **horizontale 16:9** (YouTube) et **verticale 9:16** (TikTok, Instagram), avec les mêmes sources placées séparément.
- Gros bouton **Passer en direct** avec un compte à rebours 3-2-1, et une confirmation avant d'arrêter.
- **Mode test :** une minute d'essai sans rien envoyer aux plateformes, puis un rapport (votre PC suit-il ?).
- **Vérifier mon PC et ma connexion :** mesure votre débit montant et conseille la résolution, les FPS et les débits.
- **Fenêtre santé du direct :** images perdues, charge du PC et réseau par plateforme, expliqués simplement.
- **Encodage par la carte graphique** (NVIDIA, AMD, Intel) choisi automatiquement, x264 en secours.
- **Titre et description du direct :** écrivez-les une fois, copiez-les dans chaque appli, ou laissez l'appli les mettre sur YouTube (facultatif, voir plus bas).

**Réalisation**
- **Scènes** avec transitions douces, et **modèles** : Discussion, Jeu, Tutoriel, Ça commence bientôt / Pause / Fin (en français ou en anglais).
- **Sources :** écran, fenêtre, webcam, images, texte, bandeau défilant, couleur, vidéo, **minuteurs** (compte à rebours, jusqu'à une heure, durée du direct, horloge).
- **Flou ou suppression de l'arrière-plan de la webcam** (sans fond vert).
- **Modification à la souris** dans les deux aperçus : déplacer, redimensionner, rogner (Alt + glisser).
- **Audio :** micro avec réduction du bruit, son du PC, vumètres, et **« Baisser quand je parle »** (la musique baisse quand vous parlez).

**Chat**
- **Un seul chat pour YouTube et TikTok** dans l'appli (ou dans une fenêtre séparée).
- Affichez-le **sur votre direct**, **épinglez un commentaire** (double-clic), et montrez des **alertes** pour les abonnements, cadeaux, nouveaux membres et Super Chats.
- Instagram ne permet pas aux autres applis de lire les commentaires du direct : un bouton ouvre Instagram à la place.

**Télécommande tablette et table de sons**
- **Utilisez votre tablette Android (ou téléphone) comme panneau de contrôle** sur le Wi-Fi de la maison : direct partout (avec une liste de vérification où vous collez la nouvelle clé TikTok), tout arrêter, démarrer/arrêter chaque plateforme, durée et santé du direct par plateforme, scènes, mixage avec vumètres, coupure, réduction du bruit, sons et chat (touchez pour épingler). Rien à installer : scannez un QR code depuis **☰ → Télécommande tablette**.
- **Table de sons :** jusqu'à 12 sons (applaudissements, jingles…) joués sur toutes les plateformes à la fois (**☰ → Table de sons**).

**Autres**
- **Raccourcis clavier qui marchent partout**, même en jeu (direct, enregistrement, micro, scène suivante/précédente, désépingler).
- **Enregistrement local** (MKV ou MP4) d'une disposition ou des deux, en fichiers séparés.
- **Exporter / importer votre configuration** (scènes et réglages) pour changer de PC.
- **Avis de mise à jour** quand une nouvelle version sort (rien ne s'installe tout seul).
- **Clés de stream et clés API chiffrées** sur votre PC (DPAPI Windows), avec un **guide intégré** pour trouver vos clés.
- Interface en **français et anglais**.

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

### Réglage du chat
- **YouTube :** dans l'onglet **Chat**, cliquez sur ⚙ et tapez le nom de votre chaîne (comme `@machaine`). Pas besoin de connexion : l'appli trouve votre direct et lit son chat public.
- **TikTok :** TikTok n'a pas de moyen public de lire le chat, l'appli utilise donc [Euler Stream](https://www.eulerstream.com), un service à part. Créez-y un compte gratuit, copiez votre **clé API** et collez-la dans ⚙ avec votre nom TikTok. L'offre gratuite a des limites.
- Les deux sont **non officiels** : si YouTube ou TikTok changent leur site, le chat peut s'arrêter jusqu'à une mise à jour. Votre direct, lui, n'est pas touché.

### Mettre le titre YouTube automatiquement (facultatif)
Cliquez sur **📝 Titre**. Les boutons Copier marchent toujours. Pour que l'appli change le titre sur YouTube toute seule, il faut un « ID client » Google gratuit (environ 10 minutes, une fois) : les étapes sont dans la fenêtre. Google peut afficher « application non validée » car c'est votre propre client privé : cliquez sur *Continuer*. Vous pouvez retirer l'accès à tout moment dans votre compte Google.

### Télécommande tablette
1. Sur le PC : **☰ → Télécommande tablette**, cochez *Autoriser ma tablette…*. Si Windows le demande, autorisez **Réseaux privés**.
2. Tablette sur le même Wi-Fi : scannez le QR code avec l'appareil photo, il s'ouvre dans Chrome. Menu de Chrome → **Ajouter à l'écran d'accueil**.
3. Le lien contient un code secret. **Nouveau code** dans la même fenêtre déconnecte toutes les tablettes. La connexion n'est pas chiffrée : utilisez-la seulement sur le Wi-Fi de la maison, pas sur un Wi-Fi public.
4. Pour garder l'écran de la tablette allumé pendant un direct, choisissez une longue mise en veille dans les paramètres Android.

### Dépannage
- **« La plateforme a refusé le direct »** : la clé est fausse ou expirée. Collez-en une nouvelle (Instagram et TikTok la changent).
- **Connexion impossible** : vérifiez internet, l'URL du serveur, et que le pare-feu/antivirus autorise MultiBroadcast.
- **Images perdues / direct saccadé** : votre débit montant est trop faible pour toutes les plateformes. Baissez les débits dans **Paramètres → Diffusion** (la fenêtre indique le débit nécessaire), ou désactivez une plateforme.
- **Erreur d'encodeur** : dans **Paramètres → Diffusion**, choisissez un autre encodeur (par ex. « x264 »).
- **Capture d'écran noire** : sur les PC portables à deux cartes graphiques, réglez MultiBroadcast sur la même carte que l'écran (Paramètres Windows → Affichage → Graphiques).
- **Le chat ne se connecte pas** : vérifiez le nom dans la fenêtre ⚙ du Chat. Pour TikTok, « clé API refusée » veut dire que la clé Euler Stream est fausse.
- **Un raccourci ne marche pas** : un autre programme l'utilise. Choisissez-en un autre dans **Paramètres → Raccourcis**.
- **Journaux** : ☰ → Ouvrir le dossier des journaux. Joignez le dernier fichier pour signaler un problème dans [Issues](https://github.com/linviteur/MultiBroadcast/issues).

### Signature du code / SmartScreen
L'installateur n'est pas signé : Windows SmartScreen avertit la première fois. Options : continuer avec *Exécuter quand même* (gratuit), [SignPath Foundation](https://signpath.org) (gratuit pour les projets open source), Azure Artifact Signing (environ 10 $/mois), ou un certificat classique (environ 200–400 $/an).

### Licence et crédits
MultiBroadcast est un logiciel libre sous licence **GNU GPL v2 ou ultérieure** (voir [LICENSE](LICENSE)). Il utilise le moteur d'[OBS Studio](https://obsproject.com) (libobs et ses plugins, GPL-2.0 ou ultérieure), ainsi que FFmpeg, x264 et Qt. Les effets d'arrière-plan de la webcam utilisent [obs-backgroundremoval](https://github.com/royshil/obs-backgroundremoval) de Roy Shilkrot (GPL-2.0) avec ONNX Runtime. Le chat TikTok utilise le service [Euler Stream](https://www.eulerstream.com). Les QR codes sont créés avec [QR Code generator](https://github.com/nayuki/QR-Code-generator) de Project Nayuki (MIT). MultiBroadcast n'est affilié ni à OBS, ni à YouTube, TikTok, Instagram ou Euler Stream.

---

### For developers / Pour les développeurs
The app lives in `app/`. CI (`.github/workflows/build.yml`) downloads OBS Studio's source at the version in `obs-version.txt`, replaces its `frontend` folder with `app/` (`scripts/prepare-obs.ps1`), builds with OBS's CMake preset, then packages with Inno Setup (`installer/`). Push a tag `vX.Y.Z` to publish a release.
