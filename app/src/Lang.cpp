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
