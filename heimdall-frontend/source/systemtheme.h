#ifndef HEIMDALL_FRONTEND_SYSTEMTHEME_H
#define HEIMDALL_FRONTEND_SYSTEMTHEME_H

#include <QObject>
#include <QDBusVariant>
#include <QPalette>

class QEvent;

class SystemTheme : public QObject
{
	Q_OBJECT

public:
	explicit SystemTheme(QObject *parent = nullptr);

protected:
	bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
	void SettingChanged(const QString &group, const QString &key, const QDBusVariant &value);

private:
	void ApplyPreference(const QVariant &value);

	QPalette systemPalette;
	bool darkApplied = false;
	bool updatingPalette = false;
	bool preferenceChanged = false;
};

#endif
