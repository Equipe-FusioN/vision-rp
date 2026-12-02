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
	bool:charLoaded
};

static CharacterData[MAX_PLAYERS][E_VRP_CHARACTER_DATA];
new Iterator:VRP_ActiveChars<MAX_PLAYERS>;

// Callbacks Headless
forward VRP_OnCharacterListFetched(playerid, count);
forward VRP_OnCharacterCreated(playerid, characterId);
forward VRP_OnCharacterLoaded(playerid, characterId);
forward VRP_OnCharacterSaved(playerid, characterId);

// Getters Públicos
stock bool:VRP_IsCharacterLoaded(playerid)
{
	return (IsPlayerConnected(playerid) && CharacterData[playerid][charLoaded]);
}

stock VRP_GetCharacterID(playerid)
{
	return CharacterData[playerid][charID];
}

stock VRP_GetCharacterName(playerid, name[], len = sizeof(name))
{
	format(name, len, "%s", CharacterData[playerid][charName]);
}

stock VRP_GetCharacterLastPos(playerid, &Float:x, &Float:y, &Float:z, &Float:a, &interior, &vw)
{
	x = CharacterData[playerid][charPosX];
	y = CharacterData[playerid][charPosY];
	z = CharacterData[playerid][charPosZ];
	a = CharacterData[playerid][charPosA];
	interior = CharacterData[playerid][charInterior];
	vw = CharacterData[playerid][charVW];
}

// Listar personagens da conta (para a tela de seleção do gamemode)
stock VRP_FetchAccountCharacters(playerid)
{
	if (!VRP_IsAccountLogged(playerid)) return 0;

	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT `id`, `name`, `skin` FROM `vrp_characters` WHERE `account_id` = %d LIMIT %d",
		VRP_GetAccountID(playerid), VRP_MAX_CHARACTERS
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnCharList", "d", playerid);
	return 1;
}

forward VRP_Internal_OnCharList(playerid);
public VRP_Internal_OnCharList(playerid)
{
	if (!IsPlayerConnected(playerid)) return 0;
	CallLocalFunction("VRP_OnCharacterListFetched", "dd", playerid, cache_num_rows());
	return 1;
}

// Helper para o gamemode ler os resultados dentro de VRP_OnCharacterListFetched
stock VRP_GetFetchedCharacterInfo(rowIndex, &charId, name[], len = sizeof(name), &skin = 0)
{
	if (rowIndex < 0 || rowIndex >= cache_num_rows()) return 0;
	cache_get_value_name_int(rowIndex, "id", charId);
	cache_get_value_name(rowIndex, "name", name, len);
	cache_get_value_name_int(rowIndex, "skin", skin);
	return 1;
}

// Criar novo personagem
stock VRP_CreateCharacter(playerid, const name[], skin, Float:x, Float:y, Float:z, Float:a = 0.0)
{
	if (!VRP_IsAccountLogged(playerid)) return 0;

	new query[384];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"INSERT INTO `vrp_characters` (`account_id`, `name`, `skin`, `pos_x`, `pos_y`, `pos_z`, `pos_a`) VALUES (%d, '%e', %d, %f, %f, %f, %f)",
		VRP_GetAccountID(playerid), name, skin, x, y, z, a
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnCharCreate", "d", playerid);
	return 1;
}

forward VRP_Internal_OnCharCreate(playerid);
public VRP_Internal_OnCharCreate(playerid)
{
	if (!IsPlayerConnected(playerid)) return 0;
	CallLocalFunction("VRP_OnCharacterCreated", "dd", playerid, cache_insert_id());
	return 1;
}

// Carregar personagem selecionado
stock VRP_LoadCharacter(playerid, characterId)
{
	if (!VRP_IsAccountLogged(playerid)) return 0;

	new query[256];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT * FROM `vrp_characters` WHERE `id` = %d AND `account_id` = %d LIMIT 1",
		characterId, VRP_GetAccountID(playerid)
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnCharLoad", "d", playerid);
	return 1;
}

forward VRP_Internal_OnCharLoad(playerid);
public VRP_Internal_OnCharLoad(playerid)
{
	if (!IsPlayerConnected(playerid) || cache_num_rows() == 0) return 0;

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

	CharacterData[playerid][charLoaded] = true;
	Iter_Add(VRP_ActiveChars, playerid);

	SetPlayerName(playerid, CharacterData[playerid][charName]);
	SetPlayerSkin(playerid, CharacterData[playerid][charSkin]);

	CallLocalFunction("VRP_OnCharacterLoaded", "dd", playerid, CharacterData[playerid][charID]);
	return 1;
}

// Salvar dados do personagem
stock VRP_SaveCharacter(playerid)
{
	if (!VRP_IsCharacterLoaded(playerid)) return 0;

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
		"UPDATE `vrp_characters` SET `skin` = %d, `pos_x` = %f, `pos_y` = %f, `pos_z` = %f, `pos_a` = %f, `interior` = %d, `vw` = %d, `health` = %f, `armour` = %f WHERE `id` = %d",
		CharacterData[playerid][charSkin], x, y, z, a,
		CharacterData[playerid][charInterior], CharacterData[playerid][charVW],
		hp, ap, CharacterData[playerid][charID]
	);
	mysql_tquery(VRP_GetDatabase(), query);

	CallLocalFunction("VRP_OnCharacterSaved", "dd", playerid, CharacterData[playerid][charID]);
	return 1;
}

// Timer global de Auto-Save (YSI y_timers)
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
		VRP_SaveCharacter(playerid);
		Iter_Remove(VRP_ActiveChars, playerid);
		CharacterData[playerid][charLoaded] = false;
	}
	return 1;
}
