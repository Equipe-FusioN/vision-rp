#if defined _vrp_shops_included
	#endinput
#endif
#define _vrp_shops_included

enum E_VRP_SHOP_DEF
{
	bool:shopExists,
	shopName[32],
	shopFactionId, // 0 = Pública, > 0 = Restrita a uma facção
	shopItemCount,
	shopItemPrice[VRP_MAX_SHOP_ITEMS]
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
		if (!RegisteredShops[i][shopExists])
		{
			RegisteredShops[i][shopExists] = true;
			format(RegisteredShops[i][shopName], 32, "%s", shopName);
			RegisteredShops[i][shopFactionId] = factionId;
			RegisteredShops[i][shopItemCount] = 0;
			return i;
		}
	}
	return -1;
}

// Adicionar item ao catálogo de uma loja
stock bool:VRP_AddShopItem(shopId, const itemName[], price)
{
	if (shopId < 0 || shopId >= VRP_MAX_SHOPS || !RegisteredShops[shopId][shopExists]) return false;
	if (VRP_GetItemIdByName(itemName) == -1 || price < 0) return false;

	new idx = RegisteredShops[shopId][shopItemCount];
	if (idx >= VRP_MAX_SHOP_ITEMS) return false;

	format(ShopItemNames[shopId][idx], 32, "%s", itemName);
	RegisteredShops[shopId][shopItemPrice][idx] = price;
	RegisteredShops[shopId][shopItemCount]++;
	return true;
}

// Getters para o Gamemode montar a UI (Dialog / TextDraw)
stock VRP_GetShopItemCount(shopId)
{
	if (shopId < 0 || shopId >= VRP_MAX_SHOPS || !RegisteredShops[shopId][shopExists]) return 0;
	return RegisteredShops[shopId][shopItemCount];
}

stock bool:VRP_GetShopItemData(shopId, slot, itemName[], len = sizeof(itemName), &price = 0)
{
	if (shopId < 0 || shopId >= VRP_MAX_SHOPS || !RegisteredShops[shopId][shopExists]) return false;
	if (slot < 0 || slot >= RegisteredShops[shopId][shopItemCount]) return false;

	format(itemName, len, "%s", ShopItemNames[shopId][slot]);
	price = RegisteredShops[shopId][shopItemPrice][slot];
	return true;
}

// Comprar item de uma loja (retorna: 1 = Sucesso, 0 = Erro genérico, -1 = Sem dinheiro, -2 = Inventário cheio, -3 = Sem permissão de facção)
stock VRP_BuyShopItem(playerid, shopId, slot, amount = 1, bool:useBank = false)
{
	if (!VRP_IsCharacterLoaded(playerid) || amount <= 0) return 0;
	if (shopId < 0 || shopId >= VRP_MAX_SHOPS || !RegisteredShops[shopId][shopExists]) return 0;
	if (slot < 0 || slot >= RegisteredShops[shopId][shopItemCount]) return 0;

	new reqFaction = RegisteredShops[shopId][shopFactionId];
	if (reqFaction > 0 && VRP_GetPlayerFaction(playerid) != reqFaction)
	{
		return -3;
	}

	new totalPrice = RegisteredShops[shopId][shopItemPrice][slot] * amount;

	if (totalPrice > 0)
	{
		if (useBank)
		{
			if (VRP_GetBank(playerid) < totalPrice) return -1;
		}
		else
		{
			if (VRP_GetCash(playerid) < totalPrice) return -1;
		}
	}

	// Tenta entregar o item antes de cobrar (valida peso máximo e slots livres)
	if (!VRP_GiveItem(playerid, ShopItemNames[shopId][slot], amount))
	{
		return -2;
	}

	if (totalPrice > 0)
	{
		if (useBank)
			VRP_TakeBank(playerid, totalPrice, "Shop Purchase");
		else
			VRP_TakeCash(playerid, totalPrice, "Shop Purchase");
	}

	CallLocalFunction("VRP_OnShopItemPurchased", "ddsdd", playerid, shopId, ShopItemNames[shopId][slot], amount, totalPrice);
	return 1;
}
