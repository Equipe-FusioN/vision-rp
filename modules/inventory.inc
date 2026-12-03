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
#define VRP_MAX_PENDING_INVENTORY_ITEMS (16)
enum E_VRP_PENDING_ITEM
{
	pendingItemName[32],
	pendingAmount,
	pendingMetadata[128]
};
static PendingInventoryItems[MAX_PLAYERS][VRP_MAX_PENDING_INVENTORY_ITEMS][E_VRP_PENDING_ITEM];
static PendingInventoryItemCount[MAX_PLAYERS];
static bool:InventoryLoaded[MAX_PLAYERS];
static bool:InventoryMutationPending[MAX_PLAYERS];
static bool:InventoryLoadCallbackPending[MAX_PLAYERS];

// Callbacks Headless
forward VRP_OnItemUsed(playerid, slot, const itemName[], const metadata[]);
forward VRP_OnInventoryUpdated(playerid);
forward VRP_OnInventoryLoaded(playerid, characterId);
forward VRP_OnInventoryPendingItemFailed(playerid, const itemName[], amount);
forward VRP_OnInventoryAsyncGiveResult(playerid, requestId, sessionToken, characterId, bool:success);
forward VRP_OnInventoryMutationResult(playerid, characterId, slot, bool:success);

stock bool:VRP_IsInventoryLoaded(playerid)
{
	return (VRP_IsCharacterLoaded(playerid) && InventoryLoaded[playerid]);
}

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
	if (!VRP_IsInventoryLoaded(playerid)) return 0.0;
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
	if (!VRP_IsCharacterLoaded(playerid) || amount <= 0 || InventoryMutationPending[playerid]) return false;

	new itemId = VRP_GetItemIdByName(itemName);
	if (itemId == -1) return false;

	if (!VRP_IsInventoryLoaded(playerid))
	{
		if (PendingInventoryItemCount[playerid] >= VRP_MAX_PENDING_INVENTORY_ITEMS) return false;
		new pendingSlot = PendingInventoryItemCount[playerid]++;
		format(PendingInventoryItems[playerid][pendingSlot][pendingItemName], 32, "%s", itemName);
		PendingInventoryItems[playerid][pendingSlot][pendingAmount] = amount;
		format(PendingInventoryItems[playerid][pendingSlot][pendingMetadata], 128, "%s", metadata);
		return true;
	}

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
				if (PlayerInventory[playerid][i][slotAmount] > (2147483647 - amount)) return false;
				new oldAmount = PlayerInventory[playerid][i][slotAmount];
				PlayerInventory[playerid][i][slotAmount] += amount;
				VRP_Internal_SaveSlot(playerid, i, true, itemId, oldAmount, "");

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

			VRP_Internal_SaveSlot(playerid, i, false, 0, 0, "");

			return true;
		}
	}
	return false; // Sem slots livres
}

// Concede um item e confirma a gravação antes de notificar o solicitante.
// Enquanto a gravação está pendente, outras mutações do inventário desse jogador ficam bloqueadas.
stock bool:VRP_GiveItemAsync(playerid, const itemName[], amount, const metadata[], requestId)
{
	if (!VRP_IsCharacterLoaded(playerid) || !VRP_IsInventoryLoaded(playerid)
		|| InventoryMutationPending[playerid] || amount <= 0 || requestId <= 0
		|| strlen(itemName) == 0 || strlen(itemName) >= 32 || strlen(metadata) >= 128) return false;

	new itemId = VRP_GetItemIdByName(itemName);
	if (itemId == -1) return false;
	new Float:addedWeight = RegisteredItems[itemId][defWeight] * float(amount);
	if ((VRP_GetPlayerInventoryWeight(playerid) + addedWeight) > VRP_DEFAULT_INV_WEIGHT) return false;

	new targetSlot = -1;
	if (RegisteredItems[itemId][defStackable] && metadata[0] == '\\0')
	{
		for (new i = 0; i < VRP_DEFAULT_INV_SLOTS; i++)
		{
			if (PlayerInventory[playerid][i][slotUsed]
				&& PlayerInventory[playerid][i][slotItemId] == itemId
				&& PlayerInventory[playerid][i][slotMetadata][0] == '\\0')
			{
				if (PlayerInventory[playerid][i][slotAmount] > (2147483647 - amount)) return false;
				targetSlot = i;
				break;
			}
		}
	}
	if (targetSlot == -1)
	{
		for (new i = 0; i < VRP_DEFAULT_INV_SLOTS; i++)
		{
			if (!PlayerInventory[playerid][i][slotUsed])
			{
				targetSlot = i;
				break;
			}
		}
	}
	if (targetSlot == -1) return false;

	new oldUsed = PlayerInventory[playerid][targetSlot][slotUsed];
	new oldItemId = PlayerInventory[playerid][targetSlot][slotItemId];
	new oldAmount = PlayerInventory[playerid][targetSlot][slotAmount];
	new oldMetadata[128];
	format(oldMetadata, sizeof(oldMetadata), "%s", PlayerInventory[playerid][targetSlot][slotMetadata]);

	if (oldUsed && PlayerInventory[playerid][targetSlot][slotItemId] == itemId
		&& RegisteredItems[itemId][defStackable] && metadata[0] == '\\0')
	{
		PlayerInventory[playerid][targetSlot][slotAmount] += amount;
	}
	else
	{
		PlayerInventory[playerid][targetSlot][slotUsed] = true;
		PlayerInventory[playerid][targetSlot][slotItemId] = itemId;
		PlayerInventory[playerid][targetSlot][slotAmount] = amount;
		format(PlayerInventory[playerid][targetSlot][slotMetadata], 128, "%s", metadata);
	}

	InventoryMutationPending[playerid] = true;
	new query[1024];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"INSERT INTO `vrp_character_inventory` (`character_id`, `slot`, `item_name`, `amount`, `metadata`) "
		"VALUES (%d, %d, '%e', %d, '%e') ON DUPLICATE KEY UPDATE `item_name` = '%e', `amount` = %d, `metadata` = '%e'",
		VRP_GetCharacterID(playerid), targetSlot, RegisteredItems[itemId][defName],
		PlayerInventory[playerid][targetSlot][slotAmount], PlayerInventory[playerid][targetSlot][slotMetadata],
		RegisteredItems[itemId][defName], PlayerInventory[playerid][targetSlot][slotAmount], PlayerInventory[playerid][targetSlot][slotMetadata]);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnInventoryAsyncGiveSaved", "dddddddds",
		playerid, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid),
		targetSlot, requestId, oldUsed, oldItemId, oldAmount, oldMetadata);
	return true;
}

forward VRP_Internal_OnInventoryAsyncGiveSaved(playerid, sessionToken, characterId, slot, requestId, bool:oldUsed, oldItemId, oldAmount, const oldMetadata[]);
public VRP_Internal_OnInventoryAsyncGiveSaved(playerid, sessionToken, characterId, slot, requestId, bool:oldUsed, oldItemId, oldAmount, const oldMetadata[])
{
	new bool:success = (cache_errno() == 0);
	if (VRP_IsPlayerSessionValid(playerid, sessionToken)
		&& VRP_IsCharacterLoaded(playerid) && VRP_GetCharacterID(playerid) == characterId)
	{
		InventoryMutationPending[playerid] = false;
		if (!success && slot >= 0 && slot < VRP_DEFAULT_INV_SLOTS)
		{
			PlayerInventory[playerid][slot][slotUsed] = oldUsed;
			PlayerInventory[playerid][slot][slotItemId] = oldItemId;
			PlayerInventory[playerid][slot][slotAmount] = oldAmount;
			format(PlayerInventory[playerid][slot][slotMetadata], 128, "%s", oldMetadata);
		}
		CallLocalFunction("VRP_OnInventoryUpdated", "d", playerid);
		VRP_Internal_ProcessPendingItems(playerid);
	}
	else if (success && VRP_IsCharacterLoaded(playerid)
		&& VRP_GetCharacterID(playerid) == characterId && VRP_IsInventoryLoaded(playerid))
	{
		// O jogador reconectou ao mesmo personagem enquanto a gravação estava pendente.
		// Releia o slot para não deixar o cache da nova sessão desatualizado.
		InventoryMutationPending[playerid] = true;
		new query[192];
		mysql_format(VRP_GetDatabase(), query, sizeof(query),
			"SELECT item_name, amount, metadata FROM vrp_character_inventory WHERE character_id = %d AND slot = %d LIMIT 1",
			characterId, slot);
		mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnInventoryAsyncGiveReconciled", "dddd",
			playerid, VRP_GetPlayerSessionToken(playerid), characterId, slot);
	}
	CallLocalFunction("VRP_OnInventoryAsyncGiveResult", "ddddd", playerid, requestId, sessionToken, characterId, success);
	return success;
}

forward VRP_Internal_OnInventoryAsyncGiveReconciled(playerid, sessionToken, characterId, slot);
public VRP_Internal_OnInventoryAsyncGiveReconciled(playerid, sessionToken, characterId, slot)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid) || VRP_GetCharacterID(playerid) != characterId
		|| !VRP_IsInventoryLoaded(playerid) || slot < 0 || slot >= VRP_DEFAULT_INV_SLOTS) return 0;

	InventoryMutationPending[playerid] = false;
	if (cache_num_rows() == 0)
	{
		PlayerInventory[playerid][slot][slotUsed] = false;
	}
	else
	{
		new itemName[32], amount, metadata[128];
		cache_get_value_name(0, "item_name", itemName, sizeof(itemName));
		cache_get_value_name_int(0, "amount", amount);
		cache_get_value_name(0, "metadata", metadata, sizeof(metadata));
		new itemId = VRP_GetItemIdByName(itemName);
		if (itemId == -1 || amount <= 0)
			PlayerInventory[playerid][slot][slotUsed] = false;
		else
		{
			PlayerInventory[playerid][slot][slotUsed] = true;
			PlayerInventory[playerid][slot][slotItemId] = itemId;
			PlayerInventory[playerid][slot][slotAmount] = amount;
			format(PlayerInventory[playerid][slot][slotMetadata], 128, "%s", metadata);
		}
	}
	CallLocalFunction("VRP_OnInventoryUpdated", "d", playerid);
	VRP_Internal_ProcessPendingItems(playerid);
	return 1;
}


// Reserva um slot para uma transferência atômica externa (ex.: baú -> inventário).
// O bloqueio impede outras mutações até VRP_Internal_FinishExternalItemTransfer.
stock bool:VRP_Internal_BeginExternalItemTransfer(playerid, const itemName[], amount, const metadata[], &targetSlot, &bool:merge)
{
	if (!VRP_IsInventoryLoaded(playerid) || InventoryMutationPending[playerid]
		|| amount <= 0 || strlen(metadata) >= 128) return false;
	new itemId = VRP_GetItemIdByName(itemName);
	if (itemId == -1) return false;
	if ((VRP_GetPlayerInventoryWeight(playerid)
		+ RegisteredItems[itemId][defWeight] * float(amount)) > VRP_DEFAULT_INV_WEIGHT) return false;

	targetSlot = -1;
	merge = false;
	if (RegisteredItems[itemId][defStackable] && metadata[0] == '\\0')
	{
		for (new slot = 0; slot < VRP_DEFAULT_INV_SLOTS; slot++)
		{
			if (PlayerInventory[playerid][slot][slotUsed]
				&& PlayerInventory[playerid][slot][slotItemId] == itemId
				&& PlayerInventory[playerid][slot][slotMetadata][0] == '\\0')
			{
				if (PlayerInventory[playerid][slot][slotAmount] > (2147483647 - amount)) return false;
				targetSlot = slot;
				merge = true;
				break;
			}
		}
	}
	if (targetSlot == -1)
	{
		for (new slot = 0; slot < VRP_DEFAULT_INV_SLOTS; slot++)
		{
			if (!PlayerInventory[playerid][slot][slotUsed])
			{
				targetSlot = slot;
				break;
			}
		}
	}
	if (targetSlot == -1) return false;
	InventoryMutationPending[playerid] = true;
	return true;
}

stock VRP_Internal_FinishExternalItemTransfer(playerid, slot, const itemName[], amount, const metadata[], bool:merge, bool:success)
{
	if (playerid < 0 || playerid >= MAX_PLAYERS || slot < 0 || slot >= VRP_DEFAULT_INV_SLOTS) return 0;
	if (success)
	{
		new itemId = VRP_GetItemIdByName(itemName);
		if (itemId == -1) success = false;
		else if (merge)
		{
			if (!PlayerInventory[playerid][slot][slotUsed]
				|| PlayerInventory[playerid][slot][slotItemId] != itemId
				|| PlayerInventory[playerid][slot][slotAmount] > (2147483647 - amount)) success = false;
			else PlayerInventory[playerid][slot][slotAmount] += amount;
		}
		else
		{
			if (PlayerInventory[playerid][slot][slotUsed]) success = false;
			else
			{
				PlayerInventory[playerid][slot][slotUsed] = true;
				PlayerInventory[playerid][slot][slotItemId] = itemId;
				PlayerInventory[playerid][slot][slotAmount] = amount;
				format(PlayerInventory[playerid][slot][slotMetadata], 128, "%s", metadata);
			}
		}
	}
	InventoryMutationPending[playerid] = false;
	if (success) CallLocalFunction("VRP_OnInventoryUpdated", "d", playerid);
	return success;
}

stock bool:VRP_RemoveItemFromSlot(playerid, slot, amount = 1)
{
	if (!VRP_IsInventoryLoaded(playerid) || InventoryMutationPending[playerid]) return false;
	if (slot < 0 || slot >= VRP_DEFAULT_INV_SLOTS || !PlayerInventory[playerid][slot][slotUsed]) return false;
	if (amount <= 0 || PlayerInventory[playerid][slot][slotAmount] < amount) return false;

	new oldItemId = PlayerInventory[playerid][slot][slotItemId];
	new oldAmount = PlayerInventory[playerid][slot][slotAmount];
	new oldMetadata[128];
	format(oldMetadata, sizeof(oldMetadata), "%s", PlayerInventory[playerid][slot][slotMetadata]);

	PlayerInventory[playerid][slot][slotAmount] -= amount;
	if (PlayerInventory[playerid][slot][slotAmount] <= 0)
		PlayerInventory[playerid][slot][slotUsed] = false;

	VRP_Internal_SaveSlot(playerid, slot, true, oldItemId, oldAmount, oldMetadata);
	return true;
}

stock bool:VRP_HasItem(playerid, const itemName[], minAmount = 1)
{
	if (!VRP_IsInventoryLoaded(playerid) || minAmount <= 0) return false;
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
	if (!VRP_IsInventoryLoaded(playerid)) return false;
	if (slot < 0 || slot >= VRP_DEFAULT_INV_SLOTS || !PlayerInventory[playerid][slot][slotUsed]) return false;

	new itemId = PlayerInventory[playerid][slot][slotItemId];
	CallLocalFunction("VRP_OnItemUsed", "ddss", playerid, slot, RegisteredItems[itemId][defName], PlayerInventory[playerid][slot][slotMetadata]);
	return true;
}

// Getter para o Gamemode desenhar a UI do inventário
stock bool:VRP_GetInventorySlotData(playerid, slot, itemName[], len = sizeof(itemName), &amount = 0, metadata[] = "", metaLen = 128)
{
	if (!VRP_IsInventoryLoaded(playerid)) return false;
	if (slot < 0 || slot >= VRP_DEFAULT_INV_SLOTS || !PlayerInventory[playerid][slot][slotUsed]) return false;

	new itemId = PlayerInventory[playerid][slot][slotItemId];
	format(itemName, len, "%s", RegisteredItems[itemId][defName]);
	amount = PlayerInventory[playerid][slot][slotAmount];
	format(metadata, metaLen, "%s", PlayerInventory[playerid][slot][slotMetadata]);
	return true;
}

static stock VRP_Internal_SaveSlot(playerid, slot, bool:oldUsed, oldItemId, oldAmount, const oldMetadata[])
{
	if (InventoryMutationPending[playerid]) return 0;
	InventoryMutationPending[playerid] = true;
	new query[1024];
	if (PlayerInventory[playerid][slot][slotUsed])
	{
		new itemId = PlayerInventory[playerid][slot][slotItemId];
		mysql_format(VRP_GetDatabase(), query, sizeof(query),
			"INSERT INTO `vrp_character_inventory` (`character_id`, `slot`, `item_name`, `amount`, `metadata`) VALUES (%d, %d, '%e', %d, '%e') ON DUPLICATE KEY UPDATE `item_name` = '%e', `amount` = %d, `metadata` = '%e'",
			VRP_GetCharacterID(playerid), slot, RegisteredItems[itemId][defName],
			PlayerInventory[playerid][slot][slotAmount], PlayerInventory[playerid][slot][slotMetadata],
			RegisteredItems[itemId][defName], PlayerInventory[playerid][slot][slotAmount], PlayerInventory[playerid][slot][slotMetadata]);
	}
	else
	{
		mysql_format(VRP_GetDatabase(), query, sizeof(query),
			"DELETE FROM `vrp_character_inventory` WHERE `character_id` = %d AND `slot` = %d",
			VRP_GetCharacterID(playerid), slot);
	}
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnInventorySlotSaved", "ddddddds",
		playerid, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid),
		slot, oldUsed, oldItemId, oldAmount, oldMetadata);
	return 1;
}

static stock VRP_Internal_ProcessPendingItems(playerid)
{
	if (!VRP_IsInventoryLoaded(playerid) || InventoryMutationPending[playerid]) return 0;
	while (PendingInventoryItemCount[playerid] > 0)
	{
		new itemName[32], amount, metadata[128];
		format(itemName, sizeof(itemName), "%s", PendingInventoryItems[playerid][0][pendingItemName]);
		amount = PendingInventoryItems[playerid][0][pendingAmount];
		format(metadata, sizeof(metadata), "%s", PendingInventoryItems[playerid][0][pendingMetadata]);

		for (new i = 1; i < PendingInventoryItemCount[playerid]; i++)
		{
			PendingInventoryItems[playerid][i - 1] = PendingInventoryItems[playerid][i];
		}
		PendingInventoryItemCount[playerid]--;

		if (VRP_GiveItem(playerid, itemName, amount, metadata)) return 1;
		CallLocalFunction("VRP_OnInventoryPendingItemFailed", "dsd", playerid, itemName, amount);
	}
	if (InventoryLoadCallbackPending[playerid])
	{
		InventoryLoadCallbackPending[playerid] = false;
		CallLocalFunction("VRP_OnInventoryLoaded", "dd", playerid, VRP_GetCharacterID(playerid));
		CallLocalFunction("VRP_OnInventoryUpdated", "d", playerid);
	}
	return 1;
}

forward VRP_Internal_OnInventorySlotSaved(playerid, sessionToken, characterId, slot, bool:oldUsed, oldItemId, oldAmount, const oldMetadata[]);
public VRP_Internal_OnInventorySlotSaved(playerid, sessionToken, characterId, slot, bool:oldUsed, oldItemId, oldAmount, const oldMetadata[])
{
	new bool:success = (cache_errno() == 0);
	if (VRP_IsPlayerSessionValid(playerid, sessionToken)
		&& VRP_IsCharacterLoaded(playerid) && VRP_GetCharacterID(playerid) == characterId)
	{
		InventoryMutationPending[playerid] = false;
		if (!success && slot >= 0 && slot < VRP_DEFAULT_INV_SLOTS)
		{
			PlayerInventory[playerid][slot][slotUsed] = oldUsed;
			PlayerInventory[playerid][slot][slotItemId] = oldItemId;
			PlayerInventory[playerid][slot][slotAmount] = oldAmount;
			format(PlayerInventory[playerid][slot][slotMetadata], 128, "%s", oldMetadata);
		}
		CallLocalFunction("VRP_OnInventoryUpdated", "d", playerid);
		CallLocalFunction("VRP_OnInventoryMutationResult", "dddd", playerid, characterId, slot, success);
		VRP_Internal_ProcessPendingItems(playerid);
	}
	else if (VRP_IsCharacterLoaded(playerid) && VRP_GetCharacterID(playerid) == characterId
		&& VRP_IsInventoryLoaded(playerid) && slot >= 0 && slot < VRP_DEFAULT_INV_SLOTS)
	{
		InventoryMutationPending[playerid] = true;
		new query[192];
		mysql_format(VRP_GetDatabase(), query, sizeof(query),
			"SELECT item_name, amount, metadata FROM vrp_character_inventory WHERE character_id = %d AND slot = %d LIMIT 1",
			characterId, slot);
		mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnInventoryAsyncGiveReconciled", "dddd",
			playerid, VRP_GetPlayerSessionToken(playerid), characterId, slot);
	}
	return success;
}

hook VRP_OnCharacterLoaded(playerid, characterId)
{
	new query[192];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT `slot`, `item_name`, `amount`, `metadata` FROM `vrp_character_inventory` WHERE `character_id` = %d",
		characterId
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnInvLoaded", "ddd",
		playerid, VRP_GetPlayerSessionToken(playerid), characterId
	);
	return 1;
}

forward VRP_Internal_OnInvLoaded(playerid, sessionToken, characterId);
public VRP_Internal_OnInvLoaded(playerid, sessionToken, characterId)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId) return 0;

	for (new slot = 0; slot < VRP_DEFAULT_INV_SLOTS; slot++)
	{
		PlayerInventory[playerid][slot][slotUsed] = false;
	}
	new rows = cache_num_rows();
	for (new i = 0; i < rows; i++)
	{
		new slot, amount, name[32], meta[128];
		cache_get_value_name_int(i, "slot", slot);
		cache_get_value_name(i, "item_name", name, sizeof(name));
		cache_get_value_name_int(i, "amount", amount);
		cache_get_value_name(i, "metadata", meta, sizeof(meta));

		new itemId = VRP_GetItemIdByName(name);
		if (slot >= 0 && slot < VRP_DEFAULT_INV_SLOTS && itemId != -1 && amount > 0)
		{
			PlayerInventory[playerid][slot][slotUsed] = true;
			PlayerInventory[playerid][slot][slotItemId] = itemId;
			PlayerInventory[playerid][slot][slotAmount] = amount;
			format(PlayerInventory[playerid][slot][slotMetadata], 128, "%s", meta);
		}
	}

	InventoryLoaded[playerid] = true;
	if (PendingInventoryItemCount[playerid] > 0)
	{
		InventoryLoadCallbackPending[playerid] = true;
		VRP_Internal_ProcessPendingItems(playerid);
	}
	else
	{
		CallLocalFunction("VRP_OnInventoryLoaded", "dd", playerid, characterId);
		CallLocalFunction("VRP_OnInventoryUpdated", "d", playerid);
	}
	return 1;
}

hook OnPlayerConnect(playerid)
{
	for (new i = 0; i < VRP_DEFAULT_INV_SLOTS; i++)
	{
		PlayerInventory[playerid][i][slotUsed] = false;
	}
	InventoryLoaded[playerid] = false;
	InventoryMutationPending[playerid] = false;
	InventoryLoadCallbackPending[playerid] = false;
	PendingInventoryItemCount[playerid] = 0;
	return 1;
}
