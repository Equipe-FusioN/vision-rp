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
	if (!strlen(recipeName) || VRP_GetItemIdByName(resultItem) == -1
		|| resultAmount <= 0 || craftTimeMs <= 0) return -1;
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
	if (recipeId < 0 || recipeId >= VRP_MAX_CRAFT_RECIPES || !CraftRecipes[recipeId][recExists]
		|| VRP_GetItemIdByName(itemName) == -1 || amount <= 0) return false;

	new idx = CraftRecipes[recipeId][recIngredientCount];
	if (idx >= VRP_MAX_RECIPE_INGREDIENTS) return false;

	format(CraftRecipeIngItem[recipeId][idx], 32, "%s", itemName);
	CraftRecipes[recipeId][recIngAmount][idx] = amount;
	CraftRecipes[recipeId][recIngredientCount]++;
	return true;
}

static stock bool:VRP_Intern_HasRecipeIngredient(playerid, recipeId)
{
	for (new i = 0; i < CraftRecipes[recipeId][recIngredientCount]; i++)
	{
		new bool:alreadyChecked = false;
		for (new previous = 0; previous < i; previous++)
		{
			if (!strcmp(CraftRecipeIngItem[recipeId][previous], CraftRecipeIngItem[recipeId][i], false))
			{
				alreadyChecked = true;
				break;
			}
		}
		if (alreadyChecked) continue;

		new requiredAmount = 0;
		for (new itemIndex = 0; itemIndex < CraftRecipes[recipeId][recIngredientCount]; itemIndex++)
		{
			if (!strcmp(CraftRecipeIngItem[recipeId][itemIndex], CraftRecipeIngItem[recipeId][i], false))
				requiredAmount += CraftRecipes[recipeId][recIngAmount][itemIndex];
		}
		if (!VRP_HasItem(playerid, CraftRecipeIngItem[recipeId][i], requiredAmount)) return false;
	}
	return true;
}

static stock bool:VRP_Internal_ConsumeRecipe(playerid, recipeId)
{
	for (new i = 0; i < CraftRecipes[recipeId][recIngredientCount]; i++)
	{
		new bool:alreadyConsumed = false;
		for (new previous = 0; previous < i; previous++)
		{
			if (!strcmp(CraftRecipeIngItem[recipeId][previous], CraftRecipeIngItem[recipeId][i], false))
			{
				alreadyConsumed = true;
				break;
			}
		}
		if (alreadyConsumed) continue;

		new requiredAmount = 0;
		for (new itemIndex = 0; itemIndex < CraftRecipes[recipeId][recIngredientCount]; itemIndex++)
		{
			if (!strcmp(CraftRecipeIngItem[recipeId][itemIndex], CraftRecipeIngItem[recipeId][i], false))
				requiredAmount += CraftRecipes[recipeId][recIngAmount][itemIndex];
		}

		for (new inventorySlot = 0; inventorySlot < VRP_DEFAULT_INV_SLOTS && requiredAmount > 0; inventorySlot++)
		{
			new slotItem[32], amountInSlot;
			if (VRP_GetInventorySlotData(playerid, inventorySlot, slotItem, sizeof(slotItem), amountInSlot)
				&& !strcmp(slotItem, CraftRecipeIngItem[recipeId][i], false))
			{
				new takeAmount = (amountInSlot >= requiredAmount) ? requiredAmount : amountInSlot;
				if (!VRP_RemoveItemFromSlot(playerid, inventorySlot, takeAmount)) return false;
				requiredAmount -= takeAmount;
			}
		}
		if (requiredAmount > 0) return false;
	}
	return true;
}

stock bool:VRP_CanPlayerCraft(playerid, recipeId)
{
	if (!VRP_IsCharacterLoaded(playerid) || !VRP_IsInventoryLoaded(playerid)) return false;
	if (recipeId < 0 || recipeId >= VRP_MAX_CRAFT_RECIPES || !CraftRecipes[recipeId][recExists]) return false;
	if (PlayerCrafting[playerid]) return false;
	return VRP_Intern_HasRecipeIngredient(playerid, recipeId);
}

stock bool:VRP_StartCrafting(playerid, recipeId)
{
	if (!VRP_CanPlayerCraft(playerid, recipeId)) return false;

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
	if (!VRP_IsCharacterLoaded(playerid) || !VRP_IsInventoryLoaded(playerid)
		|| !PlayerCrafting[playerid]) return 0;

	if (recipeId < 0 || recipeId >= VRP_MAX_CRAFT_RECIPES || !CraftRecipes[recipeId][recExists]
		|| !VRP_Intern_HasRecipeIngredient(playerid, recipeId))
	{
		PlayerCrafting[playerid] = false;
		CallLocalFunction("VRP_OnCraftCancelled", "dd", playerid, recipeId);
		return 0;
	}

	if (!VRP_Internal_ConsumeRecipe(playerid, recipeId))
	{
		PlayerCrafting[playerid] = false;
		CallLocalFunction("VRP_OnCraftCancelled", "dd", playerid, recipeId);
		return 0;
	}

	if (!VRP_GiveItem(playerid, CraftRecipes[recipeId][recResultItem], CraftRecipes[recipeId][recResultAmount]))
	{
		// Se o resultado não couber, devolve os ingredientes consumidos.
		for (new i = 0; i < CraftRecipes[recipeId][recIngredientCount]; i++)
		{
			VRP_GiveItem(playerid, CraftRecipeIngItem[recipeId][i], CraftRecipes[recipeId][recIngAmount][i]);
		}
		PlayerCrafting[playerid] = false;
		CallLocalFunction("VRP_OnCraftCancelled", "dd", playerid, recipeId);
		return 0;
	}

	PlayerCrafting[playerid] = false;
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
