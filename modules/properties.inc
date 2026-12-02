#if defined _vrp_properties_included
	#endinput
#endif
#define _vrp_properties_included

#include <YSI_Coding\y_hooks>

enum E_VRP_PROPERTY_DATA
{
	propDbID,
	propOwnerCharID,
	propName[48],
	propPrice,
	propSafeCash,
	Float:propExtX,
	Float:propExtY,
	Float:propExtZ,
	Float:propIntX,
	Float:propIntY,
	Float:propIntZ,
	propInterior,
	propVW,
	bool:propLocked
};

static PropertyData[VRP_MAX_PROPERTIES][E_VRP_PROPERTY_DATA];
new Iterator:VRP_Properties<VRP_MAX_PROPERTIES>;

// Callbacks Headless
forward VRP_OnPropertiesLoaded(count);
forward VRP_OnPropertyPurchased(playerid, propId);
forward VRP_OnPropertyLockChanged(propId, bool:locked);

stock VRP_LoadAllProperties()
{
	mysql_tquery(VRP_GetDatabase(), "SELECT * FROM `vrp_properties`", "VRP_Internal_OnPropsLoaded");
}

forward VRP_Internal_OnPropsLoaded();
public VRP_Internal_OnPropsLoaded()
{
	new rows = cache_num_rows();
	for (new i = 0; i < rows && i < VRP_MAX_PROPERTIES; i++)
	{
		cache_get_value_name_int(i, "id", PropertyData[i][propDbID]);
		cache_get_value_name_int(i, "owner_char_id", PropertyData[i][propOwnerCharID]);
		cache_get_value_name(i, "name", PropertyData[i][propName], 48);
		cache_get_value_name_int(i, "price", PropertyData[i][propPrice]);
		cache_get_value_name_int(i, "safe_cash", PropertyData[i][propSafeCash]);
		cache_get_value_name_float(i, "ext_x", PropertyData[i][propExtX]);
		cache_get_value_name_float(i, "ext_y", PropertyData[i][propExtY]);
		cache_get_value_name_float(i, "ext_z", PropertyData[i][propExtZ]);
		cache_get_value_name_float(i, "int_x", PropertyData[i][propIntX]);
		cache_get_value_name_float(i, "int_y", PropertyData[i][propIntY]);
		cache_get_value_name_float(i, "int_z", PropertyData[i][propIntZ]);
		cache_get_value_name_int(i, "interior", PropertyData[i][propInterior]);
		cache_get_value_name_int(i, "vw", PropertyData[i][propVW]);
		PropertyData[i][propLocked] = true;

		Iter_Add(VRP_Properties, i);
	}
	CallLocalFunction("VRP_OnPropertiesLoaded", "d", rows);
	return 1;
}

stock VRP_GetPlayerNearestProperty(playerid, Float:range = 2.0, &bool:isExit = false)
{
	new vw = GetPlayerVirtualWorld(playerid);
	new interior = GetPlayerInterior(playerid);

	foreach (new i : VRP_Properties)
	{
		if (vw == 0 && interior == 0 && IsPlayerInRangeOfPoint(playerid, range, PropertyData[i][propExtX], PropertyData[i][propExtY], PropertyData[i][propExtZ]))
		{
			isExit = false;
			return i;
		}
		if (vw == PropertyData[i][propVW] && interior == PropertyData[i][propInterior] && IsPlayerInRangeOfPoint(playerid, range, PropertyData[i][propIntX], PropertyData[i][propIntY], PropertyData[i][propIntZ]))
		{
			isExit = true;
			return i;
		}
	}
	return -1;
}

stock bool:VRP_EnterProperty(playerid, propId)
{
	if (!Iter_Contains(VRP_Properties, propId) || PropertyData[propId][propLocked]) return false;

	SetPlayerInterior(playerid, PropertyData[propId][propInterior]);
	SetPlayerVirtualWorld(playerid, PropertyData[propId][propVW]);
	SetPlayerPos(playerid, PropertyData[propId][propIntX], PropertyData[propId][propIntY], PropertyData[propId][propIntZ]);
	return true;
}

stock bool:VRP_ExitProperty(playerid, propId)
{
	if (!Iter_Contains(VRP_Properties, propId) || PropertyData[propId][propLocked]) return false;

	SetPlayerInterior(playerid, 0);
	SetPlayerVirtualWorld(playerid, 0);
	SetPlayerPos(playerid, PropertyData[propId][propExtX], PropertyData[propId][propExtY], PropertyData[propId][propExtZ]);
	return true;
}

stock bool:VRP_BuyProperty(playerid, propId)
{
	if (!Iter_Contains(VRP_Properties, propId) || PropertyData[propId][propOwnerCharID] != 0) return false;
	if (!VRP_TakeBank(playerid, PropertyData[propId][propPrice], "Property Purchase")) return false;

	PropertyData[propId][propOwnerCharID] = VRP_GetCharacterID(playerid);

	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_properties` SET `owner_char_id` = %d WHERE `id` = %d",
		PropertyData[propId][propOwnerCharID], PropertyData[propId][propDbID]
	);
	mysql_tquery(VRP_GetDatabase(), query);

	CallLocalFunction("VRP_OnPropertyPurchased", "dd", playerid, propId);
	return true;
}

stock bool:VRP_TogglePropertyLock(playerid, propId)
{
	if (!Iter_Contains(VRP_Properties, propId)) return false;
	if (PropertyData[propId][propOwnerCharID] != VRP_GetCharacterID(playerid)) return false;

	PropertyData[propId][propLocked] = !PropertyData[propId][propLocked];
	CallLocalFunction("VRP_OnPropertyLockChanged", "db", propId, PropertyData[propId][propLocked]);
	return true;
}

hook OnGameModeInit()
{
	VRP_LoadAllProperties();
	return 1;
}
