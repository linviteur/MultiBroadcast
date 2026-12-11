// SPDX-License-Identifier: GPL-2.0-or-later
#include "Dialogs.hpp"
#include "Lang.hpp"
#include "SceneModel.hpp"

#include <properties-view.hpp>

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QTextBrowser>
#include <QVBoxLayout>

#include <graphics/matrix4.h>
#include <graphics/vec3.h>

#include <cmath>

QWidget *makeSecretField(QLineEdit *edit, QWidget *parent)
{
	auto *w = new QWidget(parent);
	auto *h = new QHBoxLayout(w);
	h->setContentsMargins(0, 0, 0, 0);
	edit->setEchoMode(QLineEdit::Password);
	h->addWidget(edit, 1);
	auto *show = new QPushButton(T("mb.dest.show"), w);
	show->setCheckable(true);
	QObject::connect(show, &QPushButton::toggled, edit, [edit](bool on) {
		edit->setEchoMode(on ? QLineEdit::Normal : QLineEdit::Password);
	});
	auto *paste = new QPushButton(T("mb.dest.paste"), w);
	QObject::connect(paste, &QPushButton::clicked, edit,
			 [edit]() { edit->setText(QApplication::clipboard()->text().trimmed()); });
	h->addWidget(show);
	h->addWidget(paste);
	return w;
}

/* ------------------------------------------------------------------------- */
/* PropertiesDialog                                                          */

PropertiesDialog::PropertiesDialog(obs_source_t *src, QWidget *parent) : QDialog(parent), source(src)
{
	setWindowTitle(T("mb.properties") + QStringLiteral(" - ") + QString::fromUtf8(obs_source_get_name(src)));
	resize(620, 560);

	OBSDataAutoRelease settings = obs_source_get_settings(source);
	oldSettings = obs_data_create();
	obs_data_apply(oldSettings, settings);

	view = new OBSPropertiesView(settings.Get(), source.Get(), (PropertiesReloadCallback)obs_source_properties,
				     (PropertiesUpdateCallback) nullptr, (PropertiesVisualUpdateCb)obs_source_update);
	view->setMinimumHeight(200);

	auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	buttons->button(QDialogButtonBox::Ok)->setText(T("mb.ok"));
	buttons->button(QDialogButtonBox::Cancel)->setText(T("mb.cancel"));
	connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, this, [this]() {
		revert();
		reject();
	});

	auto *v = new QVBoxLayout(this);
	v->addWidget(view, 1);
	v->addWidget(buttons);
}

PropertiesDialog::~PropertiesDialog()
{
	if (result() == QDialog::Accepted) {
		OBSDataAutoRelease settings = obs_source_get_settings(source);
		obs_source_update(source, settings);
	}
}

void PropertiesDialog::revert()
{
	OBSDataAutoRelease settings = obs_source_get_settings(source);
	obs_data_clear(settings);
	if (view && view->DeferUpdate())
		obs_data_apply(settings, oldSettings);
	else
		obs_source_update(source, oldSettings);
}

/* ------------------------------------------------------------------------- */
/* TransformDialog                                                           */

TransformDialog::TransformDialog(obs_sceneitem_t *it, Layout l, QWidget *parent)
	: QDialog(parent),
	  item(it),
	  layout(l)
{
	setWindowTitle(T("mb.transform") + QStringLiteral(" - ") +
		       (l == Layout::Horizontal ? T("mb.layout.h") : T("mb.layout.v")));

	auto mkD = [this](double min, double max) {
		auto *s = new QDoubleSpinBox(this);
		s->setRange(min, max);
		s->setDecimals(0);
		s->setSuffix(QStringLiteral(" px"));
		connect(s, &QDoubleSpinBox::valueChanged, this, &TransformDialog::apply);
		return s;
	};
	auto mkI = [this]() {
		auto *s = new QSpinBox(this);
		s->setRange(0, 8192);
		s->setSuffix(QStringLiteral(" px"));
		connect(s, &QSpinBox::valueChanged, this, &TransformDialog::apply);
		return s;
	};
	posX = mkD(-10000, 10000);
	posY = mkD(-10000, 10000);
	width = mkD(1, 20000);
	height = mkD(1, 20000);
	rotation = mkD(-360, 360);
	rotation->setSuffix(QStringLiteral("°"));
	cropL = mkI();
	cropR = mkI();
	cropT = mkI();
	cropB = mkI();

	auto *form = new QFormLayout();
	form->addRow(T("mb.source.posx"), posX);
	form->addRow(T("mb.source.posy"), posY);
	form->addRow(T("mb.source.width"), width);
	form->addRow(T("mb.source.height"), height);
	form->addRow(T("mb.source.rotation"), rotation);

	auto *cropBox = new QGroupBox(T("mb.source.crop"), this);
	auto *cf = new QFormLayout(cropBox);
	cf->addRow(T("mb.source.crop.left"), cropL);
	cf->addRow(T("mb.source.crop.right"), cropR);
	cf->addRow(T("mb.source.crop.top"), cropT);
	cf->addRow(T("mb.source.crop.bottom"), cropB);

	auto *quick = new QHBoxLayout();
	auto addQuick = [&](const char *key, Placement p) {
		auto *b = new QPushButton(T(key), this);
		connect(b, &QPushButton::clicked, this, [this, p]() {
			obs_sceneitem_crop none = {0, 0, 0, 0};
			if (p != Placement::Center)
				obs_sceneitem_set_crop(item, &none);
			obs_transform_info info;
			obs_sceneitem_get_info2(item, &info);
			const QSize c = Engine::get().canvasSize(layout);
			info.rot = 0;
			if (p == Placement::Center) {
				// Keep the size, move to the middle.
				matrix4 m;
				obs_sceneitem_get_box_transform(item, &m);
				vec3 a, b2, r1, r2;
				vec3_set(&a, 0, 0, 0);
				vec3_set(&b2, 1, 1, 0);
				vec3_transform(&r1, &a, &m);
				vec3_transform(&r2, &b2, &m);
				const float w = std::fabs(r2.x - r1.x), h = std::fabs(r2.y - r1.y);
				info.alignment = OBS_ALIGN_LEFT | OBS_ALIGN_TOP;
				info.pos.x = (float(c.width()) - w) / 2.0f;
				info.pos.y = (float(c.height()) - h) / 2.0f;
			} else {
				info.alignment = OBS_ALIGN_LEFT | OBS_ALIGN_TOP;
				info.pos = {0, 0};
				info.bounds_type = p == Placement::Cover ? OBS_BOUNDS_SCALE_OUTER : OBS_BOUNDS_SCALE_INNER;
				info.crop_to_bounds = p == Placement::Cover;
				info.bounds_alignment = OBS_ALIGN_CENTER;
				info.bounds = {float(c.width()), float(c.height())};
			}
			obs_sceneitem_set_info2(item, &info);
			loadValues();
			emit changed();
		});
		quick->addWidget(b);
	};
	addQuick("mb.source.fit", Placement::Fit);
	addQuick("mb.source.fill", Placement::Cover);
	addQuick("mb.source.center", Placement::Center);

	auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
	buttons->button(QDialogButtonBox::Close)->setText(T("mb.close"));
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::accept);

	auto *v = new QVBoxLayout(this);
	v->addLayout(form);
	v->addWidget(cropBox);
	v->addLayout(quick);
	auto *hint = new QLabel(T("mb.source.hint"), this);
	hint->setWordWrap(true);
	hint->setObjectName(QStringLiteral("hint"));
	v->addWidget(hint);
	v->addWidget(buttons);

	loadValues();
}

void TransformDialog::loadValues()
{
	loading = true;
	obs_transform_info info;
	obs_sceneitem_get_info2(item, &info);
	matrix4 m;
	obs_sceneitem_get_box_transform(item, &m);
	vec3 a, b, r1, r2;
	vec3_set(&a, 0, 0, 0);
	vec3_set(&b, 1, 1, 0);
	vec3_transform(&r1, &a, &m);
	vec3_transform(&r2, &b, &m);
	posX->setValue(std::min(r1.x, r2.x));
	posY->setValue(std::min(r1.y, r2.y));
	if (info.rot == 0.0f) {
		width->setValue(std::fabs(r2.x - r1.x));
		height->setValue(std::fabs(r2.y - r1.y));
	} else {
		width->setValue(info.bounds_type != OBS_BOUNDS_NONE ? info.bounds.x : 0);
		height->setValue(info.bounds_type != OBS_BOUNDS_NONE ? info.bounds.y : 0);
	}
	rotation->setValue(info.rot);
	obs_sceneitem_crop crop;
	obs_sceneitem_get_crop(item, &crop);
	cropL->setValue(crop.left);
	cropR->setValue(crop.right);
	cropT->setValue(crop.top);
	cropB->setValue(crop.bottom);
	loading = false;
}

void TransformDialog::apply()
{
	if (loading)
		return;
	obs_sceneitem_crop crop = {cropL->value(), cropT->value(), cropR->value(), cropB->value()};
	obs_sceneitem_set_crop(item, &crop);

	obs_transform_info info;
	obs_sceneitem_get_info2(item, &info);
	info.alignment = OBS_ALIGN_LEFT | OBS_ALIGN_TOP;
	info.rot = float(rotation->value());
	info.pos.x = float(posX->value());
	info.pos.y = float(posY->value());
	const float w = float(width->value()), h = float(height->value());
	if (info.bounds_type != OBS_BOUNDS_NONE) {
		info.bounds = {w, h};
	} else {
		obs_source_t *src = obs_sceneitem_get_source(item);
		const float bw = float(int(obs_source_get_width(src)) - crop.left - crop.right);
		const float bh = float(int(obs_source_get_height(src)) - crop.top - crop.bottom);
		if (bw > 0 && bh > 0 && w > 0 && h > 0)
			info.scale = {w / bw, h / bh};
	}
	obs_sceneitem_set_info2(item, &info);
	emit changed();
}

/* ------------------------------------------------------------------------- */
/* DestinationDialog                                                         */

DestinationDialog::DestinationDialog(Destination *d, QWidget *parent) : QDialog(parent), dest(d)
{
	setWindowTitle(d->name);
	setMinimumWidth(560);

	platform = new QComboBox(this);
	for (Platform p : {Platform::YouTube, Platform::YouTubeVertical, Platform::TikTok, Platform::Instagram,
			   Platform::Custom})
		platform->addItem(StreamManager::platformName(p), int(p));
	platform->setCurrentIndex(platform->findData(int(d->platform)));

	name = new QLineEdit(d->name, this);
	layoutBox = new QComboBox(this);
	layoutBox->addItem(T("mb.layout.h"), int(Layout::Horizontal));
	layoutBox->addItem(T("mb.layout.v"), int(Layout::Vertical));
	layoutBox->setCurrentIndex(d->layout == Layout::Vertical ? 1 : 0);

	server = new QLineEdit(d->server, this);
	server->setPlaceholderText(QStringLiteral("rtmp://… / rtmps://…"));
	key = new QLineEdit(StreamManager::get().key(d->id), this);

	hint = new QLabel(this);
	hint->setWordWrap(true);
	hint->setObjectName(QStringLiteral("hint"));

	auto *guide = new QPushButton(T("mb.dest.guide"), this);
	connect(guide, &QPushButton::clicked, this, [this]() {
		KeyGuideDialog g(Platform(platform->currentData().toInt()), this);
		g.exec();
	});

	connect(platform, &QComboBox::currentIndexChanged, this, [this]() {
		const Platform p = Platform(platform->currentData().toInt());
		// Suggest values for the new platform without erasing what was typed.
		if (name->text().isEmpty() || name->text() == StreamManager::platformName(dest->platform))
			name->setText(StreamManager::platformName(p));
		layoutBox->setCurrentIndex(StreamManager::defaultLayout(p) == Layout::Vertical ? 1 : 0);
		if (server->text().isEmpty() || server->text() == StreamManager::defaultServer(dest->platform))
			server->setText(StreamManager::defaultServer(p));
		updateHint();
	});

	auto *form = new QFormLayout();
	form->addRow(T("mb.dest.platform"), platform);
	form->addRow(T("mb.name"), name);
	form->addRow(T("mb.dest.layout"), layoutBox);
	auto *serverRow = new QWidget(this);
	auto *sh = new QHBoxLayout(serverRow);
	sh->setContentsMargins(0, 0, 0, 0);
	sh->addWidget(server, 1);
	auto *pasteServer = new QPushButton(T("mb.dest.paste"), serverRow);
	connect(pasteServer, &QPushButton::clicked, this,
		[this]() { server->setText(QApplication::clipboard()->text().trimmed()); });
	sh->addWidget(pasteServer);
	form->addRow(T("mb.dest.server"), serverRow);
	form->addRow(T("mb.dest.key"), makeSecretField(key, this));

	auto *buttons = new QDialogButtonBox(this);
	auto *removeBtn = buttons->addButton(T("mb.remove"), QDialogButtonBox::DestructiveRole);
	buttons->addButton(QDialogButtonBox::Save)->setText(T("mb.save"));
	buttons->addButton(QDialogButtonBox::Cancel)->setText(T("mb.cancel"));
	connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
		save();
		accept();
	});
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	connect(removeBtn, &QPushButton::clicked, this, [this]() { done(2); });

	auto *v = new QVBoxLayout(this);
	v->addLayout(form);
	v->addWidget(hint);
	v->addWidget(guide, 0, Qt::AlignLeft);
	v->addStretch();
	v->addWidget(buttons);
	updateHint();
}

void DestinationDialog::updateHint()
{
	const Platform p = Platform(platform->currentData().toInt());
	QString text = T("mb.dest.keysecure");
	if (StreamManager::keyChangesEachLive(p))
		text = T("mb.dest.perlive") + QStringLiteral("\n") + text;
	hint->setText(text);
}

void DestinationDialog::save()
{
	dest->platform = Platform(platform->currentData().toInt());
	dest->name = name->text().trimmed().isEmpty() ? StreamManager::platformName(dest->platform)
						       : name->text().trimmed();
	dest->layout = Layout(layoutBox->currentData().toInt());
	dest->server = server->text().trimmed();
	// Adding a key for the first time turns the platform on.
	const bool hadKey = !StreamManager::get().key(dest->id).isEmpty();
	if (!hadKey && !key->text().trimmed().isEmpty() && !dest->server.isEmpty())
		dest->enabled = true;
	StreamManager::get().setKey(dest->id, key->text());
	StreamManager::get().changed(dest->id);
}

/* ------------------------------------------------------------------------- */
/* SessionKeysDialog                                                         */

SessionKeysDialog::SessionKeysDialog(const QVector<Destination *> &dests, QWidget *parent) : QDialog(parent)
{
	setWindowTitle(T("mb.dest.sessionkeys"));
	setMinimumWidth(620);
	auto *v = new QVBoxLayout(this);
	auto *intro = new QLabel(T("mb.dest.sessionkeys.text"), this);
	intro->setWordWrap(true);
	v->addWidget(intro);

	for (Destination *d : dests) {
		auto *box = new QGroupBox(d->name, this);
		auto *form = new QFormLayout(box);
		Row row{d, new QLineEdit(d->server, box), new QLineEdit(StreamManager::get().key(d->id), box)};
		auto *serverRow = new QWidget(box);
		auto *sh = new QHBoxLayout(serverRow);
		sh->setContentsMargins(0, 0, 0, 0);
		sh->addWidget(row.server, 1);
		auto *paste = new QPushButton(T("mb.dest.paste"), serverRow);
		QLineEdit *srv = row.server;
		connect(paste, &QPushButton::clicked, this,
			[srv]() { srv->setText(QApplication::clipboard()->text().trimmed()); });
		sh->addWidget(paste);
		form->addRow(T("mb.dest.server"), serverRow);
		form->addRow(T("mb.dest.key"), makeSecretField(row.key, box));
		auto *guide = new QPushButton(T("mb.dest.guide"), box);
		const Platform p = d->platform;
		connect(guide, &QPushButton::clicked, this, [this, p]() {
			KeyGuideDialog g(p, this);
			g.exec();
		});
		form->addRow(QString(), guide);
		v->addWidget(box);
		rows.append(row);
	}

	auto *buttons = new QDialogButtonBox(this);
	buttons->addButton(QDialogButtonBox::Ok)->setText(T("mb.golive"));
	buttons->addButton(QDialogButtonBox::Cancel)->setText(T("mb.cancel"));
	connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
		for (const Row &r : rows) {
			r.dest->server = r.server->text().trimmed();
			StreamManager::get().setKey(r.dest->id, r.key->text());
			StreamManager::get().changed(r.dest->id);
		}
		accept();
	});
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	v->addWidget(buttons);
}

/* ------------------------------------------------------------------------- */
/* KeyGuideDialog                                                            */

QString KeyGuideDialog::guideHtml(Platform p)
{
	const bool fr = Lang::language() == QStringLiteral("fr");
	switch (p) {
	case Platform::YouTube:
	case Platform::YouTubeVertical:
		return fr ? QStringLiteral(
				    "<h2>YouTube</h2>"
				    "<p><b>Ce qu'il faut :</b> une chaîne vérifiée (numéro de téléphone). La toute première fois, "
				    "YouTube active le direct en <b>24 heures</b>. Ensuite, c'est immédiat.</p>"
				    "<ol>"
				    "<li>Sur votre PC, ouvrez <a href=\"https://studio.youtube.com\">YouTube Studio</a> et connectez-vous.</li>"
				    "<li>Cliquez sur <b>Créer</b> (en haut à droite) puis <b>Passer en direct</b>.</li>"
				    "<li>Dans la salle de contrôle, choisissez <b>Streaming</b> à gauche (pas « Webcam »).</li>"
				    "<li>Dans <b>Paramètres du stream</b>, à côté de <b>Clé de stream</b>, cliquez sur <b>Copier</b>.</li>"
				    "<li>Dans MultiBroadcast : <b>Plateformes → YouTube → ⚙</b>, collez la clé avec le bouton "
				    "<b>Coller</b>, puis <b>Enregistrer</b>. L'URL du serveur est déjà remplie.</li>"
				    "<li><b>Pour tester :</b> dans YouTube Studio, cliquez sur <b>Modifier</b> et mettez la "
				    "visibilité sur <b>Non répertoriée</b> ou <b>Privée</b>.</li>"
				    "<li>Cliquez sur <b>PASSER EN DIRECT</b> dans MultiBroadcast. Après 10 à 20 secondes, l'image "
				    "apparaît dans YouTube Studio. Si le démarrage automatique est désactivé, cliquez aussi sur "
				    "<b>Passer au direct</b> dans YouTube Studio.</li>"
				    "</ol>"
				    "<p><b>Astuce :</b> choisissez la clé de stream par défaut (« Default stream key ») : elle ne change "
				    "pas, vous ne la collez qu'une fois.</p>"
				    "<h3>YouTube vertical (optionnel)</h3>"
				    "<p>Si YouTube Studio vous propose un format <b>vertical</b> pour le même direct, il vous donne "
				    "une <b>deuxième clé</b>. Ajoutez alors la plateforme « YouTube (vertical) » avec cette clé : elle "
				    "recevra votre disposition 9:16.</p>"
				    "<p><a href=\"https://support.google.com/youtube/answer/2907883\">Aide officielle de YouTube</a></p>")
			  : QStringLiteral(
				    "<h2>YouTube</h2>"
				    "<p><b>What you need:</b> a verified channel (phone number). The very first time, YouTube turns "
				    "on live streaming within <b>24 hours</b>. After that it is instant.</p>"
				    "<ol>"
				    "<li>On your PC, open <a href=\"https://studio.youtube.com\">YouTube Studio</a> and sign in.</li>"
				    "<li>Click <b>Create</b> (top right), then <b>Go live</b>.</li>"
				    "<li>In the live control room, choose <b>Stream</b> on the left (not \"Webcam\").</li>"
				    "<li>Under <b>Stream settings</b>, next to <b>Stream key</b>, click <b>Copy</b>.</li>"
				    "<li>In MultiBroadcast: <b>Platforms → YouTube → ⚙</b>, click <b>Paste</b> next to the stream "
				    "key, then <b>Save</b>. The server URL is already filled in.</li>"
				    "<li><b>To test:</b> in YouTube Studio click <b>Edit</b> and set visibility to <b>Unlisted</b> "
				    "or <b>Private</b>.</li>"
				    "<li>Click <b>GO LIVE</b> in MultiBroadcast. After 10–20 seconds the picture appears in YouTube "
				    "Studio. If auto-start is off, also click <b>Go live</b> in YouTube Studio.</li>"
				    "</ol>"
				    "<p><b>Tip:</b> use the \"Default stream key\": it never changes, so you paste it only once.</p>"
				    "<h3>Vertical YouTube (optional)</h3>"
				    "<p>If YouTube Studio offers a <b>vertical</b> format for the same live, it gives you a "
				    "<b>second key</b>. Add the platform \"YouTube (vertical)\" with that key: it will receive your "
				    "9:16 layout.</p>"
				    "<p><a href=\"https://support.google.com/youtube/answer/2907883\">YouTube's official help</a></p>");
	case Platform::TikTok:
		return fr ? QStringLiteral(
				    "<h2>TikTok</h2>"
				    "<p><b>Important :</b> pouvoir faire un direct depuis le téléphone ne suffit pas. TikTok donne la "
				    "clé de stream seulement à certains comptes (en général 18 ans et plus, accès LIVE, environ "
				    "1 000 abonnés ou plus). Si votre compte n'a pas de clé, aucune application PC ne peut diffuser "
				    "sur TikTok à part « TikTok LIVE Studio » (qui ne diffuse que sur TikTok).</p>"
				    "<ol>"
				    "<li>Sur votre PC, ouvrez <a href=\"https://livecenter.tiktok.com\">TikTok LIVE Center</a> et "
				    "connectez-vous à votre compte TikTok.</li>"
				    "<li>Cherchez la partie <b>Stream key / Clé de stream</b> (ou « Passer en LIVE » → logiciel "
				    "de diffusion). Si on vous le propose, cliquez sur <b>Générer</b>.</li>"
				    "<li>Copiez l'<b>URL du serveur</b> et la <b>Clé de stream</b>.</li>"
				    "<li>Dans MultiBroadcast, collez-les dans <b>Plateformes → TikTok → ⚙</b>. Comme TikTok peut "
				    "changer la clé à chaque direct, MultiBroadcast vous la redemandera avant chaque direct (déjà "
				    "remplie avec la dernière).</li>"
				    "<li>Le direct TikTok reçoit votre disposition <b>verticale 9:16</b>.</li>"
				    "</ol>"
				    "<p>Si vous ne voyez aucune clé : TikTok ne l'a pas encore activée pour votre compte. Vous pouvez "
				    "demander au support TikTok, ou utiliser TikTok LIVE Studio pour TikTok uniquement.</p>")
			  : QStringLiteral(
				    "<h2>TikTok</h2>"
				    "<p><b>Important:</b> being able to go live from your phone is not enough. TikTok only gives a "
				    "stream key to some accounts (usually 18+, with LIVE access, roughly 1,000+ followers). If your "
				    "account has no key, no PC app can stream to TikTok except \"TikTok LIVE Studio\" (which only "
				    "streams to TikTok).</p>"
				    "<ol>"
				    "<li>On your PC, open <a href=\"https://livecenter.tiktok.com\">TikTok LIVE Center</a> and sign "
				    "in with your TikTok account.</li>"
				    "<li>Look for the <b>Stream key</b> section (or \"Go LIVE\" → streaming software). If offered, "
				    "click <b>Generate</b>.</li>"
				    "<li>Copy the <b>Server URL</b> and the <b>Stream key</b>.</li>"
				    "<li>In MultiBroadcast, paste them in <b>Platforms → TikTok → ⚙</b>. Because TikTok may change "
				    "the key for each live, MultiBroadcast asks for it again before every live (pre-filled with the "
				    "last one).</li>"
				    "<li>The TikTok live receives your <b>vertical 9:16</b> layout.</li>"
				    "</ol>"
				    "<p>If you see no key at all: TikTok has not turned it on for your account yet. You can ask "
				    "TikTok support, or use TikTok LIVE Studio for TikTok only.</p>");
	case Platform::Instagram:
		return fr ? QStringLiteral(
				    "<h2>Instagram</h2>"
				    "<p><b>Ce qu'il faut :</b> un compte <b>professionnel</b> (Créateur ou Entreprise). La clé est "
				    "<b>nouvelle à chaque direct</b> et le direct se lance depuis le navigateur.</p>"
				    "<ol>"
				    "<li>Sur votre PC, ouvrez <a href=\"https://www.instagram.com\">instagram.com</a> et "
				    "connectez-vous.</li>"
				    "<li>Cliquez sur <b>+ Créer</b> dans le menu de gauche, puis <b>Vidéo en direct</b>.</li>"
				    "<li>Donnez un titre, choisissez l'audience (si une option « entraînement » ou privée existe, "
				    "utilisez-la pour tester), puis <b>Suivant</b>.</li>"
				    "<li>Instagram affiche une <b>URL de stream</b> et une <b>Clé de stream</b>. Copiez-les une par "
				    "une dans la fenêtre « Clés de stream du jour » de MultiBroadcast.</li>"
				    "<li>Cliquez sur <b>PASSER EN DIRECT</b> dans MultiBroadcast. Attendez que l'aperçu apparaisse "
				    "dans l'onglet Instagram, puis cliquez sur <b>Passer en direct</b> dans Instagram.</li>"
				    "<li><b>Laissez l'onglet Instagram ouvert</b> pendant tout le direct. Pour finir : "
				    "<b>Terminer</b> dans Instagram, puis <b>TERMINER LE DIRECT</b> dans MultiBroadcast.</li>"
				    "</ol>"
				    "<p>Instagram limite la durée d'un direct (environ 4 heures).</p>")
			  : QStringLiteral(
				    "<h2>Instagram</h2>"
				    "<p><b>What you need:</b> a <b>professional</b> account (Creator or Business). The key is "
				    "<b>new for every live</b> and the live is started from your web browser.</p>"
				    "<ol>"
				    "<li>On your PC, open <a href=\"https://www.instagram.com\">instagram.com</a> and sign in.</li>"
				    "<li>Click <b>+ Create</b> in the left menu, then <b>Live video</b>.</li>"
				    "<li>Give it a title, choose the audience (if a \"practice\" or private option exists, use it "
				    "to test), then <b>Next</b>.</li>"
				    "<li>Instagram shows a <b>Stream URL</b> and a <b>Stream key</b>. Copy them one by one into "
				    "MultiBroadcast's \"Today's stream keys\" window.</li>"
				    "<li>Click <b>GO LIVE</b> in MultiBroadcast. Wait until the preview appears in the Instagram tab, "
				    "then click <b>Go live</b> in Instagram.</li>"
				    "<li><b>Keep the Instagram tab open</b> during the whole live. To finish: <b>End</b> in Instagram, "
				    "then <b>END LIVE</b> in MultiBroadcast.</li>"
				    "</ol>"
				    "<p>Instagram limits the length of a live (about 4 hours).</p>");
	case Platform::Custom:
		return fr ? QStringLiteral(
				    "<h2>Autre plateforme (RTMP)</h2>"
				    "<p>Facebook, Twitch, Kick et beaucoup d'autres donnent une <b>URL de serveur</b> (qui commence "
				    "par rtmp:// ou rtmps://) et une <b>clé de stream</b> dans leurs réglages de direct (souvent "
				    "appelés « logiciel de streaming », « encodeur » ou « OBS »). Copiez-les dans "
				    "<b>Plateformes → + Ajouter une plateforme → Autre</b>.</p>")
			  : QStringLiteral(
				    "<h2>Other platform (RTMP)</h2>"
				    "<p>Facebook, Twitch, Kick and many others give a <b>server URL</b> (starting with rtmp:// or "
				    "rtmps://) and a <b>stream key</b> in their live settings (often called \"streaming software\", "
				    "\"encoder\" or \"OBS\"). Copy them into <b>Platforms → + Add a platform → Other</b>.</p>");
	}
	return QString();
}

KeyGuideDialog::KeyGuideDialog(Platform start, QWidget *parent) : QDialog(parent)
{
	setWindowTitle(T("mb.help.guide"));
	resize(780, 620);

	auto *list = new QListWidget(this);
	list->setMaximumWidth(200);
	const Platform order[] = {Platform::YouTube, Platform::TikTok, Platform::Instagram, Platform::Custom};
	for (Platform p : order) {
		auto *it = new QListWidgetItem(p == Platform::Custom ? T("mb.dest.custom") : StreamManager::platformName(p));
		it->setData(Qt::UserRole, int(p));
		list->addItem(it);
	}

	auto *text = new QTextBrowser(this);
	text->setOpenExternalLinks(true);

	connect(list, &QListWidget::currentRowChanged, this, [list, text](int row) {
		if (row < 0)
			return;
		text->setHtml(guideHtml(Platform(list->item(row)->data(Qt::UserRole).toInt())));
	});

	Platform s = start == Platform::YouTubeVertical ? Platform::YouTube : start;
	for (int i = 0; i < list->count(); ++i)
		if (Platform(list->item(i)->data(Qt::UserRole).toInt()) == s)
			list->setCurrentRow(i);

	auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
	buttons->button(QDialogButtonBox::Close)->setText(T("mb.close"));
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::accept);

	auto *h = new QHBoxLayout();
	h->addWidget(list);
	h->addWidget(text, 1);
	auto *v = new QVBoxLayout(this);
	v->addLayout(h, 1);
	v->addWidget(buttons);
}
