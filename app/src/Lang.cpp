// SPDX-License-Identifier: GPL-2.0-or-later
#include "Lang.hpp"

#include <QHash>

namespace {

struct Entry {
	const char *key;
	const char *en;
	const char *fr;
};

// clang-format off
const Entry kStrings[] = {
	// Milestone 8: tablet remote and soundboard
	{"mb.remote.title", "Tablet remote", "Télécommande tablette"},
	{"mb.remote.intro", "Use your tablet or phone as a control panel during your lives: mixer, sounds, scenes, going live per platform, and the chat. It works on your home Wi-Fi only.", "Utilisez votre tablette ou votre téléphone comme panneau de contrôle pendant vos directs : mixage, sons, scènes, direct par plateforme et chat. Cela marche seulement sur le Wi-Fi de la maison."},
	{"mb.remote.enable", "Allow my tablet to control MultiBroadcast", "Autoriser ma tablette à contrôler MultiBroadcast"},
	{"mb.remote.steps", "1. Connect the tablet to the same Wi-Fi as this PC.\n2. Open the camera on the tablet and scan the QR code (or type the address in Chrome).\n3. In Chrome's menu, choose \"Add to Home screen\" to open it like an app next time.\nThe first time, Windows may ask whether MultiBroadcast can use the network: allow \"Private networks\".", "1. Connectez la tablette au même Wi-Fi que ce PC.\n2. Ouvrez l'appareil photo de la tablette et scannez le QR code (ou tapez l'adresse dans Chrome).\n3. Dans le menu de Chrome, choisissez « Ajouter à l'écran d'accueil » pour l'ouvrir comme une appli la prochaine fois.\nLa première fois, Windows peut demander si MultiBroadcast peut utiliser le réseau : autorisez « Réseaux privés »."},
	{"mb.remote.address", "Address: %1", "Adresse : %1"},
	{"mb.remote.copy", "Copy the link", "Copier le lien"},
	{"mb.remote.newcode", "New code", "Nouveau code"},
	{"mb.remote.newcode.confirm", "Make a new code? Tablets connected now are disconnected and must scan the new QR code.", "Créer un nouveau code ? Les tablettes connectées sont déconnectées et devront scanner le nouveau QR code."},
	{"mb.remote.clients", "Tablets connected: %1", "Tablettes connectées : %1"},
	{"mb.remote.off", "Turned off.", "Désactivée."},
	{"mb.remote.nonet", "This PC is not connected to a network.", "Ce PC n'est connecté à aucun réseau."},
	{"mb.remote.err.listen", "Could not start: %1. Another program may use port 4466.", "Démarrage impossible : %1. Un autre programme utilise peut-être le port 4466."},
	{"mb.remote.err.unknown", "This platform no longer exists.", "Cette plateforme n'existe plus."},
	{"mb.remote.err.key", "The key was not saved.", "La clé n'a pas été enregistrée."},
	{"mb.sb.title", "Soundboard", "Table de sons"},
	{"mb.sb.help", "Choose up to 12 short sounds. Play them from your tablet (Sounds tab) or with the ▶ buttons here. Everyone on every platform hears them, and so do you.", "Choisissez jusqu'à 12 sons courts. Jouez-les depuis votre tablette (onglet Sons) ou avec les boutons ▶ ici. Tout le monde les entend sur toutes les plateformes, et vous aussi."},
	{"mb.sb.name", "Name", "Nom"},
	{"mb.sb.name.ph", "e.g. Applause", "ex. Applaudissements"},
	{"mb.sb.file", "Sound file", "Fichier son"},
	{"mb.sb.volume", "Volume", "Volume"},
	{"mb.sb.test", "Play", "Écouter"},
	{"mb.sb.filter", "Sounds", "Sons"},
	{"mb.browse", "Browse…", "Parcourir…"},
	// Milestone 7: live details, hotkeys, templates, updates
	{"mb.live.short", "Title", "Titre"},
	{"mb.live.title", "Live title and description", "Titre et description du direct"},
	{"mb.live.intro", "Write the title and description of your live once here. Copy them into each app, or let MultiBroadcast set them on YouTube for you.", "Écrivez une fois ici le titre et la description de votre direct. Copiez-les dans chaque appli, ou laissez MultiBroadcast les mettre sur YouTube pour vous."},
	{"mb.live.field.title", "Title", "Titre"},
	{"mb.live.field.desc", "Description", "Description"},
	{"mb.live.copytitle", "Copy title", "Copier le titre"},
	{"mb.live.copydesc", "Copy description", "Copier la description"},
	{"mb.live.studio", "Open YouTube Studio", "Ouvrir YouTube Studio"},
	{"mb.live.others", "TikTok and Instagram do not let other apps set the title: paste it in their app before you go live.", "TikTok et Instagram ne laissent pas les autres applis changer le titre : collez-le dans leur appli avant de passer en direct."},
	{"mb.live.auto.group", "Set it on YouTube automatically (optional)", "Le mettre sur YouTube automatiquement (facultatif)"},
	{"mb.live.state.on", "Your YouTube account is connected.", "Votre compte YouTube est connecté."},
	{"mb.live.state.off", "Not connected. This needs a free Google \"client ID\" (steps below, about 10 minutes, only once).", "Non connecté. Il faut un « ID client » Google gratuit (étapes ci-dessous, environ 10 minutes, une seule fois)."},
	{"mb.live.connect", "Connect YouTube account", "Connecter le compte YouTube"},
	{"mb.live.disconnect", "Disconnect", "Déconnecter"},
	{"mb.live.apply", "Set it on YouTube now", "Le mettre sur YouTube maintenant"},
	{"mb.live.autoapply", "Set it by itself each time I go live", "Le mettre tout seul à chaque passage en direct"},
	{"mb.live.client.group", "Google client ID", "ID client Google"},
	{"mb.live.client.help", "1. Open <a href=\"https://console.cloud.google.com/projectcreate\">Google Cloud</a> and create a project (any name).<br>2. Turn on <a href=\"https://console.cloud.google.com/apis/library/youtube.googleapis.com\">YouTube Data API v3</a>.<br>3. In <a href=\"https://console.cloud.google.com/auth/overview\">Google Auth Platform</a>, set it up as \"External\" and add your own Google address as a test user.<br>4. In <a href=\"https://console.cloud.google.com/auth/clients\">Clients</a>, create a client of type \"Desktop app\".<br>5. Copy its Client ID and Client secret here, then click Connect.", "1. Ouvrez <a href=\"https://console.cloud.google.com/projectcreate\">Google Cloud</a> et créez un projet (n'importe quel nom).<br>2. Activez <a href=\"https://console.cloud.google.com/apis/library/youtube.googleapis.com\">YouTube Data API v3</a>.<br>3. Dans <a href=\"https://console.cloud.google.com/auth/overview\">Google Auth Platform</a>, choisissez « Externe » et ajoutez votre propre adresse Google comme utilisateur test.<br>4. Dans <a href=\"https://console.cloud.google.com/auth/clients\">Clients</a>, créez un client de type « Application de bureau ».<br>5. Copiez son ID client et son code secret ici, puis cliquez sur Connecter."},
	{"mb.live.client.id", "Client ID", "ID client"},
	{"mb.live.client.secret", "Client secret", "Code secret du client"},
	{"mb.yt.err.noclient", "Paste your Google client ID first.", "Collez d'abord votre ID client Google."},
	{"mb.yt.err.denied", "Access was not allowed.", "L'accès n'a pas été autorisé."},
	{"mb.yt.err.notconnected", "Your YouTube account is not connected.", "Votre compte YouTube n'est pas connecté."},
	{"mb.yt.err.nolive", "No live found on your channel. Go live first (or plan one in YouTube Studio).", "Aucun direct trouvé sur votre chaîne. Passez d'abord en direct (ou planifiez-en un dans YouTube Studio)."},
	{"mb.yt.err.notitle", "Write a title first.", "Écrivez d'abord un titre."},
	{"mb.yt.connected", "Connected.", "Connecté."},
	{"mb.yt.applied", "Title and description updated.", "Titre et description mis à jour."},
	{"mb.yt.waiting", "Finish in your browser…", "Terminez dans votre navigateur…"},
	{"mb.yt.applying", "Sending to YouTube…", "Envoi à YouTube…"},
	{"mb.yt.browser.ok", "Done! You can close this tab and go back to MultiBroadcast.", "C'est fait ! Vous pouvez fermer cet onglet et revenir à MultiBroadcast."},
	{"mb.yt.browser.fail", "Access was not allowed. You can close this tab.", "L'accès n'a pas été autorisé. Vous pouvez fermer cet onglet."},
	{"mb.hotkey.tab", "Hotkeys", "Raccourcis"},
	{"mb.hotkey.help", "These keys work everywhere, even while you play a game. Click a box and press the keys you want (for example Ctrl+Alt+L).", "Ces touches marchent partout, même pendant un jeu. Cliquez dans une case et appuyez sur les touches voulues (par exemple Ctrl+Alt+L)."},
	{"mb.hotkey.clear", "Clear", "Effacer"},
	{"mb.hotkey.taken", "These hotkeys are already used by another program, choose others: %1", "Ces raccourcis sont déjà utilisés par un autre programme, choisissez-en d'autres : %1"},
	{"mb.hotkey.golive", "Go live / end live", "Passer en direct / arrêter"},
	{"mb.hotkey.record", "Start / stop recording", "Démarrer / arrêter l'enregistrement"},
	{"mb.hotkey.mute", "Mute / unmute microphone", "Couper / remettre le micro"},
	{"mb.hotkey.nextscene", "Next scene", "Scène suivante"},
	{"mb.hotkey.prevscene", "Previous scene", "Scène précédente"},
	{"mb.hotkey.unpin", "Unpin the comment", "Désépingler le commentaire"},
	{"mb.hotkey.muted", "Microphone muted", "Micro coupé"},
	{"mb.hotkey.unmuted", "Microphone on", "Micro activé"},
	{"mb.scene.empty", "Empty scene…", "Scène vide…"},
	{"mb.tpl.menu", "From a template", "À partir d'un modèle"},
	{"mb.tpl.chatting", "Just chatting (webcam full screen + chat)", "Discussion (webcam plein écran + chat)"},
	{"mb.tpl.gaming", "Gaming (screen + webcam + chat)", "Jeu (écran + webcam + chat)"},
	{"mb.tpl.tutorial", "Tutorial (screen + webcam)", "Tutoriel (écran + webcam)"},
	{"mb.tpl.pack", "Starting soon, Break and Ending", "Ça commence bientôt, Pause et Fin"},
	{"mb.tpl.scene.chatting", "Just chatting", "Discussion"},
	{"mb.tpl.scene.gaming", "Gaming", "Jeu"},
	{"mb.tpl.scene.tutorial", "Tutorial", "Tutoriel"},
	{"mb.tpl.choosecam", "Choose your webcam in the next window.", "Choisissez votre webcam dans la fenêtre suivante."},
	{"mb.update.setting", "Tell me when a new version is out", "Me prévenir quand une nouvelle version sort"},
	{"mb.update.available", "Version %1 is available", "La version %1 est disponible"},
	{"mb.update.title", "New version", "Nouvelle version"},
	{"mb.update.text", "MultiBroadcast %1 is available. Open the download page? (Download the Setup file and run it: your settings are kept.)", "MultiBroadcast %1 est disponible. Ouvrir la page de téléchargement ? (Téléchargez le fichier Setup et lancez-le : vos réglages sont gardés.)"},
	{"mb.update.checknow", "Check for updates", "Vérifier les mises à jour"},
	// Milestone 6: chat
	{"mb.chat", "Chat", "Chat"},
	{"mb.chat.window", "Chat window", "Fenêtre du chat"},
	{"mb.chat.connect", "Connect chat", "Connecter le chat"},
	{"mb.chat.disconnect", "Disconnect chat", "Déconnecter le chat"},
	{"mb.chat.settings", "Chat settings", "Réglages du chat"},
	{"mb.chat.testmsgs", "Show test messages", "Afficher des messages de test"},
	{"mb.chat.clear", "Clear the list", "Vider la liste"},
	{"mb.chat.popout", "Open in a separate window", "Ouvrir dans une fenêtre séparée"},
	{"mb.chat.pin", "Pin on stream", "Épingler à l'écran"},
	{"mb.chat.unpin", "Unpin", "Désépingler"},
	{"mb.chat.copy", "Copy", "Copier"},
	{"mb.chat.pin.tip", "Double-click a message to pin it on your stream.", "Double-cliquez sur un message pour l'épingler sur votre direct."},
	{"mb.chat.hint", "Double-click a message to pin it. Add \"Chat on stream\", \"Pinned comment\" or \"Alerts\" sources to show them to viewers.", "Double-cliquez sur un message pour l'épingler. Ajoutez les sources « Chat à l'écran », « Commentaire épinglé » ou « Alertes » pour les montrer aux spectateurs."},
	{"mb.chat.instagram", "Instagram comments: open Instagram", "Commentaires Instagram : ouvrir Instagram"},
	{"mb.chat.instagram.tip", "Instagram does not let other apps read live comments. Read them in the Instagram app or website.", "Instagram ne permet pas aux autres applis de lire les commentaires du direct. Lisez-les dans l'appli ou sur le site Instagram."},
	{"mb.chat.st.notsetup", "not set up (click ⚙)", "non configuré (cliquez sur ⚙)"},
	{"mb.chat.st.off", "not connected", "non connecté"},
	{"mb.chat.st.connecting", "connecting…", "connexion…"},
	{"mb.chat.st.connected", "connected", "connecté"},
	{"mb.chat.st.notlive", "waiting for your live to start…", "en attente du début de votre direct…"},
	{"mb.chat.st.nochat", "live found, waiting for its chat…", "direct trouvé, en attente de son chat…"},
	{"mb.chat.st.ended", "live ended, watching for the next one…", "direct terminé, en attente du suivant…"},
	{"mb.chat.st.neterror", "network problem (%1), trying again…", "problème réseau (%1), nouvel essai…"},
	{"mb.chat.st.badkey", "Euler Stream refused the API key. Check it in ⚙.", "Euler Stream a refusé la clé API. Vérifiez-la dans ⚙."},
	{"mb.chat.st.toomany", "too many connections for your Euler Stream plan, trying again in a minute…", "trop de connexions pour votre offre Euler Stream, nouvel essai dans une minute…"},
	{"mb.chat.st.lost", "connection lost (%1), trying again…", "connexion perdue (%1), nouvel essai…"},
	{"mb.chat.gift", "sent %1 x%2", "a envoyé %1 x%2"},
	{"mb.chat.follow", "followed you", "vous suit"},
	{"mb.chat.share", "shared your live", "a partagé votre direct"},
	{"mb.chat.subscribed", "subscribed", "s'est abonné"},
	{"mb.chat.test.1", "Hello from YouTube!", "Salut depuis YouTube !"},
	{"mb.chat.test.2", "Hi from TikTok", "Coucou depuis TikTok"},
	{"mb.chat.test.3", "Great stream!", "Super live !"},
	{"mb.chat.yt.channel", "Your channel", "Votre chaîne"},
	{"mb.chat.yt.help", "Type your channel name (like @mychannel) or paste its link. The app finds your live by itself and reads its public chat. No login is needed.", "Tapez le nom de votre chaîne (comme @machaine) ou collez son lien. L'appli trouve votre direct toute seule et lit son chat public. Aucune connexion n'est nécessaire."},
	{"mb.chat.tt.user", "Your TikTok name", "Votre nom TikTok"},
	{"mb.chat.tt.key", "Euler Stream API key", "Clé API Euler Stream"},
	{"mb.chat.tt.help", "TikTok has no public chat access. The app uses Euler Stream, a separate service. Create a free account at <a href=\"https://www.eulerstream.com\">eulerstream.com</a>, copy your API key from its dashboard and paste it here. It is stored encrypted on this PC.", "TikTok ne donne pas accès à son chat. L'appli utilise Euler Stream, un service à part. Créez un compte gratuit sur <a href=\"https://www.eulerstream.com\">eulerstream.com</a>, copiez votre clé API depuis son tableau de bord et collez-la ici. Elle est enregistrée chiffrée sur ce PC."},
	{"mb.chat.onstream", "On your stream", "Sur votre direct"},
	{"mb.chat.onstream.help", "Alerts appear in \"Alerts\" sources for 6 seconds each.", "Les alertes s'affichent dans les sources « Alertes », 6 secondes chacune."},
	{"mb.chat.lines", "Chat lines shown", "Lignes de chat affichées"},
	{"mb.chat.alerts", "Show alerts for", "Afficher une alerte pour"},
	{"mb.chat.alert.follow", "New followers (TikTok)", "Nouveaux abonnés (TikTok)"},
	{"mb.chat.alert.gift", "Gifts (TikTok)", "Cadeaux (TikTok)"},
	{"mb.chat.alert.member", "Members and Super Chats (YouTube)", "Membres et Super Chats (YouTube)"},
	{"mb.chat.alert.share", "Shares (TikTok)", "Partages (TikTok)"},
	{"mb.chat.auto", "Connect the chat by itself when I go live", "Connecter le chat tout seul quand je passe en direct"},
	{"mb.alert.follow", "%1 followed you!", "%1 vous suit !"},
	{"mb.alert.gift", "%1 sent %2 x%3!", "%1 a envoyé %2 x%3 !"},
	{"mb.alert.member", "Welcome %1, new member!", "Bienvenue %1, nouveau membre !"},
	{"mb.alert.paid", "%1 sent %2. Thank you!", "%1 a envoyé %2. Merci !"},
	{"mb.alert.share", "%1 shared the live!", "%1 a partagé le direct !"},
	{"mb.source.chat", "Chat on stream", "Chat à l'écran"},
	{"mb.source.pinned", "Pinned comment", "Commentaire épinglé"},
	{"mb.source.alerts", "Alerts", "Alertes"},
	// Milestone 5: ducking, timers, webcam background
	{"mb.audio.duck", "Lower when I talk", "Baisser quand je parle"},
	{"mb.audio.duck.tip", "Music and game sound get quieter automatically while your microphone hears you, then come back.", "La musique et le son du jeu baissent automatiquement quand votre micro vous entend, puis remontent."},
	{"mb.set.duckdb", "Lower desktop sound by", "Baisser le son du PC de"},
	{"mb.source.timer", "Timer", "Minuteur"},
	{"mb.timer.title", "Timer settings", "Réglages du minuteur"},
	{"mb.timer.mode", "Shows", "Affiche"},
	{"mb.timer.mode.countdown", "A countdown (e.g. 5 minutes)", "Un compte à rebours (ex. 5 minutes)"},
	{"mb.timer.mode.until", "Time left until an hour (e.g. 20:00)", "Le temps restant jusqu'à une heure (ex. 20:00)"},
	{"mb.timer.mode.live", "How long you have been live", "Depuis combien de temps vous êtes en direct"},
	{"mb.timer.mode.clock", "The current time", "L'heure actuelle"},
	{"mb.timer.minutes", "Length", "Durée"},
	{"mb.timer.until", "Ends at", "Se termine à"},
	{"mb.timer.end", "Text at the end", "Texte à la fin"},
	{"mb.timer.end.default", "Starting now!", "On commence !"},
	{"mb.timer.style", "Font and colors…", "Police et couleurs…"},
	{"mb.timer.help.countdown", "Starts each time its scene is shown, e.g. in your \"Starting soon\" scene.", "Démarre à chaque fois que sa scène est affichée, par ex. dans votre scène « Ça commence bientôt »."},
	{"mb.timer.help.until", "Counts down to the time you choose, then shows the end text.", "Décompte jusqu'à l'heure choisie, puis affiche le texte de fin."},
	{"mb.timer.help.live", "Starts at 00:00 when you go live.", "Démarre à 00:00 quand vous passez en direct."},
	{"mb.timer.help.clock", "Shows your PC's time (hours:minutes).", "Affiche l'heure de votre PC (heures:minutes)."},
	{"mb.bg.menu", "Background", "Arrière-plan"},
	{"mb.bg.none", "Normal", "Normal"},
	{"mb.bg.blur", "Blur my background", "Flouter mon arrière-plan"},
	{"mb.bg.remove", "Remove my background", "Supprimer mon arrière-plan"},
	{"mb.bg.note", "Uses some processor power", "Utilise un peu de processeur"},
	{"mb.bg.unavailable", "Not available (the add-on did not load: see the logs)", "Indisponible (le module n'a pas démarré : voir les journaux)"},

	// Check my PC and connection
	{"mb.unit.kbps", "%1 kb/s", "%1 kb/s"},
	{"mb.unit.gb", "%1 GB", "%1 Go"},
	{"mb.check.open", "Check my PC and connection…", "Vérifier mon PC et ma connexion…"},
	{"mb.check.title", "Check my PC and connection", "Vérifier mon PC et ma connexion"},
	{"mb.check.intro", "This looks at your PC, measures how fast your internet can send video, and suggests the best quality that will stay smooth on every platform.", "Cet outil regarde votre PC, mesure à quelle vitesse votre internet peut envoyer de la vidéo, et propose la meilleure qualité qui restera fluide sur toutes les plateformes."},
	{"mb.check.first", "Welcome! Do you want to check your PC and internet connection now? It takes about 30 seconds and picks the right quality settings for you.", "Bienvenue ! Voulez-vous vérifier votre PC et votre connexion internet maintenant ? Cela prend environ 30 secondes et choisit pour vous les bons réglages de qualité."},
	{"mb.check.pc", "Your PC", "Votre PC"},
	{"mb.check.cpu", "Processor", "Processeur"},
	{"mb.check.threads", "%1 threads", "%1 threads"},
	{"mb.check.ram", "Memory (RAM)", "Mémoire (RAM)"},
	{"mb.check.gpu", "Graphics card", "Carte graphique"},
	{"mb.check.unknown", "Unknown", "Inconnue"},
	{"mb.check.encoder", "Video encoding", "Encodage vidéo"},
	{"mb.check.enc.gpu", "Done by the graphics card (%1). Your processor stays free.", "Fait par la carte graphique (%1). Votre processeur reste libre."},
	{"mb.check.enc.cpu", "No graphics-card encoder found: the processor will encode, which is heavier. Updating the graphics driver may help.", "Aucun encodeur de carte graphique trouvé : le processeur encodera, ce qui est plus lourd. Mettre à jour le pilote graphique peut aider."},
	{"mb.check.net", "Your internet upload", "L'envoi (upload) de votre internet"},
	{"mb.check.speed.start", "Test my upload speed", "Tester ma vitesse d'envoi"},
	{"mb.check.speed.again", "Test again", "Refaire le test"},
	{"mb.check.speed.running", "Testing… (about 10–20 seconds)", "Test en cours… (environ 10 à 20 secondes)"},
	{"mb.check.speed.result", "Measured upload: %1 Mb/s", "Envoi mesuré : %1 Mb/s"},
	{"mb.check.speed.failed", "The test didn't work (%1). You can type your upload speed below: open speedtest.net in your browser and use the \"Upload\" number.", "Le test n'a pas fonctionné (%1). Vous pouvez taper votre vitesse d'envoi ci-dessous : ouvrez speedtest.net dans votre navigateur et utilisez le chiffre « Upload »."},
	{"mb.check.speed.toolittle", "too little data could be sent", "trop peu de données ont pu être envoyées"},
	{"mb.check.speed.live", "Please run the speed test when you are not live: it would use the upload your live needs.", "Faites le test de vitesse quand vous n'êtes pas en direct : il utiliserait l'envoi dont votre direct a besoin."},
	{"mb.check.upload", "Upload speed:", "Vitesse d'envoi :"},
	{"mb.check.privacy", "The test sends random data to Cloudflare's public speed-test server (speed.cloudflare.com). Nothing about you is sent. Close big downloads or uploads first for a fair result.", "Le test envoie des données aléatoires au serveur public de test de vitesse de Cloudflare (speed.cloudflare.com). Rien vous concernant n'est envoyé. Fermez d'abord les gros téléchargements pour un résultat juste."},
	{"mb.check.rec", "Recommended settings", "Réglages recommandés"},
	{"mb.check.rec.now", "Now", "Actuel"},
	{"mb.check.rec.suggested", "Recommended", "Recommandé"},
	{"mb.check.rec.needspeed", "Test your upload speed (or type it) to get recommendations.", "Testez votre vitesse d'envoi (ou tapez-la) pour obtenir des recommandations."},
	{"mb.check.apply", "Apply these settings", "Appliquer ces réglages"},
	{"mb.check.applied", "Done! The new settings are used from your next live or recording.", "C'est fait ! Les nouveaux réglages seront utilisés dès votre prochain direct ou enregistrement."},
	{"mb.rec.note.upload", "Your upload is %1 Mb/s. With %2 platform(s), these settings need about %3 Mb/s (including a 30 % safety margin, because connections are never perfectly steady).", "Votre envoi est de %1 Mb/s. Avec %2 plateforme(s), ces réglages demandent environ %3 Mb/s (avec une marge de sécurité de 30 %, car une connexion n'est jamais parfaitement stable)."},
	{"mb.rec.note.gpu", "Your graphics card encodes the video, so your PC stays responsive.", "Votre carte graphique encode la vidéo, donc votre PC reste réactif."},
	{"mb.rec.note.cpu", "Without a graphics-card encoder the settings are kept lighter so the processor can keep up.", "Sans encodeur de carte graphique, les réglages restent plus légers pour que le processeur suive."},
	{"mb.rec.note.tight", "Even the lightest settings need more upload than you have. Turn off one platform, use a cable instead of Wi-Fi, or ask your internet provider about a faster upload.", "Même les réglages les plus légers demandent plus d'envoi que vous n'en avez. Désactivez une plateforme, utilisez un câble au lieu du Wi-Fi, ou demandez un meilleur débit d'envoi à votre fournisseur."},
	{"mb.rec.note.720", "720p is suggested so every platform stays smooth. On phones (where most people watch) it still looks sharp.", "Le 720p est proposé pour que chaque plateforme reste fluide. Sur téléphone (là où la plupart des gens regardent), l'image reste nette."},
	{"mb.rec.note.ram", "Your PC has less than 8 GB of memory: close other programs while you are live.", "Votre PC a moins de 8 Go de mémoire : fermez les autres programmes pendant le direct."},
	{"mb.rec.note.cable", "Tip: a network cable (Ethernet) is much steadier than Wi-Fi for live streaming.", "Astuce : un câble réseau (Ethernet) est bien plus stable que le Wi-Fi pour le direct."},

	// Stream health
	{"mb.health.open", "Stream health…", "Santé du direct…"},
	{"mb.health.title", "Stream health", "Santé du direct"},
	{"mb.health.short", "Health: %1", "Santé : %1"},
	{"mb.health.idle", "Not live", "Pas en direct"},
	{"mb.health.good", "Good", "Bonne"},
	{"mb.health.warning", "Some problems", "Quelques problèmes"},
	{"mb.health.bad", "Serious problems", "Problèmes sérieux"},
	{"mb.health.idle.hint", "Nothing is being sent right now. This window fills in during a live or a test run.", "Rien n'est envoyé pour l'instant. Cette fenêtre se remplit pendant un direct ou un essai."},
	{"mb.health.allgood", "Everything looks good.", "Tout va bien."},
	{"mb.health.nodest", "No platform is live.", "Aucune plateforme en direct."},
	{"mb.health.pc", "This PC", "Ce PC"},
	{"mb.health.cpu", "Processor use", "Utilisation du processeur"},
	{"mb.health.render", "Frames drawn late", "Images dessinées en retard"},
	{"mb.health.encode", "Frames skipped by the encoder (%1)", "Images sautées par l'encodeur (%1)"},
	{"mb.health.notencoding", "not in use", "pas utilisé"},
	{"mb.health.unstable", "unstable", "instable"},
	{"mb.health.dest.line", "%1 kb/s sent (target %2) · %3 % frames dropped · connection %4 % full", "%1 kb/s envoyés (objectif %2) · %3 % d'images perdues · connexion pleine à %4 %"},
	{"mb.health.legend", "The line shows what is really sent each second; the dashed line is the target. A line that falls or jumps a lot means the connection is struggling.", "La courbe montre ce qui est vraiment envoyé chaque seconde ; les pointillés sont l'objectif. Une courbe qui chute ou saute beaucoup signifie que la connexion peine."},
	{"mb.health.p.error", "%1 stopped. Use its Reconnect button in the Platforms list.", "%1 s'est arrêté. Utilisez son bouton Reconnecter dans la liste des plateformes."},
	{"mb.health.p.reconnect", "%1 lost its connection. Reconnecting automatically…", "%1 a perdu la connexion. Reconnexion automatique…"},
	{"mb.health.p.net", "%1: your internet can't keep up (%2 % of frames dropped). Lower the bitrate (Settings → Streaming), turn off a platform, or use a cable instead of Wi-Fi.", "%1 : votre internet ne suit pas (%2 % d'images perdues). Baissez le débit (Paramètres → Diffusion), désactivez une plateforme, ou utilisez un câble au lieu du Wi-Fi."},
	{"mb.health.p.netwarn", "%1: the connection is a bit unstable. Pause big downloads or uploads on your network.", "%1 : la connexion est un peu instable. Mettez en pause les gros téléchargements sur votre réseau."},
	{"mb.health.p.lowrate", "%1 is receiving much less video than planned. Check your connection.", "%1 reçoit beaucoup moins de vidéo que prévu. Vérifiez votre connexion."},
	{"mb.health.p.encode", "The encoder can't keep up with the %1 layout (%2 % of frames skipped). Choose a lower resolution or 30 FPS (Settings → Video).", "L'encodeur ne suit pas pour la disposition %1 (%2 % d'images sautées). Choisissez une résolution plus basse ou 30 i/s (Paramètres → Vidéo)."},
	{"mb.health.p.render", "Your PC is struggling to draw the scenes (%1 % of frames late). Close games or heavy programs, or use 30 FPS.", "Votre PC a du mal à dessiner les scènes (%1 % d'images en retard). Fermez les jeux ou programmes lourds, ou passez à 30 i/s."},
	{"mb.health.p.cpu", "The processor is very busy (%1 %). Close other programs.", "Le processeur est très occupé (%1 %). Fermez les autres programmes."},

	// Test mode
	{"mb.test", "Test run", "Essai"},
	{"mb.test.stop", "Stop test", "Arrêter l'essai"},
	{"mb.test.tip", "Runs everything exactly like a live for one minute, but sends nothing: nobody can see it. Then shows whether your PC keeps up.", "Fait tout exactement comme un direct pendant une minute, mais n'envoie rien : personne ne peut le voir. Montre ensuite si votre PC suit."},
	{"mb.test.label", "TEST – nobody can see this", "ESSAI – personne ne voit ceci"},
	{"mb.test.time", "TEST %1", "ESSAI %1"},
	{"mb.test.busy", "A test run is in progress. Stop it before going live.", "Un essai est en cours. Arrêtez-le avant de passer en direct."},
	{"mb.test.whilelive", "You are live: a test run is not needed.", "Vous êtes en direct : un essai n'est pas nécessaire."},
	{"mb.test.report.title", "Test run results", "Résultats de l'essai"},
	{"mb.test.report.duration", "Test length: %1", "Durée de l'essai : %1"},
	{"mb.test.report.cpu", "average %1 %, highest %2 %", "moyenne %1 %, maximum %2 %"},
	{"mb.test.report.upload", "Internet upload", "Envoi internet"},
	{"mb.test.report.upload.unknown", "needs about %1 Mb/s – not measured yet", "demande environ %1 Mb/s – pas encore mesuré"},
	{"mb.test.report.upload.value", "needs about %1 Mb/s, you have %2 Mb/s", "demande environ %1 Mb/s, vous avez %2 Mb/s"},
	{"mb.test.report.good", "✅ Your PC is ready to go live with these settings.", "✅ Votre PC est prêt à passer en direct avec ces réglages."},
	{"mb.test.report.warn", "⚠️ It should work, but it is close to the limit. Use \"Check my PC and connection\" to get lighter settings.", "⚠️ Cela devrait marcher, mais c'est proche de la limite. Utilisez « Vérifier mon PC et ma connexion » pour des réglages plus légers."},
	{"mb.test.report.bad", "❌ Your PC struggled. Your live would stutter: use \"Check my PC and connection\" for lighter settings, then test again.", "❌ Votre PC a eu du mal. Votre direct saccaderait : utilisez « Vérifier mon PC et ma connexion » pour des réglages plus légers, puis refaites un essai."},
	{"mb.test.report.short", "The test was short: run it for at least 30 seconds for a reliable result.", "L'essai était court : faites-le durer au moins 30 secondes pour un résultat fiable."},
	{"mb.test.report.note", "A test run checks your PC, not the platforms. To check a platform from start to end, do a short unlisted live on YouTube.", "Un essai vérifie votre PC, pas les plateformes. Pour vérifier une plateforme de bout en bout, faites un court direct « non répertorié » sur YouTube."},

	// Main window
	{"mb.golive", "GO LIVE", "PASSER EN DIRECT"},
	{"mb.endlive", "END LIVE", "TERMINER LE DIRECT"},
	{"mb.starting", "STARTING…", "DÉMARRAGE…"},
	{"mb.record", "Record", "Enregistrer"},
	{"mb.stoprecord", "Stop recording", "Arrêter l'enregistrement"},
	{"mb.settings", "Settings", "Paramètres"},
	{"mb.help", "Help", "Aide"},
	{"mb.scenes", "Scenes", "Scènes"},
	{"mb.sources", "Sources", "Sources"},
	{"mb.platforms", "Platforms", "Plateformes"},
	{"mb.audio", "Audio", "Audio"},
	{"mb.layout.h", "Horizontal 16:9", "Horizontal 16:9"},
	{"mb.layout.v", "Vertical 9:16", "Vertical 9:16"},
	{"mb.layout.h.caption", "16:9 · YouTube", "16:9 · YouTube"},
	{"mb.layout.v.caption", "9:16 · TikTok · Instagram", "9:16 · TikTok · Instagram"},
	{"mb.editing", "Editing layout:", "Disposition modifiée :"},
	{"mb.live.time", "LIVE %1", "EN DIRECT %1"},
	{"mb.rec.time", "REC %1", "ENR %1"},
	{"mb.status.cpu", "CPU %1%", "Processeur %1 %"},
	{"mb.status.fps", "%1 FPS", "%1 i/s"},
	{"mb.status.dropped", "Dropped frames: %1", "Images perdues : %1"},
	{"mb.confirm.end", "End the live on all platforms?", "Terminer le direct sur toutes les plateformes ?"},
	{"mb.confirm.title", "Please confirm", "Veuillez confirmer"},
	{"mb.countdown", "Going live in %1…", "Direct dans %1…"},
	{"mb.yes", "Yes", "Oui"},
	{"mb.no", "No", "Non"},
	{"mb.ok", "OK", "OK"},
	{"mb.cancel", "Cancel", "Annuler"},
	{"mb.close", "Close", "Fermer"},
	{"mb.save", "Save", "Enregistrer"},
	{"mb.add", "Add", "Ajouter"},
	{"mb.remove", "Remove", "Supprimer"},
	{"mb.rename", "Rename", "Renommer"},
	{"mb.edit", "Edit", "Modifier"},
	{"mb.moveup", "Move up", "Monter"},
	{"mb.movedown", "Move down", "Descendre"},
	{"mb.properties", "Properties", "Propriétés"},
	{"mb.transform", "Position / size / crop", "Position / taille / rognage"},
	{"mb.filters", "Effects", "Effets"},
	{"mb.name", "Name", "Nom"},
	{"mb.error", "Error", "Erreur"},
	{"mb.warning", "Warning", "Attention"},

	// Scenes
	{"mb.scene.add", "Add scene", "Ajouter une scène"},
	{"mb.scene.name", "Scene name:", "Nom de la scène :"},
	{"mb.scene.remove.confirm", "Delete the scene \"%1\"?", "Supprimer la scène « %1 » ?"},
	{"mb.scene.last", "You need at least one scene.", "Il faut au moins une scène."},
	{"mb.scene.default.starting", "Starting soon", "Ça commence bientôt"},
	{"mb.scene.default.main", "Main", "Principal"},
	{"mb.scene.default.break", "Break", "Pause"},
	{"mb.scene.default.ending", "Ending", "Fin"},
	{"mb.scene.text.starting", "Starting soon…", "Ça commence bientôt…"},
	{"mb.scene.text.break", "Short break - back soon!", "Petite pause - on revient vite !"},
	{"mb.scene.text.ending", "Thanks for watching!", "Merci d'avoir regardé !"},
	{"mb.transition", "Transition", "Transition"},
	{"mb.transition.fade", "Fade", "Fondu"},
	{"mb.transition.cut", "Cut", "Coupure"},
	{"mb.transition.slide", "Slide", "Glissement"},

	// Sources
	{"mb.source.add", "Add a source", "Ajouter une source"},
	{"mb.source.screen", "Entire screen", "Écran entier"},
	{"mb.source.window", "One application window", "Une fenêtre d'application"},
	{"mb.source.camera", "Webcam", "Webcam"},
	{"mb.source.image", "Picture", "Image"},
	{"mb.source.background", "Background picture", "Image de fond"},
	{"mb.source.text", "Text / title", "Texte / titre"},
	{"mb.source.banner", "Scrolling banner", "Bandeau défilant"},
	{"mb.source.color", "Color", "Couleur"},
	{"mb.source.media", "Video file", "Fichier vidéo"},
	{"mb.source.existing", "Existing source", "Source existante"},
	{"mb.source.name", "Name of the new source:", "Nom de la nouvelle source :"},
	{"mb.source.remove.confirm", "Remove \"%1\" from this scene?", "Retirer « %1 » de cette scène ?"},
	{"mb.source.visible", "Visible in this layout", "Visible dans cette disposition"},
	{"mb.source.none", "No source selected.", "Aucune source sélectionnée."},
	{"mb.source.fit", "Fit to screen", "Adapter à l'écran"},
	{"mb.source.fill", "Fill screen", "Remplir l'écran"},
	{"mb.source.center", "Center", "Centrer"},
	{"mb.source.reset", "Reset", "Réinitialiser"},
	{"mb.source.posx", "Position X", "Position X"},
	{"mb.source.posy", "Position Y", "Position Y"},
	{"mb.source.width", "Width", "Largeur"},
	{"mb.source.height", "Height", "Hauteur"},
	{"mb.source.rotation", "Rotation", "Rotation"},
	{"mb.source.crop", "Crop (pixels)", "Rognage (pixels)"},
	{"mb.source.crop.left", "Left", "Gauche"},
	{"mb.source.crop.right", "Right", "Droite"},
	{"mb.source.crop.top", "Top", "Haut"},
	{"mb.source.crop.bottom", "Bottom", "Bas"},
	{"mb.source.hint", "Tip: drag to move, drag a corner to resize, hold Alt while dragging a corner to crop.",
	 "Astuce : glissez pour déplacer, tirez un coin pour redimensionner, maintenez Alt en tirant un coin pour rogner."},
	{"mb.source.default.text", "My title", "Mon titre"},
	{"mb.source.default.banner", "Welcome to my live! Don't forget to follow ✨",
	 "Bienvenue dans mon direct ! N'oubliez pas de vous abonner ✨"},

	// Audio
	{"mb.audio.desktop", "Desktop audio", "Son du PC"},
	{"mb.audio.mic", "Microphone", "Micro"},
	{"mb.audio.mute", "Mute", "Couper le son"},
	{"mb.audio.unmute", "Unmute", "Rétablir le son"},
	{"mb.audio.noise", "Noise reduction", "Réduction du bruit"},
	{"mb.audio.device", "Choose device", "Choisir le périphérique"},

	// Platforms
	{"mb.dest.add", "+ Add a platform", "+ Ajouter une plateforme"},
	{"mb.dest.youtube", "YouTube", "YouTube"},
	{"mb.dest.youtube_vertical", "YouTube (vertical)", "YouTube (vertical)"},
	{"mb.dest.tiktok", "TikTok", "TikTok"},
	{"mb.dest.instagram", "Instagram", "Instagram"},
	{"mb.dest.custom", "Other (custom RTMP)", "Autre (RTMP personnalisé)"},
	{"mb.dest.platform", "Platform", "Plateforme"},
	{"mb.dest.layout", "Layout sent", "Disposition envoyée"},
	{"mb.dest.server", "Server URL", "URL du serveur"},
	{"mb.dest.key", "Stream key", "Clé de stream"},
	{"mb.dest.show", "Show", "Afficher"},
	{"mb.dest.paste", "Paste", "Coller"},
	{"mb.dest.guide", "How do I get these?", "Comment les obtenir ?"},
	{"mb.dest.perlive", "This platform gives a new key for every live. You will be asked to paste it before going live.",
	 "Cette plateforme donne une nouvelle clé à chaque direct. On vous demandera de la coller avant de passer en direct."},
	{"mb.dest.keysecure", "Your key is encrypted and stored only on this PC.",
	 "Votre clé est chiffrée et stockée uniquement sur ce PC."},
	{"mb.dest.state.off", "Off", "Désactivé"},
	{"mb.dest.state.ready", "Ready", "Prêt"},
	{"mb.dest.state.nokey", "Stream key missing", "Clé de stream manquante"},
	{"mb.dest.state.connecting", "Connecting…", "Connexion…"},
	{"mb.dest.state.live", "LIVE", "EN DIRECT"},
	{"mb.dest.state.reconnecting", "Reconnecting…", "Reconnexion…"},
	{"mb.dest.state.error", "Error", "Erreur"},
	{"mb.dest.reconnect", "Reconnect", "Reconnecter"},
	{"mb.dest.remove.confirm", "Remove the platform \"%1\"?", "Supprimer la plateforme « %1 » ?"},
	{"mb.dest.none", "Turn on at least one platform (and add its stream key) before going live.",
	 "Activez au moins une plateforme (avec sa clé de stream) avant de passer en direct."},
	{"mb.dest.missingkey", "\"%1\" has no stream key yet. Click its ⚙ button to add one.",
	 "« %1 » n'a pas encore de clé de stream. Cliquez sur son bouton ⚙ pour l'ajouter."},
	{"mb.dest.sessionkeys", "Today's stream keys", "Clés de stream du jour"},
	{"mb.dest.sessionkeys.text", "These platforms give a new key for each live. Paste today's server URL and key:",
	 "Ces plateformes donnent une nouvelle clé à chaque direct. Collez l'URL du serveur et la clé du jour :"},
	{"mb.dest.bitrate", "%1 kb/s", "%1 kb/s"},
	{"mb.err.badpath", "The server URL is not valid.", "L'URL du serveur n'est pas valide."},
	{"mb.err.connect", "Could not connect to the server. Check your internet connection and the server URL.",
	 "Impossible de se connecter au serveur. Vérifiez votre connexion internet et l'URL du serveur."},
	{"mb.err.invalid", "The platform refused the stream. The stream key is probably wrong or expired.",
	 "La plateforme a refusé le direct. La clé de stream est probablement fausse ou expirée."},
	{"mb.err.disconnected", "Disconnected from the server.", "Déconnecté du serveur."},
	{"mb.err.encode", "The video encoder failed. Try another encoder in Settings.",
	 "L'encodeur vidéo a échoué. Essayez un autre encodeur dans les Paramètres."},
	{"mb.err.unsupported", "This setting is not supported by the server.",
	 "Ce réglage n'est pas pris en charge par le serveur."},
	{"mb.err.nospace", "Not enough disk space.", "Espace disque insuffisant."},
	{"mb.err.generic", "Unexpected error.", "Erreur inattendue."},

	// Settings dialog
	{"mb.set.general", "General", "Général"},
	{"mb.set.language", "Language", "Langue"},
	{"mb.set.language.restart", "The language changes after restarting the app. Restart now?",
	 "La langue change après le redémarrage de l'application. Redémarrer maintenant ?"},
	{"mb.set.video", "Video", "Vidéo"},
	{"mb.set.hres", "Horizontal layout resolution", "Résolution de la disposition horizontale"},
	{"mb.set.vres", "Vertical layout resolution", "Résolution de la disposition verticale"},
	{"mb.set.fps", "Frames per second", "Images par seconde"},
	{"mb.set.stream", "Streaming", "Diffusion"},
	{"mb.set.encoder", "Video encoder", "Encodeur vidéo"},
	{"mb.set.encoder.auto", "Automatic (graphics card when possible)", "Automatique (carte graphique si possible)"},
	{"mb.set.hbitrate", "Horizontal video bitrate (kb/s)", "Débit vidéo horizontal (kb/s)"},
	{"mb.set.vbitrate", "Vertical video bitrate (kb/s)", "Débit vidéo vertical (kb/s)"},
	{"mb.set.abitrate", "Audio bitrate (kb/s)", "Débit audio (kb/s)"},
	{"mb.set.upload.need", "Upload speed needed with the platforms turned on: about %1 Mb/s",
	 "Débit montant nécessaire avec les plateformes activées : environ %1 Mb/s"},
	{"mb.set.recording", "Recording", "Enregistrement"},
	{"mb.set.recfolder", "Folder", "Dossier"},
	{"mb.set.recformat", "Format", "Format"},
	{"mb.set.recformat.mkv", "MKV (safest if the PC crashes)", "MKV (le plus sûr en cas de plantage)"},
	{"mb.set.recformat.mp4", "MP4 (plays everywhere)", "MP4 (lisible partout)"},
	{"mb.set.reclayouts", "What to record", "Que faut-il enregistrer"},
	{"mb.set.rec.h", "Horizontal layout only", "Disposition horizontale seulement"},
	{"mb.set.rec.v", "Vertical layout only", "Disposition verticale seulement"},
	{"mb.set.rec.both", "Both layouts (two files)", "Les deux dispositions (deux fichiers)"},
	{"mb.set.browse", "Browse…", "Parcourir…"},
	{"mb.set.applylive", "Video and encoder settings can't change during a live or recording. They will apply next time.",
	 "Les réglages vidéo et encodeur ne peuvent pas changer pendant un direct ou un enregistrement. Ils s'appliqueront la prochaine fois."},
	{"mb.set.reseterr", "Could not apply the video settings: %1", "Impossible d'appliquer les réglages vidéo : %1"},
	{"mb.set.confirmlive", "Count down 3-2-1 before going live", "Compte à rebours 3-2-1 avant le direct"},

	// Help menu
	{"mb.help.guide", "How to get stream keys", "Comment obtenir les clés de stream"},
	{"mb.help.logs", "Open log files folder", "Ouvrir le dossier des journaux"},
	{"mb.help.about", "About MultiBroadcast", "À propos de MultiBroadcast"},
	{"mb.help.about.text",
	 "<b>MultiBroadcast %1</b><br>Go live on several platforms at once.<br><br>"
	 "Built on the OBS Studio engine (libobs, GPL-2.0-or-later).<br>"
	 "This program is free software under the GNU GPL version 2 or later.<br>"
	 "<a href=\"https://github.com/linviteur/MultiBroadcast\">github.com/linviteur/MultiBroadcast</a>",
	 "<b>MultiBroadcast %1</b><br>Passez en direct sur plusieurs plateformes à la fois.<br><br>"
	 "Basé sur le moteur d'OBS Studio (libobs, GPL-2.0 ou ultérieure).<br>"
	 "Ce programme est un logiciel libre sous licence GNU GPL version 2 ou ultérieure.<br>"
	 "<a href=\"https://github.com/linviteur/MultiBroadcast\">github.com/linviteur/MultiBroadcast</a>"},

	// Start-up errors
	{"mb.err.startup", "The streaming engine could not start: %1", "Le moteur de diffusion n'a pas pu démarrer : %1"},
	{"mb.err.video", "Your graphics card or its driver is not supported (DirectX 11 is required). Try updating your graphics driver.",
	 "Votre carte graphique ou son pilote n'est pas pris en charge (DirectX 11 requis). Essayez de mettre à jour le pilote graphique."},

	// Strings used by the shared OBS properties panel
	{"Browse", "Browse", "Parcourir"},
	{"Show", "Show", "Afficher"},
	{"Hide", "Hide", "Masquer"},
	{"Add", "Add", "Ajouter"},
	{"Remove", "Remove", "Supprimer"},
	{"Edit", "Edit", "Modifier"},
	{"Basic.PropertiesWindow.NoProperties", "No properties available", "Aucune propriété disponible"},
	{"Basic.PropertiesWindow.AutoSelectFormat", "%1 (unsupported; autoselect: %2)", "%1 (non pris en charge ; choix auto : %2)"},
	{"Basic.PropertiesWindow.SelectColor", "Select color", "Choisir la couleur"},
	{"Basic.PropertiesWindow.SelectFont", "Select font", "Choisir la police"},
	{"Basic.PropertiesWindow.AddFiles", "Add files", "Ajouter des fichiers"},
	{"Basic.PropertiesWindow.AddDir", "Add directory", "Ajouter un dossier"},
	{"Basic.PropertiesWindow.AddURL", "Add path/URL", "Ajouter un chemin/URL"},
	{"Basic.PropertiesWindow.AddEditableListDir", "Add directory to '%1'", "Ajouter un dossier à « %1 »"},
	{"Basic.PropertiesWindow.AddEditableListFiles", "Add files to '%1'", "Ajouter des fichiers à « %1 »"},
	{"Basic.PropertiesWindow.AddEditableListEntry", "Add entry to '%1'", "Ajouter une entrée à « %1 »"},
	{"Basic.PropertiesWindow.EditEditableListEntry", "Edit entry from '%1'", "Modifier une entrée de « %1 »"},
	{"Basic.PropertiesView.FPS.Simple", "Simple FPS values", "Valeurs simples"},
	{"Basic.PropertiesView.FPS.Rational", "Rational FPS values", "Valeurs rationnelles"},
	{"Basic.PropertiesView.FPS.ValidFPSRanges", "Valid FPS ranges:", "Plages valides :"},
	{"Basic.Settings.Video.Numerator", "Numerator", "Numérateur"},
	{"Basic.Settings.Video.Denominator", "Denominator", "Dénominateur"},
	{"Basic.Settings.Video.FPS", "FPS", "i/s"},
	{"Basic.Settings.Video.FPSCommon", "Common FPS values", "Valeurs courantes"},
	{"Basic.Settings.Video.FPSInteger", "Integer FPS value", "Valeur entière"},
	{"Basic.Settings.Video.FPSFraction", "Fractional FPS value", "Valeur fractionnaire"},
	{"MoveUp", "Move up", "Monter"},
	{"MoveDown", "Move down", "Descendre"},
};
// clang-format on

QHash<QString, int> &index()
{
	static QHash<QString, int> idx;
	if (idx.isEmpty()) {
		for (int i = 0; i < int(sizeof(kStrings) / sizeof(kStrings[0])); ++i)
			idx.insert(QString::fromUtf8(kStrings[i].key), i);
	}
	return idx;
}

QString g_lang = QStringLiteral("en");

QString lookup(const QString &key, bool *found)
{
	auto &idx = index();
	auto it = idx.constFind(key);
	if (it == idx.constEnd()) {
		if (found)
			*found = false;
		return key;
	}
	if (found)
		*found = true;
	const Entry &e = kStrings[it.value()];
	return QString::fromUtf8(g_lang == QStringLiteral("fr") ? e.fr : e.en);
}

class KeyTranslator : public QTranslator {
public:
	using QTranslator::QTranslator;
	bool isEmpty() const override { return false; }
	QString translate(const char *, const char *sourceText, const char *, int) const override
	{
		if (!sourceText)
			return QString();
		bool found = false;
		QString s = lookup(QString::fromUtf8(sourceText), &found);
		return found ? s : QString();
	}
};

} // namespace

QString T(const char *key)
{
	return lookup(QString::fromUtf8(key), nullptr);
}

void Lang::setLanguage(const QString &code)
{
	g_lang = code == QStringLiteral("fr") ? QStringLiteral("fr") : QStringLiteral("en");
}

QString Lang::language()
{
	return g_lang;
}

const char *Lang::obsLocale()
{
	return g_lang == QStringLiteral("fr") ? "fr-FR" : "en-US";
}

QTranslator *Lang::translator()
{
	static KeyTranslator *t = new KeyTranslator();
	return t;
}
