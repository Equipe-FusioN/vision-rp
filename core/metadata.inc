#if defined _vrp_metadata_included
	#endinput
#endif
#define _vrp_metadata_included

#include <YSI_Coding\y_hooks>

#define VRP_MAX_METADATA_KEYS   (32)
#define VRP_MAX_META_KEY_LEN    (32)
#define VRP_MAX_META_VAL_LEN    (128)

enum E_VRP_META_ENTRY
{
	bool:metaUsed,
	metaKey[VRP_MAX_META_KEY_LEN],
	metaValue[VRP_MAX_META_VAL_LEN]
};

static CharacterMetadata[MAX_PLAYERS][VRP_MAX_METADATA_KEYS][E_VRP_META_ENTRY];
static bool:MetadataLoaded[MAX_PLAYERS];
static bool:MetadataMutationPending[MAX_PLAYERS];

forward VRP_OnMetadataMutationResult(playerid, const key[], bool:success);

forward VRP_OnMetadataLoaded(playerid, characterId);

stock bool:VRP_IsMetadataLoaded(playerid)
{
	return (VRP_IsCharacterLoaded(playerid) && MetadataLoaded[playerid]);
}

stock bool:VRP_SetMetadata(playerid, const key[], const value[])
{
	if (!VRP_IsMetadataLoaded(playerid) || MetadataMutationPending[playerid] || !strlen(key)
		|| strlen(key) >= VRP_MAX_META_KEY_LEN
		|| strlen(value) >= VRP_MAX_META_VAL_LEN) return false;

	new freeSlot = -1;
	for (new i = 0; i < VRP_MAX_METADATA_KEYS; i++)
	{
		if (CharacterMetadata[playerid][i][metaUsed])
		{
			if (!strcmp(CharacterMetadata[playerid][i][metaKey], key, false))
			{
				new oldValue[VRP_MAX_META_VAL_LEN];
				format(oldValue, sizeof(oldValue), "%s", CharacterMetadata[playerid][i][metaValue]);
				format(CharacterMetadata[playerid][i][metaValue], VRP_MAX_META_VAL_LEN, "%s", value);
				VRP_Internal_SaveMetaKey(playerid, i, true, key, value, oldValue);
				return true;
			}
		}
		else if (freeSlot == -1)
		{
			freeSlot = i;
		}
	}

	if (freeSlot != -1)
	{
		CharacterMetadata[playerid][freeSlot][metaUsed] = true;
		format(CharacterMetadata[playerid][freeSlot][metaKey], VRP_MAX_META_KEY_LEN, "%s", key);
		format(CharacterMetadata[playerid][freeSlot][metaValue], VRP_MAX_META_VAL_LEN, "%s", value);
		VRP_Internal_SaveMetaKey(playerid, freeSlot, false, key, value, "");
		return true;
	}
	return false;
}

stock bool:VRP_GetMetadata(playerid, const key[], dest[], len = sizeof(dest))
{
	if (!VRP_IsMetadataLoaded(playerid)) return false;

	for (new i = 0; i < VRP_MAX_METADATA_KEYS; i++)
	{
		if (CharacterMetadata[playerid][i][metaUsed] && !strcmp(CharacterMetadata[playerid][i][metaKey], key, false))
		{
			format(dest, len, "%s", CharacterMetadata[playerid][i][metaValue]);
			return true;
		}
	}
	return false;
}

stock VRP_SetMetadataInt(playerid, const key[], value)
{
	new str[16];
	valstr(str, value);
	return VRP_SetMetadata(playerid, key, str);
}

stock VRP_GetMetadataInt(playerid, const key[], defaultValue = 0)
{
	new str[16];
	if (VRP_GetMetadata(playerid, key, str, sizeof(str)))
	{
		return strval(str);
	}
	return defaultValue;
}

static stock VRP_Internal_SaveMetaKey(playerid, slot, bool:oldUsed, const key[], const value[], const oldValue[])
{
	MetadataMutationPending[playerid] = true;
	new query[896];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"INSERT INTO `vrp_character_metadata` (`character_id`, `meta_key`, `meta_value`) VALUES (%d, '%e', '%e') ON DUPLICATE KEY UPDATE `meta_value` = '%e'",
		VRP_GetCharacterID(playerid), key, value, value
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnMetaSaved", "dddddsss",
		playerid, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid),
		slot, oldUsed, key, value, oldValue);
}

forward VRP_Internal_OnMetaSaved(playerid, sessionToken, characterId, slot, bool:oldUsed, const key[], const value[], const oldValue[]);
public VRP_Internal_OnMetaSaved(playerid, sessionToken, characterId, slot, bool:oldUsed, const key[], const value[], const oldValue[])
{
	new bool:success = (mysql_errno(VRP_GetDatabase()) == 0);
	if (VRP_IsPlayerSessionValid(playerid, sessionToken)
		&& VRP_IsCharacterLoaded(playerid) && VRP_GetCharacterID(playerid) == characterId)
	{
		MetadataMutationPending[playerid] = false;
		if (!success && slot >= 0 && slot < VRP_MAX_METADATA_KEYS)
		{
			if (oldUsed)
				format(CharacterMetadata[playerid][slot][metaValue], VRP_MAX_META_VAL_LEN, "%s", oldValue);
			else
			{
				CharacterMetadata[playerid][slot][metaUsed] = false;
				CharacterMetadata[playerid][slot][metaKey][0] = '\0';
				CharacterMetadata[playerid][slot][metaValue][0] = '\0';
			}
		}
		CallLocalFunction("VRP_OnMetadataMutationResult", "dsb", playerid, key, success);
	}
	return success;
}

hook VRP_OnCharacterLoaded(playerid, characterId)
{
	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT `meta_key`, `meta_value` FROM `vrp_character_metadata` WHERE `character_id` = %d LIMIT %d",
		characterId, VRP_MAX_METADATA_KEYS
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnMetaLoaded", "ddd",
		playerid, VRP_GetPlayerSessionToken(playerid), characterId
	);
	return 1;
}

forward VRP_Internal_OnMetaLoaded(playerid, sessionToken, characterId);
public VRP_Internal_OnMetaLoaded(playerid, sessionToken, characterId)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId) return 0;

	new rows = cache_num_rows();
	for (new i = 0; i < rows && i < VRP_MAX_METADATA_KEYS; i++)
	{
		CharacterMetadata[playerid][i][metaUsed] = true;
		cache_get_value_name(i, "meta_key", CharacterMetadata[playerid][i][metaKey], VRP_MAX_META_KEY_LEN);
		cache_get_value_name(i, "meta_value", CharacterMetadata[playerid][i][metaValue], VRP_MAX_META_VAL_LEN);
	}
	MetadataLoaded[playerid] = true;
	CallLocalFunction("VRP_OnMetadataLoaded", "dd", playerid, characterId);
	return 1;
}

hook OnPlayerConnect(playerid)
{
	for (new i = 0; i < VRP_MAX_METADATA_KEYS; i++)
	{
		CharacterMetadata[playerid][i][metaUsed] = false;
	}
	MetadataLoaded[playerid] = false;
	MetadataMutationPending[playerid] = false;
	return 1;
}
