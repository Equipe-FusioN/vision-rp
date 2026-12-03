#if defined _vrp_appearance_included
	#endinput
#endif
#define _vrp_appearance_included

#include <YSI_Coding\y_hooks>

enum E_VRP_ACCESSORY_SLOT
{
	bool:accSlotUsed,
	accModelId,
	accBoneId,
	Float:accOffsetX,
	Float:accOffsetY,
	Float:accOffsetZ,
	Float:accRotX,
	Float:accRotY,
	Float:accRotZ,
	Float:accScaleX,
	Float:accScaleY,
	Float:accScaleZ
};

static PlayerAccessories[MAX_PLAYERS][VRP_MAX_ATTACHED_ACCESSORIES][E_VRP_ACCESSORY_SLOT];
static bool:PlayerAccessoriesLoaded[MAX_PLAYERS];

forward VRP_OnCharacterAccessoriesLoaded(playerid, characterId);
stock bool:VRP_AreCharacterAccessoriesLoaded(playerid)
{
	return (VRP_IsCharacterLoaded(playerid) && PlayerAccessoriesLoaded[playerid]);
}

// Callbacks Headless
forward VRP_OnSkinChanged(playerid, newSkin);
forward VRP_OnAccessoryUpdated(playerid, slot, bool:equipped);

// Trocar e salvar skin do personagem
stock bool:VRP_SetCharacterSkin(playerid, skinId)
{
	if (!VRP_IsCharacterLoaded(playerid) || skinId < 0 || skinId > 311) return false;

	SetPlayerSkin(playerid, skinId);

	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_characters` SET `skin` = %d WHERE `id` = %d",
		skinId, VRP_GetCharacterID(playerid)
	);
	mysql_tquery(VRP_GetDatabase(), query);

	CallLocalFunction("VRP_OnSkinChanged", "dd", playerid, skinId);
	return true;
}

// Equipar e salvar acessório (boné, óculos, mochila, máscara, etc.)
stock bool:VRP_SetCharacterAccessory(playerid, slot, modelId, boneId, Float:fOffsetX = 0.0, Float:fOffsetY = 0.0, Float:fOffsetZ = 0.0, Float:fRotX = 0.0, Float:fRotY = 0.0, Float:fRotZ = 0.0, Float:fScaleX = 1.0, Float:fScaleY = 1.0, Float:fScaleZ = 1.0)
{
	if (!VRP_AreCharacterAccessoriesLoaded(playerid)) return false;
	if (slot < 0 || slot >= VRP_MAX_ATTACHED_ACCESSORIES) return false;

	PlayerAccessories[playerid][slot][accSlotUsed] = true;
	PlayerAccessories[playerid][slot][accModelId] = modelId;
	PlayerAccessories[playerid][slot][accBoneId] = boneId;
	PlayerAccessories[playerid][slot][accOffsetX] = fOffsetX;
	PlayerAccessories[playerid][slot][accOffsetY] = fOffsetY;
	PlayerAccessories[playerid][slot][accOffsetZ] = fOffsetZ;
	PlayerAccessories[playerid][slot][accRotX] = fRotX;
	PlayerAccessories[playerid][slot][accRotY] = fRotY;
	PlayerAccessories[playerid][slot][accRotZ] = fRotZ;
	PlayerAccessories[playerid][slot][accScaleX] = fScaleX;
	PlayerAccessories[playerid][slot][accScaleY] = fScaleY;
	PlayerAccessories[playerid][slot][accScaleZ] = fScaleZ;

	SetPlayerAttachedObject(playerid, slot, modelId, boneId, fOffsetX, fOffsetY, fOffsetZ, fRotX, fRotY, fRotZ, fScaleX, fScaleY, fScaleZ);

	new query[512];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"INSERT INTO `vrp_character_accessories` (`character_id`, `slot`, `model_id`, `bone_id`, `offset_x`, `offset_y`, `offset_z`, `rot_x`, `rot_y`, `rot_z`, `scale_x`, `scale_y`, `scale_z`) VALUES (%d, %d, %d, %d, %f, %f, %f, %f, %f, %f, %f, %f, %f) ON DUPLICATE KEY UPDATE `model_id` = %d, `bone_id` = %d, `offset_x` = %f, `offset_y` = %f, `offset_z` = %f, `rot_x` = %f, `rot_y` = %f, `rot_z` = %f, `scale_x` = %f, `scale_y` = %f, `scale_z` = %f",
		VRP_GetCharacterID(playerid), slot, modelId, boneId, fOffsetX, fOffsetY, fOffsetZ, fRotX, fRotY, fRotZ, fScaleX, fScaleY, fScaleZ,
		modelId, boneId, fOffsetX, fOffsetY, fOffsetZ, fRotX, fRotY, fRotZ, fScaleX, fScaleY, fScaleZ
	);
	mysql_tquery(VRP_GetDatabase(), query);

	CallLocalFunction("VRP_OnAccessoryUpdated", "ddb", playerid, slot, true);
	return true;
}

// Remover acessório
stock bool:VRP_RemoveCharacterAccessory(playerid, slot)
{
	if (!VRP_AreCharacterAccessoriesLoaded(playerid)) return false;
	if (slot < 0 || slot >= VRP_MAX_ATTACHED_ACCESSORIES || !PlayerAccessories[playerid][slot][accSlotUsed]) return false;

	PlayerAccessories[playerid][slot][accSlotUsed] = false;
	RemovePlayerAttachedObject(playerid, slot);

	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"DELETE FROM `vrp_character_accessories` WHERE `character_id` = %d AND `slot` = %d",
		VRP_GetCharacterID(playerid), slot
	);
	mysql_tquery(VRP_GetDatabase(), query);

	CallLocalFunction("VRP_OnAccessoryUpdated", "ddb", playerid, slot, false);
	return true;
}

// Reaplicar acessórios (útil após OnPlayerSpawn)
stock VRP_ReapplyCharacterAccessories(playerid)
{
	if (!VRP_AreCharacterAccessoriesLoaded(playerid)) return 0;
	for (new s = 0; s < VRP_MAX_ATTACHED_ACCESSORIES; s++)
	{
		if (PlayerAccessories[playerid][s][accSlotUsed])
		{
			SetPlayerAttachedObject(playerid, s,
				PlayerAccessories[playerid][s][accModelId],
				PlayerAccessories[playerid][s][accBoneId],
				PlayerAccessories[playerid][s][accOffsetX],
				PlayerAccessories[playerid][s][accOffsetY],
				PlayerAccessories[playerid][s][accOffsetZ],
				PlayerAccessories[playerid][s][accRotX],
				PlayerAccessories[playerid][s][accRotY],
				PlayerAccessories[playerid][s][accRotZ],
				PlayerAccessories[playerid][s][accScaleX],
				PlayerAccessories[playerid][s][accScaleY],
				PlayerAccessories[playerid][s][accScaleZ]
			);
		}
	}
}

hook VRP_OnCharacterLoaded(playerid, characterId)
{
	new query[192];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT * FROM `vrp_character_accessories` WHERE `character_id` = %d",
		characterId
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnAccLoaded", "ddd", playerid, VRP_GetPlayerSessionToken(playerid), characterId);
	return 1;
}

forward VRP_Internal_OnAccLoaded(playerid, sessionToken, characterId);
public VRP_Internal_OnAccLoaded(playerid, sessionToken, characterId)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId) return 0;

	for (new s = 0; s < VRP_MAX_ATTACHED_ACCESSORIES; s++)
	{
		PlayerAccessories[playerid][s][accSlotUsed] = false;
	}
	new rows = cache_num_rows();
	for (new i = 0; i < rows; i++)
	{
		new s;
		cache_get_value_name_int(i, "slot", s);
		if (s >= 0 && s < VRP_MAX_ATTACHED_ACCESSORIES)
		{
			PlayerAccessories[playerid][s][accSlotUsed] = true;
			cache_get_value_name_int(i, "model_id", PlayerAccessories[playerid][s][accModelId]);
			cache_get_value_name_int(i, "bone_id", PlayerAccessories[playerid][s][accBoneId]);
			cache_get_value_name_float(i, "offset_x", PlayerAccessories[playerid][s][accOffsetX]);
			cache_get_value_name_float(i, "offset_y", PlayerAccessories[playerid][s][accOffsetY]);
			cache_get_value_name_float(i, "offset_z", PlayerAccessories[playerid][s][accOffsetZ]);
			cache_get_value_name_float(i, "rot_x", PlayerAccessories[playerid][s][accRotX]);
			cache_get_value_name_float(i, "rot_y", PlayerAccessories[playerid][s][accRotY]);
			cache_get_value_name_float(i, "rot_z", PlayerAccessories[playerid][s][accRotZ]);
			cache_get_value_name_float(i, "scale_x", PlayerAccessories[playerid][s][accScaleX]);
			cache_get_value_name_float(i, "scale_y", PlayerAccessories[playerid][s][accScaleY]);
			cache_get_value_name_float(i, "scale_z", PlayerAccessories[playerid][s][accScaleZ]);
		}
	}
	PlayerAccessoriesLoaded[playerid] = true;
	VRP_ReapplyCharacterAccessories(playerid);
	CallLocalFunction("VRP_OnCharacterAccessoriesLoaded", "dd", playerid, characterId);
	return 1;
}

hook OnPlayerSpawn(playerid)
{
	if (VRP_IsCharacterLoaded(playerid))
	{
		VRP_ReapplyCharacterAccessories(playerid);
	}
	return 1;
}

hook OnPlayerConnect(playerid)
{
	for (new s = 0; s < VRP_MAX_ATTACHED_ACCESSORIES; s++)
	{
		PlayerAccessories[playerid][s][accSlotUsed] = false;
	}
	PlayerAccessoriesLoaded[playerid] = false;
	return 1;
}
