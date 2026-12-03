#if defined _vrp_factions_included
	#endinput
#endif
#define _vrp_factions_included

#include <YSI_Coding\y_hooks>

enum E_VRP_FACTION_DATA
{
	bool:facExists,
	facName[32],
	facType[16], // ex: "police", "medic", "gang", "job"
	Group:facGroup,
	facRankSalary[VRP_MAX_FACTION_RANKS]
};

static FactionData[VRP_MAX_FACTIONS][E_VRP_FACTION_DATA];
static PlayerFaction[MAX_PLAYERS];
static PlayerFactionRank[MAX_PLAYERS];
static bool:PlayerOnDuty[MAX_PLAYERS];
static bool:PlayerFactionLoaded[MAX_PLAYERS];
static bool:PlayerFactionMutationPending[MAX_PLAYERS];

forward VRP_OnPlayerFactionLoaded(playerid, characterId);
stock bool:VRP_IsPlayerFactionLoaded(playerid)
{
	return (VRP_IsCharacterLoaded(playerid) && PlayerFactionLoaded[playerid]);
}

// Callbacks Headless
forward VRP_OnPlayerFactionChanged(playerid, factionId, rank);
forward VRP_OnPlayerFactionChangeResult(playerid, factionId, rank, bool:success);
forward VRP_OnPlayerDutyChanged(playerid, bool:onDuty);
forward VRP_OnPlayerPaycheckReceived(playerid, amount);

stock VRP_RegisterFaction(const name[], const type[] = "job")
{
	for (new i = 1; i < VRP_MAX_FACTIONS; i++) // 0 = Civil / Desempregado
	{
		if (!FactionData[i][facExists])
		{
			FactionData[i][facExists] = true;
			format(FactionData[i][facName], 32, "%s", name);
			format(FactionData[i][facType], 16, "%s", type);
			FactionData[i][facGroup] = Group_Create(name);
			return i;
		}
	}
	return -1;
}

stock VRP_SetFactionRankSalary(factionId, rank, salary)
{
	if (factionId <= 0 || factionId >= VRP_MAX_FACTIONS || !FactionData[factionId][facExists]) return 0;
	if (rank < 0 || rank >= VRP_MAX_FACTION_RANKS || salary < 0) return 0;

	FactionData[factionId][facRankSalary][rank] = salary;
	return 1;
}

stock VRP_GetPlayerFaction(playerid)
{
	if (!VRP_IsPlayerFactionLoaded(playerid)) return 0;
	return PlayerFaction[playerid];
}

stock VRP_GetPlayerFactionRank(playerid)
{
	if (!VRP_IsPlayerFactionLoaded(playerid)) return 0;
	return PlayerFactionRank[playerid];
}

stock bool:VRP_IsPlayerOnDuty(playerid)
{
	return (VRP_IsPlayerFactionLoaded(playerid) && PlayerOnDuty[playerid]);
}

stock bool:VRP_SetPlayerFaction(playerid, factionId, rank = 0)
{
	if (!VRP_IsPlayerFactionLoaded(playerid) || PlayerFactionMutationPending[playerid]) return false;
	if (factionId < 0 || factionId >= VRP_MAX_FACTIONS) return false;
	if (rank < 0 || rank >= VRP_MAX_FACTION_RANKS) return false;
	if (factionId > 0 && !FactionData[factionId][facExists]) return false;

	new oldFaction = PlayerFaction[playerid];
	new oldRank = PlayerFactionRank[playerid];
	new oldDuty = PlayerOnDuty[playerid];

	if (oldFaction > 0 && FactionData[oldFaction][facExists])
		Group_SetPlayer(FactionData[oldFaction][facGroup], playerid, false);

	PlayerFaction[playerid] = factionId;
	PlayerFactionRank[playerid] = rank;
	PlayerOnDuty[playerid] = false;
	if (factionId > 0 && FactionData[factionId][facExists])
		Group_SetPlayer(FactionData[factionId][facGroup], playerid, true);

	PlayerFactionMutationPending[playerid] = true;
	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_characters` SET `faction_id` = %d, `faction_rank` = %d WHERE `id` = %d",
		factionId, rank, VRP_GetCharacterID(playerid)
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Intern_OnPlayerGroupChange", "dddddddd",
		playerid, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid),
		oldFaction, oldRank, oldDuty, factionId, rank);
	return true;
}

forward VRP_Intern_OnPlayerGroupChange(playerid, sessionToken, characterId, oldFaction, oldRank, bool:oldDuty, newFaction, newRank);
public VRP_Intern_OnPlayerGroupChange(playerid, sessionToken, characterId, oldFaction, oldRank, bool:oldDuty, newFaction, newRank)
{
	new bool:success = (mysql_errno(VRP_GetDatabase()) == 0);
	if (VRP_IsPlayerSessionValid(playerid, sessionToken)
		&& VRP_IsCharacterLoaded(playerid) && VRP_GetCharacterID(playerid) == characterId)
	{
		PlayerFactionMutationPending[playerid] = false;
		if (!success)
		{
			if (newFaction > 0 && FactionData[newFaction][facExists])
				Group_SetPlayer(FactionData[newFaction][facGroup], playerid, false);
			PlayerFaction[playerid] = oldFaction;
			PlayerFactionRank[playerid] = oldRank;
			PlayerOnDuty[playerid] = oldDuty;
			if (oldFaction > 0 && FactionData[oldFaction][facExists])
				Group_SetPlayer(FactionData[oldFaction][facGroup], playerid, true);
		}
		else CallLocalFunction("VRP_OnPlayerFactionChanged", "ddd", playerid, newFaction, newRank);
		CallLocalFunction("VRP_OnPlayerFactionChangeResult", "dddd", playerid, newFaction, newRank, success);
	}
	return success;
}

stock VRP_SetPlayerDuty(playerid, bool:onDuty)
{
	if (!VRP_IsPlayerFactionLoaded(playerid) || PlayerFactionMutationPending[playerid] || PlayerFaction[playerid] <= 0) return 0;
	PlayerOnDuty[playerid] = onDuty;
	CallLocalFunction("VRP_OnPlayerDutyChanged", "db", playerid, onDuty);
	return 1;
}

// Timer de Salário Automático
ptask VRP_PaycheckTask[VRP_PAYCHECK_INTERVAL](playerid)
{
	if (!VRP_IsPlayerFactionLoaded(playerid) || !PlayerOnDuty[playerid]) return;

	new facId = PlayerFaction[playerid];
	new rank = PlayerFactionRank[playerid];

	if (facId > 0 && FactionData[facId][facExists] && rank >= 0 && rank < VRP_MAX_FACTION_RANKS)
	{
		new salary = FactionData[facId][facRankSalary][rank];
		if (salary > 0)
		{
			VRP_GiveBank(playerid, salary, "Faction Paycheck");
			CallLocalFunction("VRP_OnPlayerPaycheckReceived", "dd", playerid, salary);
		}
	}
}

hook VRP_OnCharacterLoaded(playerid, characterId)
{
	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT `faction_id`, `faction_rank` FROM `vrp_characters` WHERE `id` = %d LIMIT 1",
		characterId
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnFacLoaded", "ddd", playerid, VRP_GetPlayerSessionToken(playerid), characterId);
	return 1;
}

forward VRP_Internal_OnFacLoaded(playerid, sessionToken, characterId);
public VRP_Internal_OnFacLoaded(playerid, sessionToken, characterId)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId
		|| cache_num_rows() == 0) return 0;

	new facId, rank;
	cache_get_value_name_int(0, "faction_id", facId);
	cache_get_value_name_int(0, "faction_rank", rank);

	if (facId < 0 || facId >= VRP_MAX_FACTIONS
		|| (facId > 0 && !FactionData[facId][facExists])) facId = 0;
	if (rank < 0 || rank >= VRP_MAX_FACTION_RANKS) rank = 0;

	PlayerFaction[playerid] = facId;
	PlayerFactionRank[playerid] = rank;
	PlayerOnDuty[playerid] = false;
	PlayerFactionLoaded[playerid] = true;

	if (facId > 0 && facId < VRP_MAX_FACTIONS && FactionData[facId][facExists])
	{
		Group_SetPlayer(FactionData[facId][facGroup], playerid, true);
	}
	CallLocalFunction("VRP_OnPlayerFactionLoaded", "dd", playerid, characterId);
	return 1;
}

hook OnPlayerConnect(playerid)
{
	PlayerFaction[playerid] = 0;
	PlayerFactionRank[playerid] = 0;
	PlayerOnDuty[playerid] = false;
	PlayerFactionLoaded[playerid] = false;
	PlayerFactionMutationPending[playerid] = false;
	return 1;
}
