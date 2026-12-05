// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL

#include "kbmprofile.h"
#include "settings.h"

#include <chiaki/controller.h>

#include <QJsonArray>
#include <QJsonDocument>

static QJsonArray MapToJson(const QMap<int, int> &map)
{
	QJsonArray arr;
	for(auto it = map.begin(); it != map.end(); ++it)
		arr.append(QJsonArray{ it.key(), it.value() });
	return arr;
}

static bool MapFromJson(const QJsonValue &v, QMap<int, int> *out)
{
	if(!v.isArray())
		return false;
	QMap<int, int> map;
	for(const auto &entry : v.toArray())
	{
		auto pair = entry.toArray();
		if(pair.size() != 2 || !pair[0].isDouble() || !pair[1].isDouble())
			return false;
		map[pair[0].toInt()] = pair[1].toInt();
	}
	*out = map;
	return true;
}

QJsonObject KbmProfile::ToJson() const
{
	return QJsonObject{
		{"name", name},
		{"keys", MapToJson(keys)},
		{"mouse_buttons", MapToJson(mouse_buttons)},
		{"switch_key", switch_key},
		{"aim_on_l2", aim_on_l2},
	};
}

bool KbmProfile::FromJson(const QJsonObject &obj, KbmProfile *out)
{
	KbmProfile p;
	if(!obj.value("name").isString())
		return false;
	p.name = obj.value("name").toString();
	if(!MapFromJson(obj.value("keys"), &p.keys) || !MapFromJson(obj.value("mouse_buttons"), &p.mouse_buttons))
		return false;
	p.switch_key = obj.value("switch_key").toInt(0);
	p.aim_on_l2 = obj.value("aim_on_l2").toBool(true);
	*out = p;
	return true;
}

QString KbmProfilesToJson(const QList<KbmProfile> &profiles)
{
	QJsonArray arr;
	for(const auto &p : profiles)
		arr.append(p.ToJson());
	return QString::fromUtf8(QJsonDocument(QJsonObject{ {"version", 1}, {"profiles", arr} }).toJson(QJsonDocument::Indented));
}

bool KbmProfilesFromJson(const QString &json, QList<KbmProfile> *out)
{
	QJsonParseError err;
	auto doc = QJsonDocument::fromJson(json.toUtf8(), &err);
	if(err.error != QJsonParseError::NoError || !doc.isObject())
		return false;
	auto arr = doc.object().value("profiles").toArray();
	if(arr.isEmpty())
		return false;
	QList<KbmProfile> list;
	for(const auto &v : arr)
	{
		KbmProfile p;
		if(!v.isObject() || !KbmProfile::FromJson(v.toObject(), &p))
			return false;
		list.append(p);
	}
	*out = list;
	return true;
}

QList<KbmProfile> KbmDefaultGta6Profiles()
{
	const int LS_UP = static_cast<int>(ControllerButtonExt::ANALOG_STICK_LEFT_Y_UP);
	const int LS_DOWN = static_cast<int>(ControllerButtonExt::ANALOG_STICK_LEFT_Y_DOWN);
	const int LS_LEFT = static_cast<int>(ControllerButtonExt::ANALOG_STICK_LEFT_X_DOWN);
	const int LS_RIGHT = static_cast<int>(ControllerButtonExt::ANALOG_STICK_LEFT_X_UP);

	// Shared by every profile
	QMap<int, int> common = {
		{Qt::Key_Escape, CHIAKI_CONTROLLER_BUTTON_OPTIONS},  // Pause
		{Qt::Key_M, CHIAKI_CONTROLLER_BUTTON_TOUCHPAD},      // Carte
		{Qt::Key_Tab, CHIAKI_CONTROLLER_BUTTON_L1},          // Rengainer
		{Qt::Key_Up, CHIAKI_CONTROLLER_BUTTON_DPAD_UP},
		{Qt::Key_Down, CHIAKI_CONTROLLER_BUTTON_DPAD_DOWN},
		{Qt::Key_Left, CHIAKI_CONTROLLER_BUTTON_DPAD_LEFT},
		{Qt::Key_Right, CHIAKI_CONTROLLER_BUTTON_DPAD_RIGHT},
		{Qt::Key_X, CHIAKI_CONTROLLER_BUTTON_R3},            // Regarder en arriere
		{Qt::Key_F9, CHIAKI_CONTROLLER_BUTTON_PS},
		{Qt::Key_Return, CHIAKI_CONTROLLER_BUTTON_CROSS},    // menus
		{Qt::Key_Backspace, CHIAKI_CONTROLLER_BUTTON_MOON},  // menus: retour
	};

	KbmProfile foot;
	foot.name = QStringLiteral("A pied");
	foot.switch_key = Qt::Key_F1;
	foot.keys = common;
	foot.keys.insert({
		{Qt::Key_Z, LS_UP}, {Qt::Key_S, LS_DOWN}, {Qt::Key_Q, LS_LEFT}, {Qt::Key_D, LS_RIGHT},
		{Qt::Key_Space, CHIAKI_CONTROLLER_BUTTON_BOX},       // Sauter / grimper
		{Qt::Key_Shift, CHIAKI_CONTROLLER_BUTTON_CROSS},     // Courir
		{Qt::Key_Control, CHIAKI_CONTROLLER_BUTTON_L3},      // S'accroupir
		{Qt::Key_E, CHIAKI_CONTROLLER_BUTTON_PYRAMID},       // Interagir
		{Qt::Key_F, CHIAKI_CONTROLLER_BUTTON_PYRAMID},       // Entrer dans un vehicule
		{Qt::Key_R, CHIAKI_CONTROLLER_BUTTON_MOON},          // Recharger (Rond, a verifier en jeu)
		{Qt::Key_V, CHIAKI_CONTROLLER_BUTTON_MOON},          // Corps a corps
		{Qt::Key_A, CHIAKI_CONTROLLER_BUTTON_R1},            // Se mettre a couvert
		{Qt::Key_T, CHIAKI_CONTROLLER_BUTTON_DPAD_UP},       // Telephone
	});
	foot.mouse_buttons = {
		{Qt::LeftButton, CHIAKI_CONTROLLER_ANALOG_BUTTON_R2},  // Tirer
		{Qt::RightButton, CHIAKI_CONTROLLER_ANALOG_BUTTON_L2}, // Viser / interagir
		{Qt::MiddleButton, CHIAKI_CONTROLLER_BUTTON_R3},
	};

	KbmProfile combat = foot;
	combat.name = QStringLiteral("Combat et visee");
	combat.switch_key = Qt::Key_F2;
	combat.keys.insert({
		{Qt::Key_C, CHIAKI_CONTROLLER_BUTTON_DPAD_LEFT},     // Changer d'epaule
		{Qt::Key_G, CHIAKI_CONTROLLER_BUTTON_PYRAMID},       // Changement d'arme rapide
		{Qt::Key_B, CHIAKI_CONTROLLER_BUTTON_DPAD_RIGHT},    // Declencher les explosifs
	});

	KbmProfile drive;
	drive.name = QStringLiteral("Conduite");
	drive.switch_key = Qt::Key_F3;
	drive.aim_on_l2 = false;
	drive.keys = common;
	drive.keys.insert({
		{Qt::Key_Z, CHIAKI_CONTROLLER_ANALOG_BUTTON_R2},     // Accelerer
		{Qt::Key_S, CHIAKI_CONTROLLER_ANALOG_BUTTON_L2},     // Freiner / reculer
		{Qt::Key_Q, LS_LEFT}, {Qt::Key_D, LS_RIGHT},         // Tourner
		{Qt::Key_Space, CHIAKI_CONTROLLER_BUTTON_CROSS},     // Frein a main
		{Qt::Key_F, CHIAKI_CONTROLLER_BUTTON_PYRAMID},       // Descendre du vehicule
		{Qt::Key_E, CHIAKI_CONTROLLER_BUTTON_PYRAMID},
		{Qt::Key_H, CHIAKI_CONTROLLER_BUTTON_L3},            // Klaxonner / nitro
		{Qt::Key_Shift, CHIAKI_CONTROLLER_BUTTON_L3},
		{Qt::Key_L, CHIAKI_CONTROLLER_BUTTON_BOX},           // Phares
		{Qt::Key_V, CHIAKI_CONTROLLER_BUTTON_MOON},          // Corps a corps
		{Qt::Key_A, CHIAKI_CONTROLLER_BUTTON_DPAD_LEFT},     // Clignotant gauche
		{Qt::Key_W, CHIAKI_CONTROLLER_BUTTON_DPAD_RIGHT},    // Clignotant droit (AZERTY: a cote de Q)
	});
	drive.mouse_buttons = {
		{Qt::LeftButton, CHIAKI_CONTROLLER_BUTTON_R1},       // Tirer
		{Qt::MiddleButton, CHIAKI_CONTROLLER_BUTTON_R3},     // Regarder en arriere
	};

	return { foot, combat, drive };
}
