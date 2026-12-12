// SPDX-License-Identifier: GPL-2.0-or-later
#include "Theme.hpp"

#include <QApplication>
#include <QFont>
#include <QPalette>
#include <QStyleFactory>

namespace Theme {

void apply(QApplication &app)
{
	app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

	QPalette p;
	p.setColor(QPalette::Window, QColor(0x15, 0x16, 0x1b));
	p.setColor(QPalette::WindowText, QColor(0xe8, 0xea, 0xf0));
	p.setColor(QPalette::Base, QColor(0x1d, 0x1f, 0x26));
	p.setColor(QPalette::AlternateBase, QColor(0x23, 0x25, 0x2d));
	p.setColor(QPalette::Text, QColor(0xe8, 0xea, 0xf0));
	p.setColor(QPalette::Button, QColor(0x2a, 0x2d, 0x36));
	p.setColor(QPalette::ButtonText, QColor(0xe8, 0xea, 0xf0));
	p.setColor(QPalette::Highlight, QColor(0x3d, 0x7c, 0xff));
	p.setColor(QPalette::HighlightedText, Qt::white);
	p.setColor(QPalette::ToolTipBase, QColor(0x2a, 0x2d, 0x36));
	p.setColor(QPalette::ToolTipText, QColor(0xe8, 0xea, 0xf0));
	p.setColor(QPalette::Link, QColor(0x6c, 0x9d, 0xff));
	p.setColor(QPalette::PlaceholderText, QColor(0x80, 0x85, 0x95));
	p.setColor(QPalette::Disabled, QPalette::Text, QColor(0x70, 0x74, 0x80));
	p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(0x70, 0x74, 0x80));
	app.setPalette(p);

	QFont f = app.font();
#ifdef _WIN32
	f.setFamily(QStringLiteral("Segoe UI"));
#endif
	f.setPointSizeF(10.0);
	app.setFont(f);

	app.setStyleSheet(QStringLiteral(R"(
QMainWindow, QDialog { background: #15161b; }
QToolTip { border: 1px solid #3a3e4a; padding: 4px; }

#topBar { background: #101115; border-bottom: 1px solid #262833; }
#logo { font-size: 17px; font-weight: 700; color: #ffffff; }
#liveTime { font-size: 14px; font-weight: 600; color: #ff3b5c; padding-right: 8px; }

#liveButton {
	background: #ff3b5c; color: white; font-size: 16px; font-weight: 800;
	border: none; border-radius: 10px; padding: 12px 26px;
}
#liveButton:hover { background: #ff5573; }
#liveButton:disabled { background: #7a2a3a; }
#liveButton[live="true"] { background: #2a2d36; color: #ff3b5c; border: 2px solid #ff3b5c; }
#liveButton[live="true"]:hover { background: #33232a; }

#recButton, #topButton {
	background: #23252d; color: #e8eaf0; border: 1px solid #343846; border-radius: 10px;
	padding: 10px 16px; font-weight: 600;
}
#recButton:hover, #topButton:hover { background: #2c2f39; }
#recButton[recording="true"] { color: #ff3b5c; border-color: #ff3b5c; }
#topButton[testing="true"] { color: #fbbf24; border-color: #fbbf24; }
#healthButton { background: transparent; font-weight: 600; }
#updateButton { background: #2f6b3a; color: white; font-weight: 600; border-radius: 6px; padding: 2px 10px; }
#primaryButton { background: #6d4aff; color: white; border: none; border-radius: 8px; padding: 8px 16px; font-weight: 600; }
#primaryButton:hover { background: #7c5cff; }
#primaryButton:disabled { background: #3a3550; color: #8a8fa0; }
QProgressBar { background: #23252d; border: none; border-radius: 4px; max-height: 8px; }
QProgressBar::chunk { background: #6d4aff; border-radius: 4px; }
QToolButton#topButton::menu-indicator { image: none; }

#sidePanel { background: #191a20; }
#sectionTitle { color: #8a8fa0; font-size: 11px; font-weight: 700; letter-spacing: 1px; }
#hint { color: #8a8fa0; font-size: 12px; }

QListWidget {
	background: #1d1f26; border: 1px solid #2a2d36; border-radius: 8px; padding: 4px; outline: 0;
}
QListWidget::item { padding: 8px 8px; border-radius: 6px; margin: 1px 0; }
QListWidget::item:hover { background: #262933; }
QListWidget::item:selected { background: #3d7cff; color: white; }
#chatList::item { padding: 4px 6px; margin: 0; }
#chatList::item:selected { background: #2a2d36; color: #ffffff; }
#pinnedBar { background: #2b2440; border: 1px solid #6a4fd8; border-radius: 6px; }
#sceneList::item { font-size: 13px; font-weight: 600; padding: 10px 10px; }

QPushButton {
	background: #2a2d36; color: #e8eaf0; border: 1px solid #343846; border-radius: 7px; padding: 6px 12px;
}
QPushButton:hover { background: #333744; }
QPushButton:pressed { background: #3d7cff; }
QPushButton:checked { background: #3d7cff; border-color: #3d7cff; }
#iconButton { min-width: 30px; max-width: 34px; min-height: 28px; padding: 2px; font-size: 14px; }
#smallButton { padding: 3px 10px; font-size: 12px; }
#addButton { background: transparent; border: 1px dashed #4a4f60; padding: 10px; color: #c8ccd8; }
#addButton:hover { background: #20222a; border-color: #3d7cff; }
#linkButton { background: transparent; border: none; color: #6c9dff; text-align: left; padding: 4px; }
#linkButton:hover { text-decoration: underline; }

#previewFrame { background: #111216; border: 2px solid #23252d; border-radius: 10px; }
#previewFrame[active="true"] { border-color: #3d7cff; }
#previewCaption { color: #c8ccd8; font-weight: 700; font-size: 12px; }

#audioFrame { background: #191a20; border: 1px solid #23252d; border-radius: 10px; }
#audioRow { background: #1d1f26; border-radius: 8px; }
#audioTitle { font-weight: 600; }

#destCard { background: #1d1f26; border: 1px solid #2a2d36; border-radius: 10px; }
#destCard[live="true"] { border-color: #ff3b5c; }
#badge { border-radius: 5px; padding: 3px 6px; font-weight: 800; font-size: 11px; min-width: 26px; }
#destName { font-weight: 700; font-size: 13px; }
#layoutTag { background: #2a2d36; border-radius: 4px; padding: 1px 6px; color: #c8ccd8; font-size: 11px; }
#destStatus { color: #c8ccd8; font-size: 12px; }
#destError { color: #ff7b8c; font-size: 11px; }

QSlider::groove:horizontal { height: 4px; background: #343846; border-radius: 2px; }
QSlider::sub-page:horizontal { background: #3d7cff; border-radius: 2px; }
QSlider::handle:horizontal { background: #e8eaf0; width: 14px; margin: -6px 0; border-radius: 7px; }

QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox {
	background: #1d1f26; border: 1px solid #343846; border-radius: 6px; padding: 5px 8px;
	selection-background-color: #3d7cff;
}
QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus { border-color: #3d7cff; }
QTabWidget::pane { border: 1px solid #2a2d36; border-radius: 8px; top: -1px; }
QTabBar::tab { background: #1d1f26; padding: 8px 16px; border-top-left-radius: 6px; border-top-right-radius: 6px; }
QTabBar::tab:selected { background: #2a2d36; }
QGroupBox { border: 1px solid #2a2d36; border-radius: 8px; margin-top: 14px; padding-top: 8px; }
QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px; color: #c8ccd8; }
QStatusBar { background: #101115; color: #8a8fa0; }
QStatusBar QLabel { padding: 0 10px; }
QMenu { background: #1d1f26; border: 1px solid #343846; padding: 4px; }
QMenu::item { padding: 6px 18px; border-radius: 4px; }
QMenu::item:selected { background: #3d7cff; }
QScrollArea { background: transparent; }
QSplitter::handle { background: #15161b; width: 4px; }
QTextBrowser { background: #1d1f26; border: 1px solid #2a2d36; border-radius: 8px; padding: 8px; }
)"));
}

} // namespace Theme
