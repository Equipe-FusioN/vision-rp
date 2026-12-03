#if defined _vrp_police_included
	#endinput
#endif
#define _vrp_police_included

#include <YSI_Coding\y_hooks>

static bool:PlayerCuffed[MAX_PLAYERS];
static PlayerEscortedBy[MAX_PLAYERS] = {INVALID_PLAYER_ID, ...};
static PlayerEscortedBySession[MAX_PLAYERS];
static PlayerPrisonTimeSec[MAX_PLAYERS];
static bool:PlayerPrisonDataLoaded[MAX_PLAYERS];
static bool:PlayerJailMutationPending[MAX_PLAYERS];

forward VRP_OnPlayerPoliceJailLoaded(playerid, characterId);
stock bool:VRP_IsPlayerPoliceJailLoaded(playerid)
{
	return (VRP_IsCharacterLoaded(playerid) && PlayerPrisonDataLoaded[playerid]);
}

// Callbacks Headless
forward VRP_OnPlayerCuffChanged(playerid, officerid, bool:cuffed);
forward VRP_OnPlayerJailed(playerid, officerid, seconds, const reason[]);
forward VRP_OnPlayerReleasedFromJail(playerid);
forward VRP_OnCriminalRecordAdded(targetCharId, officerCharId, const offense[], fineAmount, jailSeconds);
forward VRP_OnPlayerJailMutationResult(playerid, characterId, seconds, bool:success);
forward VRP_OnCriminalRecordAddResult(targetCharId, bool:success);

// Algemas
stock bool:VRP_IsPlayerCuffed(playerid)
{
	return (VRP_IsCharacterLoaded(playerid) && PlayerCuffed[playerid]);
}

stock bool:VRP_SetPlayerCuffed(playerid, bool:cuffed, officerid = INVALID_PLAYER_ID)
{
	if (!VRP_IsCharacterLoaded(playerid)) return false;

	PlayerCuffed[playerid] = cuffed;
	if (cuffed)
	{
		SetPlayerSpecialAction(playerid, SPECIAL_ACTION_CUFFED);
		TogglePlayerControllable(playerid, false);
	}
	else
	{
		SetPlayerSpecialAction(playerid, SPECIAL_ACTION_NONE);
		TogglePlayerControllable(playerid, true);
		PlayerEscortedBy[playerid] = INVALID_PLAYER_ID;
		PlayerEscortedBySession[playerid] = 0;
	}

	CallLocalFunction("VRP_OnPlayerCuffChanged", "ddb", playerid, officerid, cuffed);
	return true;
}

// Arrastar / Escoltar jogador algemado
stock bool:VRP_SetPlayerEscort(playerid, officerid)
{
	if (playerid == officerid || !VRP_IsCharacterLoaded(playerid) || !PlayerCuffed[playerid]
		|| !VRP_IsCharacterLoaded(officerid)) return false;
	PlayerEscortedBy[playerid] = officerid;
	PlayerEscortedBySession[playerid] = VRP_GetPlayerSessionToken(officerid);
	return true;
}

ptask VRP_PoliceEscortTask[500](playerid)
{
	new officer = PlayerEscortedBy[playerid];
	if (officer == INVALID_PLAYER_ID) return;
	if (!VRP_IsCharacterLoaded(playerid)
		|| !VRP_IsPlayerSessionValid(officer, PlayerEscortedBySession[playerid])
		|| !PlayerCuffed[playerid] || IsPlayerInAnyVehicle(playerid))
	{
		PlayerEscortedBy[playerid] = INVALID_PLAYER_ID;
		PlayerEscortedBySession[playerid] = 0;
		return;
	}

	new Float:x, Float:y, Float:z, Float:a;
	GetPlayerPos(officer, x, y, z);
	GetPlayerFacingAngle(officer, a);

	// Mantém o detido logo atrás do policial
	x -= (1.2 * floatsin(-a, degrees));
	y -= (1.2 * floatcos(-a, degrees));

	SetPlayerInterior(playerid, GetPlayerInterior(officer));
	SetPlayerVirtualWorld(playerid, GetPlayerVirtualWorld(officer));
	SetPlayerPos(playerid, x, y, z);
}

// Prisão Policial (Penitenciária)
stock VRP_GetPlayerJailTime(playerid)
{
	if (!VRP_IsPlayerPoliceJailLoaded(playerid)) return 0;
	return PlayerPrisonTimeSec[playerid];
}

stock bool:VRP_JailPlayer(playerid, seconds, officerid = INVALID_PLAYER_ID, const reason[] = "Crime")
{
	if (!VRP_IsPlayerPoliceJailLoaded(playerid) || seconds <= 0
		|| PlayerJailMutationPending[playerid] || strlen(reason) >= 128) return false;
	PlayerJailMutationPending[playerid] = true;
	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_characters` SET `jail_time_sec` = %d WHERE `id` = %d",
		seconds, VRP_GetCharacterID(playerid));
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnJailSaved", "ddddds",
		playerid, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid), seconds, officerid, reason);
	return true;
}

forward VRP_Internal_OnJailSaved(playerid, sessionToken, characterId, seconds, officerid, const reason[]);
public VRP_Internal_OnJailSaved(playerid, sessionToken, characterId, seconds, officerid, const reason[])
{
	new bool:success = (mysql_errno(VRP_GetDatabase()) == 0);
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken) || !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId) return 0;
	PlayerJailMutationPending[playerid] = false;
	if (success)
	{
		PlayerPrisonTimeSec[playerid] = seconds;
		if (PlayerCuffed[playerid]) VRP_SetPlayerCuffed(playerid, false);
		CallLocalFunction("VRP_OnPlayerJailed", "ddds", playerid, officerid, seconds, reason);
	}
	CallLocalFunction("VRP_OnPlayerJailMutationResult", "dddd", playerid, characterId, seconds, success);
	return success;
}

stock VRP_ReducePlayerJailTime(playerid, reduceSeconds)
{
	if (!VRP_IsPlayerPoliceJailLoaded(playerid) || PlayerJailMutationPending[playerid]
		|| PlayerPrisonTimeSec[playerid] <= 0 || reduceSeconds <= 0) return 0;
	new nextSeconds = PlayerPrisonTimeSec[playerid] - reduceSeconds;
	if (nextSeconds < 0) nextSeconds = 0;
	PlayerJailMutationPending[playerid] = true;
	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_characters` SET `jail_time_sec` = %d WHERE `id` = %d",
		nextSeconds, VRP_GetCharacterID(playerid));
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnJailTimeReduced", "dddd",
		playerid, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid), nextSeconds);
	return nextSeconds;
}

forward VRP_Internal_OnJailTimeReduced(playerid, sessionToken, characterId, seconds);
public VRP_Internal_OnJailTimeReduced(playerid, sessionToken, characterId, seconds)
{
	new bool:success = (mysql_errno(VRP_GetDatabase()) == 0);
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken) || !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId) return 0;
	PlayerJailMutationPending[playerid] = false;
	if (!success) return 0;
	PlayerPrisonTimeSec[playerid] = seconds;
	if (seconds == 0) CallLocalFunction("VRP_OnPlayerReleasedFromJail", "d", playerid);
	CallLocalFunction("VRP_OnPlayerJailMutationResult", "dddd", playerid, characterId, seconds, success);
	return 1;
}

ptask VRP_PoliceJailTick[1000](playerid)
{
	if (!VRP_IsPlayerPoliceJailLoaded(playerid) || PlayerPrisonTimeSec[playerid] <= 0
		|| PlayerJailMutationPending[playerid]) return;
	if (PlayerPrisonTimeSec[playerid] > 1)
	{
		PlayerPrisonTimeSec[playerid]--;
		return;
	}
	PlayerJailMutationPending[playerid] = true;
	new query[128];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_characters` SET `jail_time_sec` = 0 WHERE `id` = %d",
		VRP_GetCharacterID(playerid));
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Intern_OnJailReleasedSaved", "ddd",
		playerid, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid));
}

forward VRP_Intern_OnJailReleasedSaved(playerid, sessionToken, characterId);
public VRP_Intern_OnJailReleasedSaved(playerid, sessionToken, characterId)
{
	new bool:success = (mysql_errno(VRP_GetDatabase()) == 0);
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken) || !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId) return 0;
	PlayerJailMutationPending[playerid] = false;
	if (!success) return 0;
	PlayerPrisonTimeSec[playerid] = 0;
	CallLocalFunction("VRP_OnPlayerReleasedFromJail", "d", playerid);
	CallLocalFunction("VRP_OnPlayerJailMutationResult", "dddd", playerid, characterId, 0, 1);
	return 1;
}

// Ficha Criminal / MDT
stock VRP_AddCriminalRecord(targetCharId, officerCharId, const offense[], fineAmount = 0, jailSeconds = 0)
{
	if (targetCharId <= 0 || officerCharId < 0 || !strlen(offense) || strlen(offense) >= 128
		|| fineAmount < 0 || jailSeconds < 0) return 0;
	new query[384];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"INSERT INTO `vrp_criminal_records` (`character_id`, `officer_char_id`, `offense`, `fine_amount`, `jail_seconds`) VALUES (%d, %d, '%e', %d, %d)",
		targetCharId, officerCharId, offense, fineAmount, jailSeconds);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Intern_OnCriminalRecordSave", "ddsdd", targetCharId, officerCharId, offense, fineAmount, jailSeconds);
	return 1;
}

forward VRP_Intern_OnCriminalRecordSave(targetCharId, officerCharId, const offense[], fineAmount, jailSeconds);
public VRP_Intern_OnCriminalRecordSave(targetCharId, officerCharId, const offense[], fineAmount, jailSeconds)
{
	new bool:success = (mysql_errno(VRP_GetDatabase()) == 0 && cache_affected_rows() > 0);
	if (success)
		CallLocalFunction("VRP_OnCriminalRecordAdded", "ddsdd", targetCharId, officerCharId, offense, fineAmount, jailSeconds);
	CallLocalFunction("VRP_OnCriminalRecordAddResult", "dd", targetCharId, success);
	return success;
}

hook VRP_OnCharacterLoaded(playerid, characterId)
{
	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT `jail_time_sec` FROM `vrp_characters` WHERE `id` = %d LIMIT 1",
		characterId
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnJailLoad", "ddd", playerid, VRP_GetPlayerSessionToken(playerid), characterId);
	return 1;
}

forward VRP_Internal_OnJailLoad(playerid, sessionToken, characterId);
public VRP_Internal_OnJailLoad(playerid, sessionToken, characterId)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId
		|| cache_num_rows() == 0) return 0;
	cache_get_value_name_int(0, "jail_time_sec", PlayerPrisonTimeSec[playerid]);
	PlayerPrisonDataLoaded[playerid] = true;
	CallLocalFunction("VRP_OnPlayerPoliceJailLoaded", "dd", playerid, characterId);

	if (PlayerPrisonTimeSec[playerid] > 0)
	{
		CallLocalFunction("VRP_OnPlayerJailed", "ddds", playerid, INVALID_PLAYER_ID, PlayerPrisonTimeSec[playerid], "Pending Sentence");
	}
	return 1;
}

hook OnPlayerConnect(playerid)
{
	PlayerCuffed[playerid] = false;
	PlayerEscortedBy[playerid] = INVALID_PLAYER_ID;
	PlayerEscortedBySession[playerid] = 0;
	PlayerPrisonTimeSec[playerid] = 0;
	PlayerPrisonDataLoaded[playerid] = false;
	PlayerJailMutationPending[playerid] = false;
	return 1;
}

hook OnPlayerDisconnect(playerid, reason)
{
	PlayerEscortedBy[playerid] = INVALID_PLAYER_ID;
	PlayerEscortedBySession[playerid] = 0;
	for (new i = 0; i < MAX_PLAYERS; i++)
	{
		if (PlayerEscortedBy[i] == playerid)
		{
			PlayerEscortedBy[i] = INVALID_PLAYER_ID;
			PlayerEscortedBySession[i] = 0;
		}
	}

	if (VRP_IsPlayerPoliceJailLoaded(playerid) && PlayerPrisonTimeSec[playerid] > 0
		&& !PlayerJailMutationPending[playerid])
	{
		new query[160];
		mysql_format(VRP_GetDatabase(), query, sizeof(query),
			"UPDATE `vrp_characters` SET `jail_time_sec` = %d WHERE `id` = %d",
			PlayerPrisonTimeSec[playerid], VRP_GetCharacterID(playerid));
		mysql_tquery(VRP_GetDatabase(), query, "VRP_Intern_OnJailDisconnectSave", "dd",
			VRP_GetCharacterID(playerid), PlayerPrisonTimeSec[playerid]);
	}
	return 1;
}

forward VRP_Intern_OnJailDisconnectSave(characterId, seconds);
public VRP_Intern_OnJailDisconnectSave(characterId, seconds)
{
	#pragma unused characterId
	#pragma unused seconds
	return (mysql_errno(VRP_GetDatabase()) == 0);
}
