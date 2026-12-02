#if defined _vrp_inventory_included
	#endinput
#endif
#define _vrp_inventory_included

#include <YSI_Coding\y_hooks>

enum E_VRP_ITEM_DEF
{
	bool:defExists,
	defName[32],
	Float:defWeight,
	bool:defStackable
};

enum E_VRP_INV_SLOT
{
	bool:slotUsed,
	slotItemId,
	slotAmount,
	slotMetadata[128]
};

static RegisteredItems[VRP_MAX_REGISTERED_ITEMS][E_VRP_ITEM_DEF];
static PlayerInventory[MAX_PLAYERS][VRP_DEFAULT_INV_SLOTS][E_VRP_INV_SLOT];

// Callbacks Headless
forward VRP_OnItemUsed(playerid, slot, const itemName[], const metadata[]);
forward VRP_OnInventoryUpdated(playerid);

// Registrar definição de item (chamado pelo gamemode no OnGameModeInit)
stock VRP_RegisterItem(const itemName[], Float:weight = 0.1, bool:stackable = true)
{
	for (new i = 0; i < VRP_MAX_REGISTERED_ITEMS; i++)
	{
		if (!RegisteredItems[i][defExists])
		{
			RegisteredItems[i][defExists] = true;
			format(RegisteredItems[i][defName], 32, "%s", itemName);
			RegisteredItems[i][defWeight] = weight;
			RegisteredItems[i][defStackable] = stackable;
			return i;
		}
	}
	return -1;
}

stock VRP_GetItemIdByName(const itemName[])
{
	for (new i = 0; i < VRP_MAX_REGISTERED_ITEMS; i++)
	{
		if (RegisteredItems[i][defExists] && !strcmp(RegisteredItems[i][defName], itemName, false))
		{
			return i;
		}
	}
	return -1;
}

stock Float:VRP_GetPlayerInventoryWeight(playerid)
{
	if (!VRP_IsCharacterLoaded(playerid)) return 0.0;
	new Float:total = 0.0;
	for (new i = 0; i < VRP_DEFAULT_INV_SLOTS; i++)
	{
		if (PlayerInventory[playerid][i][slotUsed])
		{
			new itemId = PlayerInventory[playerid][i][slotItemId];
			total += (RegisteredItems[itemId][defWeight] * float(PlayerInventory[playerid][i][slotAmount]));
		}
	}
	return total;
}

stock bool:VRP_GiveItem(playerid, const itemName[], amount = 1, const metadata[] = "")
{
	if (!VRP_IsCharacterLoaded(playerid) || amount <= 0) return false;

	new itemId = VRP_GetItemIdByName(itemName);
	if (itemId == -1) return false;

	new Float:addedWeight = RegisteredItems[itemId][defWeight] * float(amount);
	if ((VRP_GetPlayerInventoryWeight(playerid) + addedWeight) > VRP_DEFAULT_INV_WEIGHT)
	{
		return false; // Excede o peso máximo
	}

	// Se for empilhável e não tiver metadado único, tenta somar em um slot existente
	if (RegisteredItems[itemId][defStackable] && metadata[0] == '\0')
	{
		for (new i = 0; i < VRP_DEFAULT_INV_SLOTS; i++)
		{
			if (PlayerInventory[playerid][i][slotUsed] && PlayerInventory[playerid][i][slotItemId] == itemId && PlayerInventory[playerid][i][slotMetadata][0] == '\0')
			{
				PlayerInventory[playerid][i][slotAmount] += amount;
				VRP_Internal_SaveSlot(playerid, i);
				CallLocalFunction("VRP_OnInventoryUpdated", "d", playerid);
				return true;
			}
		}
	}

	// Procura slot livre
	for (new i = 0; i < VRP_DEFAULT_INV_SLOTS; i++)
	{
		if (!PlayerInventory[playerid][i][slotUsed])
		{
			PlayerInventory[playerid][i][slotUsed] = true;
			PlayerInventory[playerid][i][slotItemId] = itemId;
			PlayerInventory[playerid][i][slotAmount] = amount;
			format(PlayerInventory[playerid][i][slotMetadata], 128, "%s", metadata);

			VRP_Internal_SaveSlot(playerid, i);
			CallLocalFunction("VRP_OnInventoryUpdated", "d", playerid);
			return true;
		}
	}
	return false; // Sem slots livres
}

stock bool:VRP_RemoveItemFromSlot(playerid, slot, amount = 1)
{
	if (!VRP_IsCharacterLoaded(playerid)) return false;
	if (slot < 0 || slot >= VRP_DEFAULT_INV_SLOTS || !PlayerInventory[playerid][slot][slotUsed]) return false;
	if (amount <= 0 || PlayerInventory[playerid][slot][slotAmount] < amount) return false;

	PlayerInventory[playerid][slot][slotAmount] -= amount;
	if (PlayerInventory[playerid][slot][slotAmount] <= 0)
	{
		PlayerInventory[playerid][slot][slotUsed] = false;
		VRP_Internal_DeleteSlot(playerid, slot);
	}
	else
	{
		VRP_Internal_SaveSlot(playerid, slot);
	}

	CallLocalFunction("VRP_OnInventoryUpdated", "d", playerid);
	return true;
}

stock bool:VRP_HasItem(playerid, const itemName[], minAmount = 1)
{
	if (!VRP_IsCharacterLoaded(playerid) || minAmount <= 0) return false;
	new itemId = VRP_GetItemIdByName(itemName);
	if (itemId == -1) return false;

	new total = 0;
	for (new i = 0; i < VRP_DEFAULT_INV_SLOTS; i++)
	{
		if (PlayerInventory[playerid][i][slotUsed] && PlayerInventory[playerid][i][slotItemId] == itemId)
		{
			total += PlayerInventory[playerid][i][slotAmount];
			if (total >= minAmount) return true;
		}
	}
	return false;
}

stock bool:VRP_UseInventorySlot(playerid, slot)
{
	if (!VRP_IsCharacterLoaded(playerid)) return false;
	if (slot < 0 || slot >= VRP_DEFAULT_INV_SLOTS || !PlayerInventory[playerid][slot][slotUsed]) return false;

	new itemId = PlayerInventory[playerid][slot][slotItemId];
	CallLocalFunction("VRP_OnItemUsed", "ddss", playerid, slot, RegisteredItems[itemId][defName], PlayerInventory[playerid][slot][slotMetadata]);
	return true;
}

// Getter para o Gamemode desenhar a UI do inventário
stock bool:VRP_GetInventorySlotData(playerid, slot, itemName[], len = sizeof(itemName), &amount = 0, metadata[] = "", metaLen = 128)
{
	if (!VRP_IsCharacterLoaded(playerid)) return false;
	if (slot < 0 || slot >= VRP_DEFAULT_INV_SLOTS || !PlayerInventory[playerid][slot][slotUsed]) return false;

	new itemId = PlayerInventory[playerid][slot][slotItemId];
	format(itemName, len, "%s", RegisteredItems[itemId][defName]);
	amount = PlayerInventory[playerid][slot][slotAmount];
	format(metadata, metaLen, "%s", PlayerInventory[playerid][slot][slotMetadata]);
	return true;
}

static stock VRP_Internal_SaveSlot(playerid, slot)
{
	new itemId = PlayerInventory[playerid][slot][slotItemId];
	new query[384];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"INSERT INTO `vrp_character_inventory` (`character_id`, `slot`, `item_name`, `amount`, `metadata`) VALUES (%d, %d, '%e', %d, '%e') ON DUPLICATE KEY UPDATE `item_name` = '%e', `amount` = %d, `metadata` = '%e'",
		VRP_GetCharacterID(playerid), slot, RegisteredItems[itemId][defName], PlayerInventory[playerid][slot][slotAmount], PlayerInventory[playerid][slot][slotMetadata],
		RegisteredItems[itemId][defName], PlayerInventory[playerid][slot][slotAmount], PlayerInventory[playerid][slot][slotMetadata]
	);
	mysql_tquery(VRP_GetDatabase(), query);
}

static stock VRP_Internal_DeleteSlot(playerid, slot)
{
	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"DELETE FROM `vrp_character_inventory` WHERE `character_id` = %d AND `slot` = %d",
		VRP_GetCharacterID(playerid), slot
	);
	mysql_tquery(VRP_GetDatabase(), query);
}

hook VRP_OnCharacterLoaded(playerid, characterId)
{
	new query[192];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT `slot`, `item_name`, `amount`, `metadata` FROM `vrp_character_inventory` WHERE `character_id` = %d",
		characterId
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnInvLoaded", "dd", playerid, VRP_GetPlayerSessionToken(playerid));
	return 1;
}

forward VRP_Internal_OnInvLoaded(playerid, sessionToken);
public VRP_Internal_OnInvLoaded(playerid, sessionToken)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken) || !VRP_IsCharacterLoaded(playerid)) return 0;

	new rows = cache_num_rows();
	for (new i = 0; i < rows; i++)
	{
		new slot, amount, name[32], meta[128];
		cache_get_value_name_int(i, "slot", slot);
		cache_get_value_name(i, "item_name", name, sizeof(name));
		cache_get_value_name_int(i, "amount", amount);
		cache_get_value_name(i, "metadata", meta, sizeof(meta));

		new itemId = VRP_GetItemIdByName(name);
		if (slot >= 0 && slot < VRP_DEFAULT_INV_SLOTS && itemId != -1)
		{
			PlayerInventory[playerid][slot][slotUsed] = true;
			PlayerInventory[playerid][slot][slotItemId] = itemId;
			PlayerInventory[playerid][slot][slotAmount] = amount;
			format(PlayerInventory[playerid][slot][slotMetadata], 128, "%s", meta);
		}
	}

	CallLocalFunction("VRP_OnInventoryUpdated", "d", playerid);
	return 1;
}

hook OnPlayerConnect(playerid)
{
	for (new i = 0; i < VRP_DEFAULT_INV_SLOTS; i++)
	{
		PlayerInventory[playerid][i][slotUsed] = false;
	}
	return 1;
}
