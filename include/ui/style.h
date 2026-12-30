#pragma once

#include <QApplication>
#include <QPalette>
#include <QStringList>
#include <QStyleFactory>
#include <QFile>


namespace ui::style
{

inline void applyTheme(QApplication& app)
{
	const QColor window(0x1E, 0x1E, 0x1E);
	const QColor panel(0x26, 0x26, 0x26);
	const QColor text(0xEC, 0xEC, 0xEC);
	const QColor muted(0x8C, 0x8C, 0x8C);

	app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

	QPalette p;
	p.setColor(QPalette::Window, window);
	p.setColor(QPalette::WindowText, text);
	p.setColor(QPalette::Base, window);
	p.setColor(QPalette::AlternateBase, panel);
	p.setColor(QPalette::Text, text);
	p.setColor(QPalette::Button, QColor(0x33, 0x33, 0x33));
	p.setColor(QPalette::ButtonText, text);
	p.setColor(QPalette::Highlight, QColor(0x50, 0x50, 0x50));
	p.setColor(QPalette::HighlightedText, Qt::white);
	p.setColor(QPalette::PlaceholderText, muted);
	app.setPalette(p);
}

inline QString loadStyle(const QString& path)
{
	QFile file(path);

	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		return QString();
	}
	return QString::fromUtf8(file.readAll());
}

inline void applyStyles(QApplication& app)
{
	const QStringList files =
	{
		QStringLiteral(":/styles/base.qss"),
		QStringLiteral(":/styles/dialog.qss"),
		QStringLiteral(":/styles/attachlist.qss"),
		QStringLiteral(":/styles/propertiespanel.qss"),
		QStringLiteral(":/styles/topbar.qss"),
		QStringLiteral(":/styles/skinselector.qss"),
		QStringLiteral(":/styles/sidebar.qss"),
		QStringLiteral(":/styles/dialogproject.qss"),
		QStringLiteral(":/styles/gizmo.qss")
	};
	QString style;

	for (const QString& path : files)
	{
		style += loadStyle(path);
		style += QLatin1Char('\n');
	}
	app.setStyleSheet(style);
}

}