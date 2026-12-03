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
	accPendingID,
	accPendingAdminLevel,
	accPendingVipLevel,
	bool:accLogged,
	bool:accPending
};

static AccountData[MAX_PLAYERS][E_VRP_ACCOUNT_DATA];
static PlayerSessionToken[MAX_PLAYERS];
new Group:g_AdminGroup;

forward VRP_OnAccountChecked(playerid, bool:exists);
forward VRP_OnAccountRegistered(playerid, accountId);
forward VRP_OnAccountLogged(playerid, accountId);
forward VRP_OnAccountLoginFailed(playerid, reason); // 1 = senha incorreta, 2 = banido, 3 = não existe, 4 = conta já conectada.
forward VRP_OnAccountRegistrationFailed(playerid);

stock VRP_GetPlayerSessionToken(playerid)
{
	if (!IsPlayerConnected(playerid)) return 0;
	return PlayerSessionToken[playerid];
}

stock bool:VRP_IsPlayerSessionValid(playerid, sessionToken)
{
	return (IsPlayerConnected(playerid) && sessionToken != 0 && PlayerSessionToken[playerid] == sessionToken);
}

stock bool:VRP_IsAccountLogged(playerid)
{
	return (IsPlayerConnected(playerid) && AccountData[playerid][accLogged]
		&& AccountData[playerid][accID] > 0);
}

static stock bool:VRP_Internal_IsAccountOnline(accountId, exceptPlayerid = INVALID_PLAYER_ID)
{
	for (new i = 0; i < MAX_PLAYERS; i++)
	{
		if (i != exceptPlayerid && VRP_IsAccountLogged(i)
			&& AccountData[i][accID] == accountId) return true;
	}
	return false;
}

stock VRP_GetAccountID(playerid)
{
	if (!VRP_IsAccountLogged(playerid)) return 0;
	return AccountData[playerid][accID];
}

stock bool:VRP_GetAccountUsername(playerid, username[], len = sizeof(username))
{
	if (!VRP_IsAccountLogged(playerid)) return false;
	format(username, len, "%s", AccountData[playerid][accUsername]);
	return true;
}

stock VRP_GetAccountAdminLevel(playerid)
{
	if (!VRP_IsAccountLogged(playerid)) return 0;
	return AccountData[playerid][accAdminLevel];
}

stock VRP_SetAccountAdminLevel(playerid, level)
{
	if (!VRP_IsAccountLogged(playerid) || level < 0 || level > 255) return 0;

	AccountData[playerid][accAdminLevel] = level;
	Group_SetPlayer(g_AdminGroup, playerid, (level > 0));

	new query[128];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE vrp_accounts SET admin_level = %d WHERE id = %d",
		level, AccountData[playerid][accID]
	);
	mysql_tquery(VRP_GetDatabase(), query);
	return 1;
}

// O gamemode controla a interface e decide quando chamar estas APIs.
stock VRP_CheckAccount(playerid, const username[])
{
	if (!IsPlayerConnected(playerid) || strlen(username) < 1 || strlen(username) >= MAX_PLAYER_NAME) return 0;

	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT id FROM vrp_accounts WHERE username = '%e' LIMIT 1",
		username
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnAccountCheck", "dd",
		playerid, PlayerSessionToken[playerid]
	);
	return 1;
}

forward VRP_Internal_OnAccountCheck(playerid, sessionToken);
public VRP_Internal_OnAccountCheck(playerid, sessionToken)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)) return 0;

	new bool:exists = (cache_num_rows() > 0);
	CallLocalFunction("VRP_OnAccountChecked", "db", playerid, exists);
	return 1;
}

stock VRP_RegisterAccount(playerid, const username[], const password[], const email[] = "")
{
	if (!IsPlayerConnected(playerid) || AccountData[playerid][accPending]
		|| AccountData[playerid][accLogged]) return 0;
	if (strlen(username) < 1 || strlen(username) >= MAX_PLAYER_NAME
		|| strlen(password) < 1 || strlen(password) > 72
		|| strlen(email) >= 128) return 0;

	format(AccountData[playerid][accUsername], MAX_PLAYER_NAME, "%s", username);
	AccountData[playerid][accPending] = true;

	bcrypt_hash(playerid, "VRP_Internal_OnPasswordHashed", password, 12,
		"ds", PlayerSessionToken[playerid], email
	);
	return 1;
}

forward VRP_Internal_OnPasswordHashed(playerid, sessionToken, const email[]);
public VRP_Internal_OnPasswordHashed(playerid, sessionToken, const email[])
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !AccountData[playerid][accPending]) return 0;

	new hash[BCRYPT_HASH_LENGTH];
	bcrypt_get_hash(hash);

	new query[768];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"INSERT INTO vrp_accounts (username, password_hash, email) VALUES ('%e', '%e', '%e')",
		AccountData[playerid][accUsername], hash, email
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnAccountInsert", "dd",
		playerid, sessionToken
	);
	return 1;
}

forward VRP_Internal_OnAccountInsert(playerid, sessionToken);
public VRP_Internal_OnAccountInsert(playerid, sessionToken)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !AccountData[playerid][accPending]) return 0;

	new accountId = cache_insert_id();
	AccountData[playerid][accPending] = false;

	if (accountId <= 0)
	{
		CallLocalFunction("VRP_OnAccountRegistrationFailed", "d", playerid);
		return 1;
	}

	AccountData[playerid][accID] = accountId;
	AccountData[playerid][accAdminLevel] = 0;
	AccountData[playerid][accVipLevel] = 0;
	AccountData[playerid][accLogged] = true;

	CallLocalFunction("VRP_OnAccountRegistered", "dd", playerid, accountId);
	CallLocalFunction("VRP_OnAccountLogged", "dd", playerid, accountId);
	return 1;
}

stock VRP_LoginAccount(playerid, const username[], const password[])
{
	if (!IsPlayerConnected(playerid) || AccountData[playerid][accPending]
		|| AccountData[playerid][accLogged]) return 0;
	if (strlen(username) < 1 || strlen(username) >= MAX_PLAYER_NAME
		|| strlen(password) < 1 || strlen(password) > 72) return 0;

	AccountData[playerid][accPending] = true;
	new query[320];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT id, username, password_hash, admin_level, vip_level, is_banned, ban_expires_at "
		"FROM vrp_accounts WHERE username = '%e' LIMIT 1",
		username
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnAccountFetch", "dssd",
		playerid, username, password, PlayerSessionToken[playerid]
	);
	return 1;
}

forward VRP_Internal_OnAccountFetch(playerid, const username[], const password[], sessionToken);
public VRP_Internal_OnAccountFetch(playerid, const username[], const password[], sessionToken)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken) || !AccountData[playerid][accPending]) return 0;

	if (cache_num_rows() == 0)
	{
		AccountData[playerid][accPending] = false;
		CallLocalFunction("VRP_OnAccountLoginFailed", "dd", playerid, 3);
		return 1;
	}

	new bool:isBanned, banExpiresAt, accountId;
	cache_get_value_name_bool(0, "is_banned", isBanned);
	cache_get_value_name_int(0, "ban_expires_at", banExpiresAt);
	cache_get_value_name_int(0, "id", accountId);

	if (isBanned && (banExpiresAt == 0 || banExpiresAt > gettime()))
	{
		AccountData[playerid][accPending] = false;
		CallLocalFunction("VRP_OnAccountLoginFailed", "dd", playerid, 2);
		return 1;
	}

	if (isBanned && banExpiresAt > 0 && banExpiresAt <= gettime())
	{
		new unbanQuery[192];
		mysql_format(VRP_GetDatabase(), unbanQuery, sizeof(unbanQuery),
			"UPDATE vrp_accounts SET is_banned = 0, ban_reason = '', ban_expires_at = 0 "
			"WHERE id = %d AND is_banned = 1 AND ban_expires_at <= %d",
			accountId, gettime()
		);
		mysql_tquery(VRP_GetDatabase(), unbanQuery);
	}

	cache_get_value_name_int(0, "id", AccountData[playerid][accPendingID]);
	cache_get_value_name_int(0, "admin_level", AccountData[playerid][accPendingAdminLevel]);
	cache_get_value_name_int(0, "vip_level", AccountData[playerid][accPendingVipLevel]);
	cache_get_value_name(0, "username", AccountData[playerid][accUsername], MAX_PLAYER_NAME);
	AccountData[playerid][accPending] = true;

	new hash[BCRYPT_HASH_LENGTH];
	cache_get_value_name(0, "password_hash", hash, sizeof(hash));
	bcrypt_verify(playerid, "VRP_Internal_OnPasswordVerified", password, hash,
		"d", sessionToken
	);
	return 1;
}

forward VRP_Internal_OnPasswordVerified(playerid, bool:success, sessionToken);
public VRP_Internal_OnPasswordVerified(playerid, bool:success, sessionToken)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !AccountData[playerid][accPending]) return 0;

	AccountData[playerid][accPending] = false;

	if (!success)
	{
		AccountData[playerid][accPendingID] = 0;
		AccountData[playerid][accPendingAdminLevel] = 0;
		AccountData[playerid][accPendingVipLevel] = 0;
		CallLocalFunction("VRP_OnAccountLoginFailed", "dd", playerid, 1);
		return 1;
	}

	if (VRP_Internal_IsAccountOnline(AccountData[playerid][accPendingID], playerid))
	{
		AccountData[playerid][accPendingID] = 0;
		AccountData[playerid][accPendingAdminLevel] = 0;
		AccountData[playerid][accPendingVipLevel] = 0;
		CallLocalFunction("VRP_OnAccountLoginFailed", "dd", playerid, 4);
		return 1;
	}

	AccountData[playerid][accID] = AccountData[playerid][accPendingID];
	AccountData[playerid][accAdminLevel] = AccountData[playerid][accPendingAdminLevel];
	AccountData[playerid][accVipLevel] = AccountData[playerid][accPendingVipLevel];
	AccountData[playerid][accPendingID] = 0;
	AccountData[playerid][accPendingAdminLevel] = 0;
	AccountData[playerid][accPendingVipLevel] = 0;
	AccountData[playerid][accLogged] = true;

	Group_SetPlayer(g_AdminGroup, playerid, (AccountData[playerid][accAdminLevel] > 0));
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
	PlayerSessionToken[playerid]++;
	if (PlayerSessionToken[playerid] <= 0) PlayerSessionToken[playerid] = 1;

	static const empty_acc[E_VRP_ACCOUNT_DATA];
	AccountData[playerid] = empty_acc;
	return 1;
}

hook OnPlayerDisconnect(playerid, reason)
{
	if (AccountData[playerid][accAdminLevel] > 0)
	{
		Group_SetPlayer(g_AdminGroup, playerid, false);
	}
	AccountData[playerid][accLogged] = false;
	AccountData[playerid][accPending] = false;
	AccountData[playerid][accID] = 0;
	return 1;
}
