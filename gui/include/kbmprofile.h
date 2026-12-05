// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL
//
// Keyboard & mouse profiles: several keys may drive the same controller button.
// Buttons use the same encoding as the regular keyboard mapping (ChiakiControllerButton bits,
// CHIAKI_CONTROLLER_ANALOG_BUTTON_L2/R2, ControllerButtonExt stick directions).

#ifndef CHIAKI_KBMPROFILE_H
#define CHIAKI_KBMPROFILE_H

#include <QString>
#include <QMap>
#include <QList>
#include <QJsonObject>

struct KbmProfile
{
	QString name;
	QMap<int, int> keys;          // Qt::Key -> button
	QMap<int, int> mouse_buttons; // Qt::MouseButton -> button
	int switch_key = 0;           // Qt::Key that activates this profile (0 = none)
	bool aim_on_l2 = true;        // apply the aim sensitivity while L2 is held (off for driving: L2 = brake)

	QJsonObject ToJson() const;
	static bool FromJson(const QJsonObject &obj, KbmProfile *out);
};

// Built-in AZERTY profiles for GTA VI (PS5 default controller layout, checked against the in-game
// controls screens: "A pied", "Visee", "Vehicules terrestres et nautiques").
QList<KbmProfile> KbmDefaultGta6Profiles();

QString KbmProfilesToJson(const QList<KbmProfile> &profiles);
// Returns false (and leaves *out untouched) if the text is not a valid profile list.
bool KbmProfilesFromJson(const QString &json, QList<KbmProfile> *out);

#endif // CHIAKI_KBMPROFILE_H
