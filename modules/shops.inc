#if defined _vrp_shops_included
	#endinput
#endif
#define _vrp_shops_included

#include <YSI_Coding\y_hooks>

enum E_VRP_SHOP_DEF
{
	bool:sDefExists,
	sDefName[32],
	sDefFactionId,
	sDefItemCount,
	sDefItemPrice[VRP_MAX_SHOP_ITEMS]
};

static RegisteredShops[VRP_MAX_SHOPS][E_VRP_SHOP_DEF];
static ShopItemNames[VRP_MAX_SHOPS][VRP_MAX_SHOP_ITEMS][32];
static bool:ShopPurchasePending[MAX_PLAYERS];

forward VRP_OnShopItemPurchased(playerid, shopId, const itemName[], amount, totalPrice);
forward VRP_OnShopItemPurchaseResult(playerid, shopId, const itemName[], amount, totalPrice, bool:success);

stock VRP_RegisterShop(const shopName[], factionId = 0)
{
	if (!strlen(shopName) || factionId < 0) return -1;
	for (new i = 0; i < VRP_MAX_SHOPS; i++)
	{
		if (!RegisteredShops[i][sDefExists])
		{
			RegisteredShops[i][sDefExists] = true;
			format(RegisteredShops[i][sDefName], 32, "%s", shopName);
			RegisteredShops[i][sDefFactionId] = factionId;
			RegisteredShops[i][sDefItemCount] = 0;
			return i;
		}
	}
	return -1;
}

stock bool:VRP_AddShopItem(shopId, const itemName[], price)
{
	if (shopId < 0 || shopId >= VRP_MAX_SHOPS || !RegisteredShops[shopId][sDefExists]) return false;
	if (VRP_GetItemIdByName(itemName) == -1 || price < 0) return false;
	new idx = RegisteredShops[shopId][sDefItemCount];
	if (idx >= VRP_MAX_SHOP_ITEMS) return false;
	format(ShopItemNames[shopId][idx], 32, "%s", itemName);
	RegisteredShops[shopId][sDefItemPrice][idx] = price;
	RegisteredShops[shopId][sDefItemCount]++;
	return true;
}

stock VRP_GetShopItemCount(shopId)
{
	if (shopId < 0 || shopId >= VRP_MAX_SHOPS || !RegisteredShops[shopId][sDefExists]) return 0;
	return RegisteredShops[shopId][sDefItemCount];
}

stock bool:VRP_GetShopItemData(shopId, slot, itemName[], len = sizeof(itemName), &price = 0)
{
	if (shopId < 0 || shopId >= VRP_MAX_SHOPS || !RegisteredShops[shopId][sDefExists]) return false;
	if (slot < 0 || slot >= RegisteredShops[shopId][sDefItemCount]) return false;
	format(itemName, len, "%s", ShopItemNames[shopId][slot]);
	price = RegisteredShops[shopId][sDefItemPrice][slot];
	return true;
}

// Retorno: 1 = enfileirada; 0 = inválida/ocupado; -1 = saldo local insuficiente;
// -3 = sem permissão de facção.
// O resultado definitivo chega em VRP_OnShopItemPurchaseResult.
stock VRP_BuyShopItem(playerid, shopId, slot, amount = 1, bool:useBank = false)
{
	if (!VRP_IsCharacterLoaded(playerid) || !VRP_IsEconomyLoaded(playerid)
		|| !VRP_IsInventoryLoaded(playerid) || amount <= 0 || ShopPurchasePending[playerid]) return 0;
	if (shopId < 0 || shopId >= VRP_MAX_SHOPS || !RegisteredShops[shopId][sDefExists]) return 0;
	if (slot < 0 || slot >= RegisteredShops[shopId][sDefItemCount]) return 0;

	new reqFaction = RegisteredShops[shopId][sDefFactionId];
	if (reqFaction > 0)
	{
		if (!VRP_IsPlayerFactionLoaded(playerid)) return 0;
		if (VRP_GetPlayerFaction(playerid) != reqFaction) return -3;
	}

	new unitPrice = RegisteredShops[shopId][sDefItemPrice][slot];
	if (unitPrice > 0 && amount > (2147483647 / unitPrice)) return 0;
	new totalPrice = unitPrice * amount;
	if ((useBank ? VRP_GetBank(playerid) : VRP_GetCash(playerid)) < totalPrice) return -1;

	ShopPurchasePending[playerid] = true;
	new characterId = VRP_GetCharacterID(playerid);
	new query[256];
	if (totalPrice == 0)
	{
		mysql_format(VRP_GetDatabase(), query, sizeof(query),
			"SELECT id FROM vrp_characters WHERE id = %d", characterId);
		mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnFreeShopPurchaseChecked", "dddddddds",
			playerid, VRP_GetPlayerSessionToken(playerid), characterId, shopId, slot, amount, totalPrice, useBank, ShopItemNames[shopId][slot]);
		return 1;
	}

	if (useBank)
	{
		mysql_format(VRP_GetDatabase(), query, sizeof(query),
			"UPDATE vrp_characters SET bank = bank - %d WHERE id = %d AND bank >= %d",
			totalPrice, characterId, totalPrice);
	}
	else
	{
		mysql_format(VRP_GetDatabase(), query, sizeof(query),
			"UPDATE vrp_characters SET cash = cash - %d WHERE id = %d AND cash >= %d",
			totalPrice, characterId, totalPrice);
	}
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnShopPurchaseDebited", "dddddddds",
		playerid, VRP_GetPlayerSessionToken(playerid), characterId, shopId, slot, amount, totalPrice, useBank, ShopItemNames[shopId][slot]);
	return 1;
}

forward VRP_Internal_OnFreeShopPurchaseChecked(playerid, sessionToken, characterId, shopId, slot, amount, totalPrice, bool:useBank, const itemName[]);
public VRP_Internal_OnFreeShopPurchaseChecked(playerid, sessionToken, characterId, shopId, slot, amount, totalPrice, bool:useBank, const itemName[])
{
	if (cache_num_rows() != 1)
	{
		if (VRP_IsPlayerSessionValid(playerid, sessionToken))
		{
			ShopPurchasePending[playerid] = false;
			CallLocalFunction("VRP_OnShopItemPurchaseResult", "ddsddd", playerid, shopId, itemName, amount, totalPrice, 0);
		}
		return 0;
	}
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid) || VRP_GetCharacterID(playerid) != characterId) return 0;
	VRP_Internal_CompleteShopPurchase(playerid, sessionToken, characterId, shopId, slot, amount, totalPrice, useBank, itemName);
	return 1;
}

forward VRP_Internal_OnShopPurchaseDebited(playerid, sessionToken, characterId, shopId, slot, amount, totalPrice, bool:useBank, const itemName[]);
public VRP_Internal_OnShopPurchaseDebited(playerid, sessionToken, characterId, shopId, slot, amount, totalPrice, bool:useBank, const itemName[])
{
	if (cache_affected_rows() <= 0)
	{
		if (VRP_IsPlayerSessionValid(playerid, sessionToken))
		{
			ShopPurchasePending[playerid] = false;
			CallLocalFunction("VRP_OnShopItemPurchaseResult", "ddsddd", playerid, shopId, itemName, amount, totalPrice, 0);
		}
		return 0;
	}

	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid) || VRP_GetCharacterID(playerid) != characterId)
	{
		VRP_Internal_RefundShopPurchase(characterId, totalPrice, useBank, playerid, sessionToken, shopId, amount, itemName);
		return 0;
	}
	if (useBank)
	{
		VRP_ApplyBankBalanceUpdateFrom(playerid, VRP_GetBank(playerid) - totalPrice, VRP_GetBank(playerid), "Shop Purchase");
		new logQuery[256];
		mysql_format(VRP_GetDatabase(), logQuery, sizeof(logQuery),
			"INSERT INTO vrp_bank_transactions (character_id, type, amount, description) VALUES (%d, 'debit', %d, 'Shop Purchase')",
			characterId, totalPrice);
		mysql_tquery(VRP_GetDatabase(), logQuery);
	}
	else
		VRP_ApplyCashBalanceUpdate(playerid, VRP_GetCash(playerid) - totalPrice, "Shop Purchase");

	VRP_Internal_CompleteShopPurchase(playerid, sessionToken, characterId, shopId, slot, amount, totalPrice, useBank, itemName);
	return 1;
}

static stock VRP_Internal_CompleteShopPurchase(playerid, sessionToken, characterId, shopId, slot, amount, totalPrice, bool:useBank, const itemName[])
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid) || VRP_GetCharacterID(playerid) != characterId) return 0;
	if (!VRP_GiveItem(playerid, itemName, amount))
	{
		VRP_Internal_RefundShopPurchase(characterId, totalPrice, useBank, playerid, sessionToken, shopId, amount, itemName);
		return 0;
	}
	ShopPurchasePending[playerid] = false;
	CallLocalFunction("VRP_OnShopItemPurchased", "ddsdd", playerid, shopId, itemName, amount, totalPrice);
	CallLocalFunction("VRP_OnShopItemPurchaseResult", "ddsddd", playerid, shopId, itemName, amount, totalPrice, 1);
	return 1;
}

static stock VRP_Internal_RefundShopPurchase(characterId, totalPrice, bool:useBank, playerid, sessionToken, shopId, amount, const itemName[])
{
	if (totalPrice <= 0)
	{
		if (VRP_IsPlayerSessionValid(playerid, sessionToken)) ShopPurchasePending[playerid] = false;
		return 1;
	}
	new query[192];
	if (useBank)
		mysql_format(VRP_GetDatabase(), query, sizeof(query),
			"UPDATE vrp_characters SET bank = bank + %d WHERE id = %d", totalPrice, characterId);
	else
		mysql_format(VRP_GetDatabase(), query, sizeof(query),
			"UPDATE vrp_characters SET cash = cash + %d WHERE id = %d", totalPrice, characterId);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnShopPurchaseRefunded", "ddddddds",
		playerid, sessionToken, characterId, shopId, amount, totalPrice, useBank, itemName);
	return 1;
}

forward VRP_Internal_OnShopPurchaseRefunded(playerid, sessionToken, characterId, shopId, amount, totalPrice, bool:useBank, const itemName[]);
public VRP_Internal_OnShopPurchaseRefunded(playerid, sessionToken, characterId, shopId, amount, totalPrice, bool:useBank, const itemName[])
{
	new bool:refunded = (cache_affected_rows() > 0);
	if (refunded && useBank)
	{
		new logQuery[256];
		mysql_format(VRP_GetDatabase(), logQuery, sizeof(logQuery),
			"INSERT INTO vrp_bank_transactions (character_id, type, amount, description) VALUES (%d, 'credit', %d, 'Shop Purchase Refund')",
			characterId, totalPrice);
		mysql_tquery(VRP_GetDatabase(), logQuery);
	}
	if (refunded && VRP_IsCharacterLoaded(playerid)
		&& VRP_GetCharacterID(playerid) == characterId && VRP_IsEconomyLoaded(playerid))
	{
		if (useBank)
			VRP_ApplyBankBalanceUpdate(playerid, VRP_GetBank(playerid) + totalPrice, "Shop Purchase Refund");
		else
			VRP_ApplyCashBalanceUpdate(playerid, VRP_GetCash(playerid) + totalPrice, "Shop Purchase Refund");
	}
	if (VRP_IsPlayerSessionValid(playerid, sessionToken))
	{
		ShopPurchasePending[playerid] = false;
		CallLocalFunction("VRP_OnShopItemPurchaseResult", "ddsddd", playerid, shopId, itemName, amount, totalPrice, 0);
	}
	return refunded;
}

hook OnPlayerConnect(playerid)
{
	ShopPurchasePending[playerid] = false;
	return 1;
}

hook OnPlayerDisconnect(playerid, reason)
{
	ShopPurchasePending[playerid] = false;
	return 1;
}
