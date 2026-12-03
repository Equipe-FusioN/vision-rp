#if defined _vrp_status_included
	#endinput
#endif
#define _vrp_status_included

#include <YSI_Coding\y_hooks>

enum E_VRP_STATUS_DATA
{
	Float:statHunger,
	Float:statThirst,
	Float:statStress
};

static StatusData[MAX_PLAYERS][E_VRP_STATUS_DATA];
static bool:StatusDataLoaded[MAX_PLAYERS];

forward VRP_OnStatusSaved(playerid, characterId, bool:success);

// Callbacks Headless
forward VRP_OnStatusUpdated(playerid, Float:hunger, Float:thirst, Float:stress);
forward VRP_OnStatusLoaded(playerid, characterId);

stock bool:VRP_IsStatusLoaded(playerid)
{
	return (VRP_IsCharacterLoaded(playerid) && StatusDataLoaded[playerid]);
}
forward VRP_OnStatusCritical(playerid, const statusType[]); // "hunger", "thirst" ou "stress"

static stock Float:VRP_Internal_FloatClamp(Float:value, Float:minVal, Float:maxVal)
{
	if (value < minVal) return minVal;
	if (value > maxVal) return maxVal;
	return value;
}

// Getters e Setters
stock Float:VRP_GetHunger(playerid)
{
	if (!VRP_IsStatusLoaded(playerid)) return 0.0;
	return StatusData[playerid][statHunger];
}

stock Float:VRP_GetThirst(playerid)
{
	if (!VRP_IsStatusLoaded(playerid)) return 0.0;
	return StatusData[playerid][statThirst];
}

stock Float:VRP_GetStress(playerid)
{
	if (!VRP_IsStatusLoaded(playerid)) return 0.0;
	return StatusData[playerid][statStress];
}

stock VRP_SetHunger(playerid, Float:value)
{
	if (!VRP_IsCharacterLoaded(playerid) || !StatusDataLoaded[playerid]) return 0;
	StatusData[playerid][statHunger] = VRP_Internal_FloatClamp(value, 0.0, 100.0);
	CallLocalFunction("VRP_OnStatusUpdated", "dfff", playerid, StatusData[playerid][statHunger], StatusData[playerid][statThirst], StatusData[playerid][statStress]);
	if (StatusData[playerid][statHunger] <= 0.0) CallLocalFunction("VRP_OnStatusCritical", "ds", playerid, "hunger");
	return 1;
}

stock VRP_SetThirst(playerid, Float:value)
{
	if (!VRP_IsCharacterLoaded(playerid) || !StatusDataLoaded[playerid]) return 0;
	StatusData[playerid][statThirst] = VRP_Internal_FloatClamp(value, 0.0, 100.0);
	CallLocalFunction("VRP_OnStatusUpdated", "dfff", playerid, StatusData[playerid][statHunger], StatusData[playerid][statThirst], StatusData[playerid][statStress]);
	if (StatusData[playerid][statThirst] <= 0.0) CallLocalFunction("VRP_OnStatusCritical", "ds", playerid, "thirst");
	return 1;
}

stock VRP_SetStress(playerid, Float:value)
{
	if (!VRP_IsCharacterLoaded(playerid) || !StatusDataLoaded[playerid]) return 0;
	StatusData[playerid][statStress] = VRP_Internal_FloatClamp(value, 0.0, 100.0);
	CallLocalFunction("VRP_OnStatusUpdated", "dfff", playerid, StatusData[playerid][statHunger], StatusData[playerid][statThirst], StatusData[playerid][statStress]);
	if (StatusData[playerid][statStress] >= 100.0) CallLocalFunction("VRP_OnStatusCritical", "ds", playerid, "stress");
	return 1;
}

ptask VRP_StatusDecayTask[VRP_STATUS_TICK_INTERVAL](playerid)
{
	if (!VRP_IsCharacterLoaded(playerid) || !StatusDataLoaded[playerid]) return;

	VRP_SetHunger(playerid, StatusData[playerid][statHunger] - 0.5);
	VRP_SetThirst(playerid, StatusData[playerid][statThirst] - 0.8);
}

hook VRP_OnCharacterLoaded(playerid, characterId)
{
	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT `hunger`, `thirst`, `stress` FROM `vrp_characters` WHERE `id` = %d LIMIT 1",
		characterId
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnStatusLoaded", "ddd",
		playerid, VRP_GetPlayerSessionToken(playerid), characterId
	);
	return 1;
}

forward VRP_Internal_OnStatusLoaded(playerid, sessionToken, characterId);
public VRP_Internal_OnStatusLoaded(playerid, sessionToken, characterId)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId
		|| cache_num_rows() == 0) return 0;

	cache_get_value_name_float(0, "hunger", StatusData[playerid][statHunger]);
	cache_get_value_name_float(0, "thirst", StatusData[playerid][statThirst]);
	cache_get_value_name_float(0, "stress", StatusData[playerid][statStress]);
	StatusDataLoaded[playerid] = true;
	CallLocalFunction("VRP_OnStatusLoaded", "dd", playerid, characterId);

	CallLocalFunction("VRP_OnStatusUpdated", "dfff", playerid, StatusData[playerid][statHunger], StatusData[playerid][statThirst], StatusData[playerid][statStress]);
	return 1;
}

hook VRP_OnCharSaveQueue(playerid, characterId)
{
	if (!StatusDataLoaded[playerid]) return 1;

	new query[224];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_characters` SET `hunger` = %f, `thirst` = %f, `stress` = %f WHERE `id` = %d",
		StatusData[playerid][statHunger], StatusData[playerid][statThirst], StatusData[playerid][statStress], characterId
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnStatusSaved", "ddd",
		playerid, VRP_GetPlayerSessionToken(playerid), characterId);
	return 1;
}

forward VRP_Internal_OnStatusSaved(playerid, sessionToken, characterId);
public VRP_Internal_OnStatusSaved(playerid, sessionToken, characterId)
{
	new bool:success = (mysql_errno(VRP_GetDatabase()) == 0);
	if (VRP_IsPlayerSessionValid(playerid, sessionToken)
		&& VRP_IsCharacterLoaded(playerid) && VRP_GetCharacterID(playerid) == characterId)
	{
		CallLocalFunction("VRP_OnStatusSaved", "ddd", playerid, characterId, success);
	}
	return success;
}

hook OnPlayerConnect(playerid)
{
	StatusData[playerid][statHunger] = 100.0;
	StatusData[playerid][statThirst] = 100.0;
	StatusData[playerid][statStress] = 0.0;
	StatusDataLoaded[playerid] = false;
	return 1;
}
