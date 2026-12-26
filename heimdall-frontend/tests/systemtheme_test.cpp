#include "../source/systemtheme.h"

#include <QApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QTest>

class SettingsPortal : public QObject
{
	Q_OBJECT
	Q_CLASSINFO("D-Bus Interface", "org.freedesktop.portal.Settings")

public:
	uint preference = 1;

public slots:
	QDBusVariant Read(const QString &, const QString &)
	{
		return QDBusVariant(QVariant::fromValue(QDBusVariant(preference)));
	}

signals:
	void SettingChanged(const QString &group, const QString &key, const QDBusVariant &value);
};

class SystemThemeTest : public QObject
{
	Q_OBJECT

private slots:
	void followsPortalChanges()
	{
		QDBusConnection bus = QDBusConnection::connectToBus(
			QDBusConnection::SessionBus, QStringLiteral("test-portal"));
		QVERIFY(bus.registerService(QStringLiteral("org.freedesktop.portal.Desktop")));
		SettingsPortal portal;
		QVERIFY(bus.registerObject(QStringLiteral("/org/freedesktop/portal/desktop"), &portal,
			QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals));

		const QPalette original = QApplication::palette();
		auto setPreference = [&bus](uint preference) {
			QDBusMessage signal = QDBusMessage::createSignal(
				QStringLiteral("/org/freedesktop/portal/desktop"),
				QStringLiteral("org.freedesktop.portal.Settings"),
				QStringLiteral("SettingChanged"));
			signal << QStringLiteral("org.freedesktop.appearance")
				<< QStringLiteral("color-scheme") << QVariant::fromValue(QDBusVariant(preference));
			return bus.send(signal);
		};
		{
			SystemTheme theme;
			QTRY_COMPARE(QApplication::palette().color(QPalette::Window), QColor("#0d1117"));
			QVERIFY(setPreference(2));
			QTRY_COMPARE(QApplication::palette().color(QPalette::Window), original.color(QPalette::Window));
			QVERIFY(setPreference(1));
			QTRY_COMPARE(QApplication::palette().color(QPalette::Window), QColor("#0d1117"));
			QVERIFY(setPreference(99));
			QTest::qWait(50);
			QCOMPARE(QApplication::palette().color(QPalette::Window), QColor("#0d1117"));
			QVERIFY(setPreference(0));
			QTRY_COMPARE(QApplication::palette().color(QPalette::Window), original.color(QPalette::Window));
		}
		bus.unregisterObject(QStringLiteral("/org/freedesktop/portal/desktop"));
		bus.unregisterService(QStringLiteral("org.freedesktop.portal.Desktop"));
	}

	void preservesPaletteWithoutPortal()
	{
		const QPalette original = QApplication::palette();
		SystemTheme theme;
		QTest::qWait(100);
		QCOMPARE(QApplication::palette(), original);
	}
};

QTEST_MAIN(SystemThemeTest)
#include "systemtheme_test.moc"
