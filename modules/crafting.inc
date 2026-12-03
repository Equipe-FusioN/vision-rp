#if defined _vrp_crafting_included
	#endinput
#endif
#define _vrp_crafting_included

#include <YSI_Coding\y_hooks>

enum E_VRP_CRAFT_RECIPE
{
	bool:recExists,
	recName[32],
	recResultItem[32],
	recResultAmount,
	recCraftTimeMs,
	recIngredientCount,
	recIngAmount[VRP_MAX_RECIPE_INGREDIENTS]
};

static CraftRecipes[VRP_MAX_CRAFT_RECIPES][E_VRP_CRAFT_RECIPE];
static CraftRecipeIngItem[VRP_MAX_CRAFT_RECIPES][VRP_MAX_RECIPE_INGREDIENTS][32];
static bool:PlayerCrafting[MAX_PLAYERS];
static PlayerCraftTimer[MAX_PLAYERS] = {-1, ...};

// Callbacks Headless
forward VRP_OnCraftStarted(playerid, recipeId, const resultItem[], durationMs);
forward VRP_OnCraftCompleted(playerid, recipeId, const resultItem[], amount);
forward VRP_OnCraftCancelled(playerid, recipeId);

stock VRP_RegisterRecipe(const recipeName[], const resultItem[], resultAmount = 1, craftTimeMs = 5000)
{
	if (resultAmount <= 0 || craftTimeMs <= 0) return -1;
	for (new i = 0; i < VRP_MAX_CRAFT_RECIPES; i++)
	{
		if (!CraftRecipes[i][recExists])
		{
			CraftRecipes[i][recExists] = true;
			format(CraftRecipes[i][recName], 32, "%s", recipeName);
			format(CraftRecipes[i][recResultItem], 32, "%s", resultItem);
			CraftRecipes[i][recResultAmount] = resultAmount;
			CraftRecipes[i][recCraftTimeMs] = craftTimeMs;
			CraftRecipes[i][recIngredientCount] = 0;
			return i;
		}
	}
	return -1;
}

stock bool:VRP_AddRecipeIngredient(recipeId, const itemName[], amount = 1)
{
	if (recipeId < 0 || recipeId >= VRP_MAX_CRAFT_RECIPES || !CraftRecipes[recipeId][recExists] || amount <= 0) return false;

	new idx = CraftRecipes[recipeId][recIngredientCount];
	if (idx >= VRP_MAX_RECIPE_INGREDIENTS) return false;

	format(CraftRecipeIngItem[recipeId][idx], 32, "%s", itemName);
	CraftRecipes[recipeId][recIngAmount][idx] = amount;
	CraftRecipes[recipeId][recIngredientCount]++;
	return true;
}

stock bool:VRP_CanPlayerCraft(playerid, recipeId)
{
	if (!VRP_IsCharacterLoaded(playerid)) return false;
	if (recipeId < 0 || recipeId >= VRP_MAX_CRAFT_RECIPES || !CraftRecipes[recipeId][recExists]) return false;
	if (PlayerCrafting[playerid]) return false;

	for (new i = 0; i < CraftRecipes[recipeId][recIngredientCount]; i++)
	{
		if (!VRP_HasItem(playerid, CraftRecipeIngItem[recipeId][i], CraftRecipes[recipeId][recIngAmount][i]))
		{
			return false;
		}
	}
	return true;
}

stock bool:VRP_StartCrafting(playerid, recipeId)
{
	if (!VRP_CanPlayerCraft(playerid, recipeId)) return false;

	// Consome os ingredientes do inventário
	for (new i = 0; i < CraftRecipes[recipeId][recIngredientCount]; i++)
	{
		new reqItem[32], reqAmount;
		format(reqItem, 32, "%s", CraftRecipeIngItem[recipeId][i]);
		reqAmount = CraftRecipes[recipeId][recIngAmount][i];

		for (new s = 0; s < VRP_DEFAULT_INV_SLOTS && reqAmount > 0; s++)
		{
			new slotItem[32], slotAmt;
			if (VRP_GetInventorySlotData(playerid, s, slotItem, sizeof(slotItem), slotAmt) && !strcmp(slotItem, reqItem, false))
			{
				new take = (slotAmt >= reqAmount) ? reqAmount : slotAmt;
				VRP_RemoveItemFromSlot(playerid, s, take);
				reqAmount -= take;
			}
		}
	}

	PlayerCrafting[playerid] = true;
	PlayerCraftTimer[playerid] = SetTimerEx("VRP_Internal_FinishCraft", CraftRecipes[recipeId][recCraftTimeMs], false, "ddd",
		playerid, recipeId, VRP_GetPlayerSessionToken(playerid)
	);

	CallLocalFunction("VRP_OnCraftStarted", "ddsd", playerid, recipeId, CraftRecipes[recipeId][recResultItem], CraftRecipes[recipeId][recCraftTimeMs]);
	return true;
}

forward VRP_Internal_FinishCraft(playerid, recipeId, sessionToken);
public VRP_Internal_FinishCraft(playerid, recipeId, sessionToken)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)) return 0;
	PlayerCraftTimer[playerid] = -1;
	if (!VRP_IsCharacterLoaded(playerid) || !PlayerCrafting[playerid]) return 0;

	PlayerCrafting[playerid] = false;
	VRP_GiveItem(playerid, CraftRecipes[recipeId][recResultItem], CraftRecipes[recipeId][recResultAmount]);

	CallLocalFunction("VRP_OnCraftCompleted", "ddsd", playerid, recipeId, CraftRecipes[recipeId][recResultItem], CraftRecipes[recipeId][recResultAmount]);
	return 1;
}

hook OnPlayerDisconnect(playerid, reason)
{
	if (PlayerCrafting[playerid])
	{
		if (PlayerCraftTimer[playerid] != -1)
		{
			KillTimer(PlayerCraftTimer[playerid]);
			PlayerCraftTimer[playerid] = -1;
		}
		PlayerCrafting[playerid] = false;
	}
	return 1;
}
