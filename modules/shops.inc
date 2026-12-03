#if defined _vrp_shops_included
	#endinput
#endif
#define _vrp_shops_included

enum E_VRP_SHOP_DEF
{
	bool:sDefExists,
	sDefName[32],
	sDefFactionId, // 0 = Pública, > 0 = Restrita a uma facção
	sDefItemCount,
	sDefItemPrice[VRP_MAX_SHOP_ITEMS]
};

static RegisteredShops[VRP_MAX_SHOPS][E_VRP_SHOP_DEF];
static ShopItemNames[VRP_MAX_SHOPS][VRP_MAX_SHOP_ITEMS][32];

// Callback Headless
forward VRP_OnShopItemPurchased(playerid, shopId, const itemName[], amount, totalPrice);

// Registrar uma nova loja (chamado no OnGameModeInit)
stock VRP_RegisterShop(const shopName[], factionId = 0)
{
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

// Adicionar item ao catálogo de uma loja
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

// Getters para o Gamemode montar a UI (Dialog / TextDraw)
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

// Comprar item de uma loja (retorna: 1 = Sucesso, 0 = Erro genérico, -1 = Sem dinheiro, -2 = Inventário cheio, -3 = Sem permissão de facção)
stock VRP_BuyShopItem(playerid, shopId, slot, amount = 1, bool:useBank = false)
{
	if (!VRP_IsCharacterLoaded(playerid) || !VRP_IsEconomyLoaded(playerid)
		|| !VRP_IsInventoryLoaded(playerid) || amount <= 0) return 0;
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

	if (useBank)
	{
		if (VRP_GetBank(playerid) < totalPrice) return -1;
	}
	else
	{
		if (VRP_GetCash(playerid) < totalPrice) return -1;
	}

	// Cobra primeiro para não entregar itens se a operação financeira falhar.
	if (totalPrice > 0)
	{
		if (useBank)
		{
			if (!VRP_TakeBank(playerid, totalPrice, "Shop Purchase")) return -1;
		}
		else if (!VRP_TakeCash(playerid, totalPrice, "Shop Purchase")) return -1;
	}

	if (!VRP_GiveItem(playerid, ShopItemNames[shopId][slot], amount))
	{
		// Estorna o pagamento se o inventário não aceitar o item.
		if (totalPrice > 0)
		{
			if (useBank)
				VRP_GiveBank(playerid, totalPrice, "Shop Purchase Refund");
			else
				VRP_GiveCash(playerid, totalPrice, "Shop Purchase Refund");
		}
		return -2;
	}

	CallLocalFunction("VRP_OnShopItemPurchased", "ddsdd", playerid, shopId, ShopItemNames[shopId][slot], amount, totalPrice);
	return 1;
}
