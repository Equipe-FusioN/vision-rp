#if defined _vrp_account_included
	#endinput
#endif
#define _vrp_account_included

#include <YSI_Coding\y_hooks>

enum E_VRP_ACCOUNT_DATA
{
	accID,
	accUsername[MAX_PLAYER_NAME],
	accAdminLevel,
	accVipLevel,
	bool:accLogged
};

static AccountData[MAX_PLAYERS][E_VRP_ACCOUNT_DATA];
new Group:g_AdminGroup;

// Callbacks Headless para o Gamemode
forward VRP_OnAccountChecked(playerid, bool:exists);
forward VRP_OnAccountRegistered(playerid, accountId);
forward VRP_OnAccountLogged(playerid, accountId);
forward VRP_OnAccountLoginFailed(playerid, reason); // 1 = Senha incorreta, 2 = Banido, 3 = Não existe

// Getters Públicos
stock bool:VRP_IsAccountLogged(playerid)
{
	return (IsPlayerConnected(playerid) && AccountData[playerid][accLogged]);
}

stock VRP_GetAccountID(playerid)
{
	return AccountData[playerid][accID];
}

stock VRP_GetAccountAdminLevel(playerid)
{
	return AccountData[playerid][accAdminLevel];
}

stock VRP_SetAccountAdminLevel(playerid, level)
{
	AccountData[playerid][accAdminLevel] = level;

	if (level > 0)
		Group_SetPlayer(g_AdminGroup, playerid, true);
	else
		Group_SetPlayer(g_AdminGroup, playerid, false);

	new query[128];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_accounts` SET `admin_level` = %d WHERE `id` = %d",
		level, AccountData[playerid][accID]
	);
	mysql_tquery(VRP_GetDatabase(), query);
}

// API de Autenticação
stock VRP_CheckAccount(playerid, const username[])
{
	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT `id` FROM `vrp_accounts` WHERE `username` = '%e' LIMIT 1",
		username
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnAccountCheck", "d", playerid);
}

forward VRP_Internal_OnAccountCheck(playerid);
public VRP_Internal_OnAccountCheck(playerid)
{
	if (!IsPlayerConnected(playerid)) return 0;
	new bool:exists = (cache_num_rows() > 0);
	CallLocalFunction("VRP_OnAccountChecked", "db", playerid, exists);
	return 1;
}

stock VRP_RegisterAccount(playerid, const username[], const password[], const email[] = "")
{
	format(AccountData[playerid][accUsername], MAX_PLAYER_NAME, "%s", username);
	bcrypt_hash(playerid, "VRP_Internal_OnPasswordHashed", password, 12, "s", email);
}

forward VRP_Internal_OnPasswordHashed(playerid, const email[]);
public VRP_Internal_OnPasswordHashed(playerid, const email[])
{
	if (!IsPlayerConnected(playerid)) return 0;

	new hash[BCRYPT_HASH_LENGTH];
	bcrypt_get_hash(hash);

	new query[384];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"INSERT INTO `vrp_accounts` (`username`, `password_hash`, `email`) VALUES ('%e', '%e', '%e')",
		AccountData[playerid][accUsername], hash, email
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnAccountInsert", "d", playerid);
	return 1;
}

forward VRP_Internal_OnAccountInsert(playerid);
public VRP_Internal_OnAccountInsert(playerid)
{
	if (!IsPlayerConnected(playerid)) return 0;

	AccountData[playerid][accID] = cache_insert_id();
	AccountData[playerid][accLogged] = true;

	CallLocalFunction("VRP_OnAccountRegistered", "dd", playerid, AccountData[playerid][accID]);
	CallLocalFunction("VRP_OnAccountLogged", "dd", playerid, AccountData[playerid][accID]);
	return 1;
}

stock VRP_LoginAccount(playerid, const username[], const password[])
{
	new query[256];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT `id`, `password_hash`, `admin_level`, `vip_level`, `is_banned` FROM `vrp_accounts` WHERE `username` = '%e' LIMIT 1",
		username
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnAccountFetch", "dss", playerid, username, password);
}

forward VRP_Internal_OnAccountFetch(playerid, const username[], const password[]);
public VRP_Internal_OnAccountFetch(playerid, const username[], const password[])
{
	if (!IsPlayerConnected(playerid)) return 0;

	if (cache_num_rows() == 0)
	{
		CallLocalFunction("VRP_OnAccountLoginFailed", "dd", playerid, 3);
		return 1;
	}

	new bool:isBanned;
	cache_get_value_name_bool(0, "is_banned", isBanned);
	if (isBanned)
	{
		CallLocalFunction("VRP_OnAccountLoginFailed", "dd", playerid, 2);
		return 1;
	}

	new id, adminLvl, vipLvl, hash[BCRYPT_HASH_LENGTH];
	cache_get_value_name_int(0, "id", id);
	cache_get_value_name(0, "password_hash", hash, sizeof(hash));
	cache_get_value_name_int(0, "admin_level", adminLvl);
	cache_get_value_name_int(0, "vip_level", vipLvl);

	format(AccountData[playerid][accUsername], MAX_PLAYER_NAME, "%s", username);
	AccountData[playerid][accID] = id;
	AccountData[playerid][accAdminLevel] = adminLvl;
	AccountData[playerid][accVipLevel] = vipLvl;

	bcrypt_verify(playerid, "VRP_Internal_OnPasswordVerified", password, hash);
	return 1;
}

forward VRP_Internal_OnPasswordVerified(playerid, bool:success);
public VRP_Internal_OnPasswordVerified(playerid, bool:success)
{
	if (!IsPlayerConnected(playerid)) return 0;

	if (!success)
	{
		AccountData[playerid][accID] = 0;
		CallLocalFunction("VRP_OnAccountLoginFailed", "dd", playerid, 1);
		return 1;
	}

	AccountData[playerid][accLogged] = true;
	if (AccountData[playerid][accAdminLevel] > 0)
	{
		Group_SetPlayer(g_AdminGroup, playerid, true);
	}

	CallLocalFunction("VRP_OnAccountLogged", "dd", playerid, AccountData[playerid][accID]);
	return 1;
}

hook OnGameModeInit()
{
	g_AdminGroup = Group_Create("VRP_Admins");
	return 1;
}

hook OnPlayerConnect(playerid)
{
	static const empty_acc[E_VRP_ACCOUNT_DATA];
	AccountData[playerid] = empty_acc;
	return 1;
}

hook OnPlayerDisconnect(playerid, reason)
{
	AccountData[playerid][accLogged] = false;
	return 1;
}
