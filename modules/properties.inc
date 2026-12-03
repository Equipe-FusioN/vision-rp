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

enum E_VRP_PROP_STORAGE_SLOT
{
	bool:pSlotUsed,
	pSlotItemName[32],
	pSlotAmount,
	pSlotMetadata[128]
};

static PropertyData[VRP_MAX_PROPERTIES][E_VRP_PROPERTY_DATA];
static PropertyStorage[VRP_MAX_PROPERTIES][VRP_PROPERTY_STORAGE_SLOTS][E_VRP_PROP_STORAGE_SLOT];
static bool:PropertyStorageLoaded[VRP_MAX_PROPERTIES];
static bool:PropertyStorageMutationPending[VRP_MAX_PROPERTIES];
static bool:VRP_PropertiesLoaded;
static PropertyLoadToken;
new Iterator:VRP_Properties<VRP_MAX_PROPERTIES>;

forward VRP_OnPropertyStorageLoaded(propId);
stock bool:VRP_ArePropertiesLoaded()
{
	return VRP_PropertiesLoaded;
}

stock bool:VRP_IsPropertyStorageLoaded(propId)
{
	return (VRP_PropertiesLoaded && propId >= 0 && propId < VRP_MAX_PROPERTIES
		&& Iter_Contains(VRP_Properties, propId) && PropertyStorageLoaded[propId]);
}

// Callbacks Headless
forward VRP_OnPropertiesLoaded(count);
forward VRP_OnPropertyPurchased(playerid, propId);
forward VRP_OnPropertyPurchaseResult(playerid, propId, bool:success);
forward VRP_OnPropertySafeCashChanged(playerid, propId, amount, bool:deposit, bool:success);
forward VRP_OnPropertyLockChanged(propId, bool:locked);
forward VRP_OnPropertyStorageUpdated(propId);
forward VRP_OnPropertyStorageMutationResult(propId, slot, bool:success);

stock VRP_LoadAllProperties()
{
	VRP_PropertiesLoaded = false;
	PropertyLoadToken++;
	if (PropertyLoadToken <= 0) PropertyLoadToken = 1;

	for (new i = 0; i < VRP_MAX_PROPERTIES; i++)
	{
		if (Iter_Contains(VRP_Properties, i)) Iter_Remove(VRP_Properties, i);
		PropertyStorageLoaded[i] = false;
		for (new slot = 0; slot < VRP_PROPERTY_STORAGE_SLOTS; slot++)
		{
			PropertyStorage[i][slot][pSlotUsed] = false;
		}
	}
	mysql_tquery(VRP_GetDatabase(), "SELECT * FROM `vrp_properties`", "VRP_Internal_OnPropsLoaded", "d", PropertyLoadToken);
}

forward VRP_Internal_OnPropsLoaded(loadToken);
public VRP_Internal_OnPropsLoaded(loadToken)
{
	if (loadToken != PropertyLoadToken) return 0;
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

		PropertyStorageLoaded[i] = false;

		// Carrega os itens do baú da propriedade
		new query[160];
		mysql_format(VRP_GetDatabase(), query, sizeof(query),
			"SELECT `slot`, `item_name`, `amount`, `metadata` FROM `vrp_property_storage` WHERE `property_id` = %d",
			PropertyData[i][propDbID]
		);
		mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnPropStorageLoad", "ddd",
			i, loadToken, PropertyData[i][propDbID]);
	}
	VRP_PropertiesLoaded = true;
	CallLocalFunction("VRP_OnPropertiesLoaded", "d", rows);
	return 1;
}

forward VRP_Internal_OnPropStorageLoad(propId, loadToken, propertyDbId);
public VRP_Internal_OnPropStorageLoad(propId, loadToken, propertyDbId)
{
	if (loadToken != PropertyLoadToken || propId < 0 || propId >= VRP_MAX_PROPERTIES
		|| !Iter_Contains(VRP_Properties, propId)
		|| PropertyData[propId][propDbID] != propertyDbId) return 0;
	new rows = cache_num_rows();
	for (new i = 0; i < rows; i++)
	{
		new slot;
		cache_get_value_name_int(i, "slot", slot);
		if (slot >= 0 && slot < VRP_PROPERTY_STORAGE_SLOTS)
		{
			PropertyStorage[propId][slot][pSlotUsed] = true;
			cache_get_value_name(i, "item_name", PropertyStorage[propId][slot][pSlotItemName], 32);
			cache_get_value_name_int(i, "amount", PropertyStorage[propId][slot][pSlotAmount]);
			cache_get_value_name(i, "metadata", PropertyStorage[propId][slot][pSlotMetadata], 128);
		}
	}
	PropertyStorageLoaded[propId] = true;
	CallLocalFunction("VRP_OnPropertyStorageLoaded", "d", propId);
	return 1;
}

stock VRP_GetPlayerNearestProperty(playerid, Float:range = 2.0, &bool:isExit = false)
{
	if (!IsPlayerConnected(playerid) || !VRP_ArePropertiesLoaded()) return -1;

	new vw = GetPlayerVirtualWorld(playerid);
	new interior = GetPlayerInterior(playerid);
	new nearestProperty = -1;
	new bool:nearestIsExit = false;
	new Float:nearestDistance = 999999.0;

	foreach (new i : VRP_Properties)
	{
		if (vw == 0 && interior == 0
			&& IsPlayerInRangeOfPoint(playerid, range, PropertyData[i][propExtX], PropertyData[i][propExtY], PropertyData[i][propExtZ]))
		{
			new Float:distance = GetPlayerDistanceFromPoint(playerid,
				PropertyData[i][propExtX], PropertyData[i][propExtY], PropertyData[i][propExtZ]);
			if (distance < nearestDistance)
			{
				nearestDistance = distance;
				nearestProperty = i;
				nearestIsExit = false;
			}
		}
		if (vw == PropertyData[i][propVW] && interior == PropertyData[i][propInterior]
			&& IsPlayerInRangeOfPoint(playerid, range, PropertyData[i][propIntX], PropertyData[i][propIntY], PropertyData[i][propIntZ]))
		{
			new Float:distance = GetPlayerDistanceFromPoint(playerid,
				PropertyData[i][propIntX], PropertyData[i][propIntY], PropertyData[i][propIntZ]);
			if (distance < nearestDistance)
			{
				nearestDistance = distance;
				nearestProperty = i;
				nearestIsExit = true;
			}
		}
	}
	isExit = nearestIsExit;
	return nearestProperty;
}

stock bool:VRP_EnterProperty(playerid, propId)
{
	if (!VRP_IsCharacterLoaded(playerid) || !VRP_ArePropertiesLoaded()
		|| !Iter_Contains(VRP_Properties, propId) || PropertyData[propId][propLocked]) return false;

	SetPlayerInterior(playerid, PropertyData[propId][propInterior]);
	SetPlayerVirtualWorld(playerid, PropertyData[propId][propVW]);
	SetPlayerPos(playerid, PropertyData[propId][propIntX], PropertyData[propId][propIntY], PropertyData[propId][propIntZ]);
	return true;
}

stock bool:VRP_ExitProperty(playerid, propId)
{
	if (!VRP_IsCharacterLoaded(playerid) || !VRP_ArePropertiesLoaded()
		|| !Iter_Contains(VRP_Properties, propId) || PropertyData[propId][propLocked]) return false;

	SetPlayerInterior(playerid, 0);
	SetPlayerVirtualWorld(playerid, 0);
	SetPlayerPos(playerid, PropertyData[propId][propExtX], PropertyData[propId][propExtY], PropertyData[propId][propExtZ]);
	return true;
}

stock bool:VRP_BuyProperty(playerid, propId)
{
	if (!VRP_IsEconomyLoaded(playerid) || !VRP_ArePropertiesLoaded()
		|| !Iter_Contains(VRP_Properties, propId)
		|| PropertyData[propId][propOwnerCharID] != 0) return false;

	new query[384];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_properties` AS p "
		"INNER JOIN `vrp_characters` AS c ON c.`id` = %d "
		"SET p.`owner_char_id` = c.`id`, c.`bank` = c.`bank` - p.`price` "
		"WHERE p.`id` = %d AND p.`owner_char_id` = 0 AND c.`bank` >= p.`price`",
		VRP_GetCharacterID(playerid), PropertyData[propId][propDbID]
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnPropertyBuyUpdated", "dddd",
		playerid, propId, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid)
	);
	return true;
}

forward VRP_Internal_OnPropertyBuyUpdated(playerid, propId, sessionToken, characterId);
public VRP_Internal_OnPropertyBuyUpdated(playerid, propId, sessionToken, characterId)
{
	if (cache_affected_rows() <= 0)
	{
		if (VRP_IsPlayerSessionValid(playerid, sessionToken))
			CallLocalFunction("VRP_OnPropertyPurchaseResult", "ddd", playerid, propId, 0);
		return 0;
	}
	if (propId < 0 || propId >= VRP_MAX_PROPERTIES || !Iter_Contains(VRP_Properties, propId)) return 0;

	new query[192];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT p.`price`, c.`bank` FROM `vrp_properties` AS p "
		"INNER JOIN `vrp_characters` AS c ON c.`id` = p.`owner_char_id` "
		"WHERE p.`id` = %d AND p.`owner_char_id` = %d LIMIT 1",
		PropertyData[propId][propDbID], characterId
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnPropertyBuyFetched", "dddd",
		playerid, propId, sessionToken, characterId
	);
	return 1;
}

forward VRP_Internal_OnPropertyBuyFetched(playerid, propId, sessionToken, characterId);
public VRP_Internal_OnPropertyBuyFetched(playerid, propId, sessionToken, characterId)
{
	if (cache_num_rows() == 0 || propId < 0 || propId >= VRP_MAX_PROPERTIES)
	{
		if (VRP_IsPlayerSessionValid(playerid, sessionToken))
			CallLocalFunction("VRP_OnPropertyPurchaseResult", "ddd", playerid, propId, 0);
		return 0;
	}

	new price, newBank;
	cache_get_value_name_int(0, "price", price);
	cache_get_value_name_int(0, "bank", newBank);
	PropertyData[propId][propOwnerCharID] = characterId;

	new query[256];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"INSERT INTO `vrp_bank_transactions` (`character_id`, `type`, `amount`, `description`) "
		"VALUES (%d, 'debit', %d, 'Property Purchase')",
		characterId, price
	);
	mysql_tquery(VRP_GetDatabase(), query);

	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId
		|| !VRP_IsEconomyLoaded(playerid)) return 1;

	VRP_ApplyBankBalanceUpdate(playerid, newBank, "Property Purchase");
	CallLocalFunction("VRP_OnPropertyPurchased", "dd", playerid, propId);
	CallLocalFunction("VRP_OnPropertyPurchaseResult", "ddd", playerid, propId, 1);
	return 1;
}

stock bool:VRP_TogglePropertyLock(playerid, propId)
{
	if (!VRP_IsCharacterLoaded(playerid) || !VRP_ArePropertiesLoaded()
		|| !Iter_Contains(VRP_Properties, propId)) return false;
	if (PropertyData[propId][propOwnerCharID] != VRP_GetCharacterID(playerid)) return false;

	PropertyData[propId][propLocked] = !PropertyData[propId][propLocked];
	CallLocalFunction("VRP_OnPropertyLockChanged", "db", propId, PropertyData[propId][propLocked]);
	return true;
}

// Cofre Financeiro da Propriedade
stock VRP_GetPropertySafeCash(propId)
{
	if (!VRP_ArePropertiesLoaded() || !Iter_Contains(VRP_Properties, propId)) return 0;
	return PropertyData[propId][propSafeCash];
}

stock bool:VRP_DepositPropertySafe(playerid, propId, amount)
{
	return VRP_Internal_ChangePropertySafeCash(playerid, propId, amount, true);
}

stock bool:VRP_WithdrawPropertySafe(playerid, propId, amount)
{
	return VRP_Internal_ChangePropertySafeCash(playerid, propId, amount, false);
}

static stock bool:VRP_Internal_ChangePropertySafeCash(playerid, propId, amount, bool:deposit)
{
	if (!VRP_IsEconomyLoaded(playerid) || !VRP_ArePropertiesLoaded()
		|| !Iter_Contains(VRP_Properties, propId) || amount <= 0) return false;

	new characterId = VRP_GetCharacterID(playerid);
	if (PropertyData[propId][propOwnerCharID] != characterId) return false;

	new query[512];
	if (deposit)
	{
		mysql_format(VRP_GetDatabase(), query, sizeof(query),
			"UPDATE `vrp_properties` AS p "
			"INNER JOIN `vrp_characters` AS c ON c.`id` = %d "
			"SET p.`safe_cash` = p.`safe_cash` + %d, c.`cash` = c.`cash` - %d "
			"WHERE p.`id` = %d AND p.`owner_char_id` = %d AND c.`cash` >= %d",
			characterId, amount, amount, PropertyData[propId][propDbID], characterId, amount
		);
	}
	else
	{
		mysql_format(VRP_GetDatabase(), query, sizeof(query),
			"UPDATE `vrp_properties` AS p "
			"INNER JOIN `vrp_characters` AS c ON c.`id` = %d "
			"SET p.`safe_cash` = p.`safe_cash` - %d, c.`cash` = c.`cash` + %d "
			"WHERE p.`id` = %d AND p.`owner_char_id` = %d AND p.`safe_cash` >= %d",
			characterId, amount, amount, PropertyData[propId][propDbID], characterId, amount
		);
	}

	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnPropertySafeCashUpdated", "ddddddd",
		playerid, propId, VRP_GetPlayerSessionToken(playerid), characterId, amount, deposit, PropertyData[propId][propDbID]
	);
	return true;
}

forward VRP_Internal_OnPropertySafeCashUpdated(playerid, propId, sessionToken, characterId, amount, deposit, propertyDbId);
public VRP_Internal_OnPropertySafeCashUpdated(playerid, propId, sessionToken, characterId, amount, deposit, propertyDbId)
{
	if (cache_affected_rows() <= 0)
	{
		if (VRP_IsPlayerSessionValid(playerid, sessionToken))
			CallLocalFunction("VRP_OnPropertySafeCashChanged", "ddddd", playerid, propId, amount, deposit, 0);
		return 0;
	}

	new query[192];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT p.`safe_cash`, c.`cash` FROM `vrp_properties` AS p "
		"INNER JOIN `vrp_characters` AS c ON c.`id` = p.`owner_char_id` "
		"WHERE p.`id` = %d AND p.`owner_char_id` = %d LIMIT 1",
		propertyDbId, characterId
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnPropertySafeCashFetched", "dddddddd",
		playerid, propId, sessionToken, characterId, amount, deposit, propertyDbId, 1
	);
	return 1;
}

forward VRP_Internal_OnPropertySafeCashFetched(playerid, propId, sessionToken, characterId, amount, deposit, propertyDbId, success);
public VRP_Internal_OnPropertySafeCashFetched(playerid, propId, sessionToken, characterId, amount, deposit, propertyDbId, success)
{
	if (cache_num_rows() == 0) return 0;

	new safeCash, newCash;
	cache_get_value_name_int(0, "safe_cash", safeCash);
	cache_get_value_name_int(0, "cash", newCash);

	if (propId >= 0 && propId < VRP_MAX_PROPERTIES
		&& Iter_Contains(VRP_Properties, propId)
		&& PropertyData[propId][propDbID] == propertyDbId)
	{
		PropertyData[propId][propSafeCash] = safeCash;
	}

	if (VRP_IsPlayerSessionValid(playerid, sessionToken)
		&& VRP_IsCharacterLoaded(playerid)
		&& VRP_GetCharacterID(playerid) == characterId
		&& VRP_IsEconomyLoaded(playerid))
	{
		if (deposit)
			VRP_ApplyCashBalanceUpdate(playerid, newCash, "Property Safe Deposit");
		else
			VRP_ApplyCashBalanceUpdate(playerid, newCash, "Property Safe Withdraw");
		CallLocalFunction("VRP_OnPropertySafeCashChanged", "ddddd", playerid, propId, amount, deposit, success);
	}
	return 1;
}

// Baú de Itens da Propriedade
stock bool:VRP_PutItemInPropertyStorage(playerid, propId, const itemName[], amount = 1, const metadata[] = "")
{
	if (!VRP_IsCharacterLoaded(playerid) || !VRP_IsPropertyStorageLoaded(propId)
		|| PropertyStorageMutationPending[propId] || amount <= 0
		|| VRP_GetItemIdByName(itemName) == -1 || strlen(itemName) >= 32
		|| strlen(metadata) >= 128) return false;
	if (PropertyData[propId][propOwnerCharID] != VRP_GetCharacterID(playerid)) return false;

	for (new i = 0; i < VRP_PROPERTY_STORAGE_SLOTS; i++)
	{
		if (!PropertyStorage[propId][i][pSlotUsed])
		{
			PropertyStorage[propId][i][pSlotUsed] = true;
			format(PropertyStorage[propId][i][pSlotItemName], 32, "%s", itemName);
			PropertyStorage[propId][i][pSlotAmount] = amount;
			format(PropertyStorage[propId][i][pSlotMetadata], 128, "%s", metadata);
			new query[512];
			mysql_format(VRP_GetDatabase(), query, sizeof(query),
				"INSERT INTO `vrp_property_storage` (`property_id`, `slot`, `item_name`, `amount`, `metadata`) VALUES (%d, %d, '%e', %d, '%e')",
				PropertyData[propId][propDbID], i, itemName, amount, metadata);
			PropertyStorageMutationPending[propId] = true;
			mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnPropertyStoragePutSaved", "dddss",
				PropertyData[propId][propDbID], i, amount, itemName, metadata);
			return true;
		}
	}
	return false;
}

forward VRP_Internal_OnPropertyStoragePutSaved(propertyDbId, slot, amount, const itemName[], const metadata[]);
public VRP_Internal_OnPropertyStoragePutSaved(propertyDbId, slot, amount, const itemName[], const metadata[])
{
	new bool:success = (cache_affected_rows() > 0);
	foreach (new i : VRP_Properties)
	{
		if (PropertyData[i][propDbID] != propertyDbId) continue;
		PropertyStorageMutationPending[i] = false;
		CallLocalFunction("VRP_OnPropertyStorageMutationResult", "ddd", i, slot, success);
		if (!success && slot >= 0 && slot < VRP_PROPERTY_STORAGE_SLOTS)
			PropertyStorage[i][slot][pSlotUsed] = false;
		if (success) CallLocalFunction("VRP_OnPropertyStorageUpdated", "d", i);
		return success;
	}
	return success;
}

// Retira itens em uma transação InnoDB: baú e inventário são alterados juntos.
stock bool:VRP_TakeItemFromPropertyStorage(playerid, propId, slot, amount = 1)
{
	if (!VRP_IsCharacterLoaded(playerid) || !VRP_IsPropertyStorageLoaded(propId)
		|| PropertyStorageMutationPending[propId] || amount <= 0
		|| slot < 0 || slot >= VRP_PROPERTY_STORAGE_SLOTS
		|| !PropertyStorage[propId][slot][pSlotUsed]
		|| PropertyStorage[propId][slot][pSlotAmount] < amount) return false;
	if (PropertyData[propId][propOwnerCharID] != VRP_GetCharacterID(playerid)) return false;

	new itemName[32], metadata[128], inventorySlot, bool:merge;
	format(itemName, sizeof(itemName), "%s", PropertyStorage[propId][slot][pSlotItemName]);
	format(metadata, sizeof(metadata), "%s", PropertyStorage[propId][slot][pSlotMetadata]);
	if (!VRP_Internal_BeginExternalItemTransfer(playerid, itemName, amount, metadata, inventorySlot, merge))
		return false;

	PropertyStorageMutationPending[propId] = true;
	new query[256];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"CALL \`vrp_take_property_item\`(%d, %d, %d, %d, %d, %d)",
		VRP_GetCharacterID(playerid), PropertyData[propId][propDbID], slot, amount, inventorySlot, merge);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnPropertyItemTaken", "dddddddddss",
		playerid, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid),
		propId, PropertyData[propId][propDbID], slot, amount, inventorySlot, merge, itemName, metadata);
	return true;
}

forward VRP_Internal_OnPropertyItemTaken(playerid, sessionToken, characterId, propId, propertyDbId, propertySlot, amount, inventorySlot, bool:merge, const itemName[], const metadata[]);
public VRP_Internal_OnPropertyItemTaken(playerid, sessionToken, characterId, propId, propertyDbId, propertySlot, amount, inventorySlot, bool:merge, const itemName[], const metadata[])
{
	new successValue;
	new bool:success = (cache_errno() == 0 && cache_num_rows() > 0);
	if (success)
	{
		cache_get_value_name_int(0, "success", successValue);
		success = (successValue == 1);
	}

	if (propId >= 0 && propId < VRP_MAX_PROPERTIES
		&& Iter_Contains(VRP_Properties, propId)
		&& PropertyData[propId][propDbID] == propertyDbId)
	{
		PropertyStorageMutationPending[propId] = false;
		if (success && propertySlot >= 0 && propertySlot < VRP_PROPERTY_STORAGE_SLOTS)
		{
			PropertyStorage[propId][propertySlot][pSlotAmount] -= amount;
			if (PropertyStorage[propId][propertySlot][pSlotAmount] <= 0)
				PropertyStorage[propId][propertySlot][pSlotUsed] = false;
			CallLocalFunction("VRP_OnPropertyStorageUpdated", "d", propId);
		}
		CallLocalFunction("VRP_OnPropertyStorageMutationResult", "ddd", propId, propertySlot, success);
	}

	if (VRP_IsPlayerSessionValid(playerid, sessionToken)
		&& VRP_IsCharacterLoaded(playerid) && VRP_GetCharacterID(playerid) == characterId)
	{
		VRP_Internal_FinishExternalItemTransfer(playerid, inventorySlot, itemName, amount, metadata, merge, success);
	}
	return success;
}

stock bool:VRP_GetPropertyStorageSlot(propId, slot, itemName[], len = sizeof(itemName), &amount = 0, metadata[] = "", metaLen = 128)
{
	if (!VRP_IsPropertyStorageLoaded(propId)) return false;
    if (slot < 0 || slot >= VRP_PROPERTY_STORAGE_SLOTS || !PropertyStorage[propId][slot][pSlotUsed]) return false;
    format(itemName, len, "%s", PropertyStorage[propId][slot][pSlotItemName]);
    amount = PropertyStorage[propId][slot][pSlotAmount];
    format(metadata, metaLen, "%s", PropertyStorage[propId][slot][pSlotMetadata]);
    return true;
}

hook OnGameModeInit()
{
    VRP_LoadAllProperties();
    return 1;
}
