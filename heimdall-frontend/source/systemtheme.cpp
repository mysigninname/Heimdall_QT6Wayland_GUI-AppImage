#include "systemtheme.h"

#include <QApplication>
#include <QColor>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QEvent>

namespace
{
	QPalette DarkPalette()
	{
		QPalette palette(QColor("#21262d"));
		palette.setColor(QPalette::Window, QColor("#0d1117"));
		palette.setColor(QPalette::WindowText, QColor("#e6edf3"));
		palette.setColor(QPalette::Base, QColor("#010409"));
		palette.setColor(QPalette::AlternateBase, QColor("#161b22"));
		palette.setColor(QPalette::ToolTipBase, QColor("#161b22"));
		palette.setColor(QPalette::ToolTipText, QColor("#e6edf3"));
		palette.setColor(QPalette::Text, QColor("#e6edf3"));
		palette.setColor(QPalette::Button, QColor("#21262d"));
		palette.setColor(QPalette::ButtonText, QColor("#e6edf3"));
		palette.setColor(QPalette::BrightText, Qt::red);
		palette.setColor(QPalette::Link, QColor("#58a6ff"));
		palette.setColor(QPalette::Highlight, QColor("#1f6feb"));
		palette.setColor(QPalette::HighlightedText, Qt::white);
		palette.setColor(QPalette::PlaceholderText, QColor("#8b949e"));
		for (QPalette::ColorRole role : {QPalette::WindowText, QPalette::Text,
			QPalette::ButtonText, QPalette::HighlightedText})
			palette.setColor(QPalette::Disabled, role, QColor("#8b949e"));
		return palette;
	}
}

SystemTheme::SystemTheme(QObject *parent) : QObject(parent), systemPalette(QApplication::palette())
{
	qApp->installEventFilter(this);
	qRegisterMetaType<QDBusVariant>();
	QDBusConnection bus = QDBusConnection::sessionBus();
	if (bus.isConnected() && !bus.connect(QStringLiteral("org.freedesktop.portal.Desktop"),
		QStringLiteral("/org/freedesktop/portal/desktop"),
		QStringLiteral("org.freedesktop.portal.Settings"),
		QStringLiteral("SettingChanged"), this,
		SLOT(SettingChanged(QString,QString,QDBusVariant))))
		qWarning("Unable to subscribe to desktop color scheme changes");

	QDBusMessage message = QDBusMessage::createMethodCall(
		QStringLiteral("org.freedesktop.portal.Desktop"),
		QStringLiteral("/org/freedesktop/portal/desktop"),
		QStringLiteral("org.freedesktop.portal.Settings"), QStringLiteral("Read"));
	message << QStringLiteral("org.freedesktop.appearance") << QStringLiteral("color-scheme");
	auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(message), this);
	connect(watcher, &QDBusPendingCallWatcher::finished, this,
		[this](QDBusPendingCallWatcher *finished) {
			QDBusPendingReply<QDBusVariant> reply = *finished;
			if (!reply.isError() && !preferenceChanged)
				ApplyPreference(reply.value().variant());
			finished->deleteLater();
		});
}

bool SystemTheme::eventFilter(QObject *watched, QEvent *event)
{
	if (watched == qApp && event->type() == QEvent::ApplicationPaletteChange
		&& !darkApplied && !updatingPalette)
		systemPalette = QApplication::palette();
	return QObject::eventFilter(watched, event);
}

void SystemTheme::SettingChanged(const QString &group, const QString &key, const QDBusVariant &value)
{
	if (group == QStringLiteral("org.freedesktop.appearance") && key == QStringLiteral("color-scheme")) {
		preferenceChanged = true;
		ApplyPreference(value.variant());
	}
}

void SystemTheme::ApplyPreference(const QVariant &value)
{
	QVariant unwrapped = value;
	while (unwrapped.metaType() == QMetaType::fromType<QDBusVariant>())
		unwrapped = unwrapped.value<QDBusVariant>().variant();
	bool valid = false;
	uint preference = unwrapped.toUInt(&valid);
	if (!valid || preference > 2)
		return;

	bool dark = preference == 1;
	if (dark == darkApplied)
		return;

	if (dark)
		systemPalette = QApplication::palette();
	darkApplied = dark;
	updatingPalette = true;
	QApplication::setPalette(dark ? DarkPalette() : systemPalette);
	updatingPalette = false;
}
