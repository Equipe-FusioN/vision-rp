#if defined _vrp_character_included
	#endinput
#endif
#define _vrp_character_included

#include <YSI_Coding\y_hooks>

enum E_VRP_CHARACTER_DATA
{
	charID,
	charName[MAX_PLAYER_NAME],
	charSkin,
	Float:charPosX,
	Float:charPosY,
	Float:charPosZ,
	Float:charPosA,
	charInterior,
	charVW,
	Float:charHealth,
	Float:charArmour,
	charSessionToken,
	bool:charLoaded,
	bool:charPending
};

static CharacterData[MAX_PLAYERS][E_VRP_CHARACTER_DATA];
new Iterator:VRP_ActiveChars<MAX_PLAYERS>;

forward VRP_OnCharacterCreated(playerid, characterId);
forward VRP_OnCharacterCreationFailed(playerid);
forward VRP_OnCharacterNotFound(playerid);
forward VRP_OnCharacterLoadFailed(playerid);
forward VRP_OnCharacterLoaded(playerid, characterId);
forward VRP_OnCharacterSaved(playerid, characterId);
forward VRP_OnCharacterSaveResult(playerid, characterId, bool:success);
forward VRP_OnCharacterSaveQueued(playerid, characterId);

stock bool:VRP_IsCharacterLoaded(playerid)
{
	return (IsPlayerConnected(playerid) && CharacterData[playerid][charLoaded]
		&& CharacterData[playerid][charID] > 0
		&& CharacterData[playerid][charSessionToken] == VRP_GetPlayerSessionToken(playerid));
}

stock VRP_GetCharacterID(playerid)
{
	if (!VRP_IsCharacterLoaded(playerid)) return 0;
	return CharacterData[playerid][charID];
}

stock VRP_GetCharacterName(playerid, name[], len = sizeof(name))
{
	if (!VRP_IsCharacterLoaded(playerid))
	{
		if (len > 0) name[0] = '\0';
		return 0;
	}
	format(name, len, "%s", CharacterData[playerid][charName]);
	return 1;
}

stock VRP_GetCharacterLastPos(playerid, &Float:x, &Float:y, &Float:z, &Float:a, &interior, &vw)
{
	if (!VRP_IsCharacterLoaded(playerid)) return 0;
	x = CharacterData[playerid][charPosX];
	y = CharacterData[playerid][charPosY];
	z = CharacterData[playerid][charPosZ];
	a = CharacterData[playerid][charPosA];
	interior = CharacterData[playerid][charInterior];
	vw = CharacterData[playerid][charVW];
	return 1;
}

// Cria o único personagem da conta. O nome é sempre o username autenticado.
stock VRP_CreateCharacter(playerid, skin, Float:x, Float:y, Float:z, Float:a = 0.0)
{
	if (!VRP_IsAccountLogged(playerid) || VRP_IsCharacterLoaded(playerid)
		|| CharacterData[playerid][charPending] || skin < 0 || skin > 311) return 0;

	new username[MAX_PLAYER_NAME];
	if (!VRP_GetAccountUsername(playerid, username, sizeof(username)) || !strlen(username)) return 0;

	CharacterData[playerid][charPending] = true;

	new query[384];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"INSERT INTO vrp_characters (account_id, name, skin, pos_x, pos_y, pos_z, pos_a) "
		"VALUES (%d, '%e', %d, %f, %f, %f, %f)",
		VRP_GetAccountID(playerid), username, skin, x, y, z, a
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnCharCreate", "ddd",
		playerid, VRP_GetPlayerSessionToken(playerid), VRP_GetAccountID(playerid)
	);
	return 1;
}

forward VRP_Internal_OnCharCreate(playerid, sessionToken, accountId);
public VRP_Internal_OnCharCreate(playerid, sessionToken, accountId)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)) return 0;

	// A sessão ainda é a mesma, então podemos limpar a pendência mesmo se a
	// conta tiver sido invalidada antes da resposta do banco.
	CharacterData[playerid][charPending] = false;
	if (!VRP_IsAccountLogged(playerid) || VRP_GetAccountID(playerid) != accountId) return 0;
	new characterId = cache_insert_id();
	if (characterId <= 0)
	{
		CallLocalFunction("VRP_OnCharacterCreationFailed", "d", playerid);
		return 1;
	}

	CallLocalFunction("VRP_OnCharacterCreated", "dd", playerid, characterId);
	return 1;
}

// Carrega o personagem único associado à conta autenticada.
stock VRP_LoadCharacter(playerid)
{
	if (!VRP_IsAccountLogged(playerid) || VRP_IsCharacterLoaded(playerid)
		|| CharacterData[playerid][charPending]) return 0;

	CharacterData[playerid][charPending] = true;

	new query[192];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT * FROM vrp_characters WHERE account_id = %d LIMIT 1",
		VRP_GetAccountID(playerid)
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnCharLoad", "ddd",
		playerid, VRP_GetPlayerSessionToken(playerid), VRP_GetAccountID(playerid)
	);
	return 1;
}

forward VRP_Internal_OnCharLoad(playerid, sessionToken, accountId);
public VRP_Internal_OnCharLoad(playerid, sessionToken, accountId)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)) return 0;
	if (!VRP_IsAccountLogged(playerid) || VRP_GetAccountID(playerid) != accountId)
	{
		CharacterData[playerid][charPending] = false;
		return 0;
	}

	if (cache_num_rows() == 0)
	{
		CharacterData[playerid][charPending] = false;
		CallLocalFunction("VRP_OnCharacterNotFound", "d", playerid);
		return 1;
	}

	cache_get_value_name_int(0, "id", CharacterData[playerid][charID]);
	cache_get_value_name(0, "name", CharacterData[playerid][charName], MAX_PLAYER_NAME);
	cache_get_value_name_int(0, "skin", CharacterData[playerid][charSkin]);
	cache_get_value_name_float(0, "pos_x", CharacterData[playerid][charPosX]);
	cache_get_value_name_float(0, "pos_y", CharacterData[playerid][charPosY]);
	cache_get_value_name_float(0, "pos_z", CharacterData[playerid][charPosZ]);
	cache_get_value_name_float(0, "pos_a", CharacterData[playerid][charPosA]);
	cache_get_value_name_int(0, "interior", CharacterData[playerid][charInterior]);
	cache_get_value_name_int(0, "vw", CharacterData[playerid][charVW]);
	cache_get_value_name_float(0, "health", CharacterData[playerid][charHealth]);
	cache_get_value_name_float(0, "armour", CharacterData[playerid][charArmour]);

	new currentName[MAX_PLAYER_NAME];
	GetPlayerName(playerid, currentName, sizeof(currentName));
	if (strcmp(currentName, CharacterData[playerid][charName], false)
		&& !SetPlayerName(playerid, CharacterData[playerid][charName]))
	{
		CharacterData[playerid][charID] = 0;
		CharacterData[playerid][charPending] = false;
		CharacterData[playerid][charLoaded] = false;
		CallLocalFunction("VRP_OnCharacterLoadFailed", "d", playerid);
		return 1;
	}

	CharacterData[playerid][charSessionToken] = sessionToken;
	CharacterData[playerid][charPending] = false;
	CharacterData[playerid][charLoaded] = true;
	Iter_Add(VRP_ActiveChars, playerid);

	SetPlayerSkin(playerid, CharacterData[playerid][charSkin]);

	CallLocalFunction("VRP_OnCharacterLoaded", "dd", playerid, CharacterData[playerid][charID]);
	return 1;
}

stock VRP_SaveCharacter(playerid)
{
	if (!VRP_IsCharacterLoaded(playerid) || CharacterData[playerid][charPending]) return 0;

	new Float:x, Float:y, Float:z, Float:a, Float:hp, Float:ap;
	GetPlayerPos(playerid, x, y, z);
	GetPlayerFacingAngle(playerid, a);
	GetPlayerHealth(playerid, hp);
	GetPlayerArmour(playerid, ap);

	CharacterData[playerid][charPosX] = x;
	CharacterData[playerid][charPosY] = y;
	CharacterData[playerid][charPosZ] = z;
	CharacterData[playerid][charPosA] = a;
	CharacterData[playerid][charInterior] = GetPlayerInterior(playerid);
	CharacterData[playerid][charVW] = GetPlayerVirtualWorld(playerid);
	CharacterData[playerid][charHealth] = hp;
	CharacterData[playerid][charArmour] = ap;
	CharacterData[playerid][charSkin] = GetPlayerSkin(playerid);

	new query[384];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE vrp_characters SET skin = %d, pos_x = %f, pos_y = %f, pos_z = %f, pos_a = %f, "
		"interior = %d, vw = %d, health = %f, armour = %f WHERE id = %d",
		CharacterData[playerid][charSkin], x, y, z, a,
		CharacterData[playerid][charInterior], CharacterData[playerid][charVW],
		hp, ap, CharacterData[playerid][charID]
	);
	CharacterData[playerid][charPending] = true;
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnCharacterSaved", "ddd",
		playerid, CharacterData[playerid][charSessionToken], CharacterData[playerid][charID]);
	CallLocalFunction("VRP_OnCharacterSaveQueued", "dd", playerid, CharacterData[playerid][charID]);
	return 1;
}

forward VRP_Internal_OnCharacterSaved(playerid, sessionToken, characterId);
public VRP_Internal_OnCharacterSaved(playerid, sessionToken, characterId)
{
	new bool:success = (cache_errno() == 0);
	if (VRP_IsPlayerSessionValid(playerid, sessionToken)
		&& VRP_IsCharacterLoaded(playerid) && VRP_GetCharacterID(playerid) == characterId)
	{
		CharacterData[playerid][charPending] = false;
		if (success) CallLocalFunction("VRP_OnCharacterSaved", "dd", playerid, characterId);
		CallLocalFunction("VRP_OnCharacterSaveResult", "ddd", playerid, characterId, success);
	}
	return success;
}

ptask VRP_AutoSaveTask[VRP_AUTOSAVE_INTERVAL](playerid)
{
	if (VRP_IsCharacterLoaded(playerid))
	{
		VRP_SaveCharacter(playerid);
	}
}

hook OnPlayerConnect(playerid)
{
	static const empty_char[E_VRP_CHARACTER_DATA];
	CharacterData[playerid] = empty_char;
	return 1;
}

hook OnPlayerDisconnect(playerid, reason)
{
	if (VRP_IsCharacterLoaded(playerid))
	{
		// Enfileira um snapshot final mesmo se o autosave anterior ainda estiver pendente.
		// As consultas seguem na fila da conexão MySQL; o último estado prevalece.
		CharacterData[playerid][charPending] = false;
		VRP_SaveCharacter(playerid);
		Iter_Remove(VRP_ActiveChars, playerid);
	}
	static const empty_char[E_VRP_CHARACTER_DATA];
	CharacterData[playerid] = empty_char;
	return 1;
}
