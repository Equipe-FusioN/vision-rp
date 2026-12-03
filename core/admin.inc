#if defined _vrp_admin_included
	#endinput
#endif
#define _vrp_admin_included

#include <YSI_Coding\y_hooks>

enum E_VRP_REPORT_DATA
{
	bool:repActive,
	repSenderID,
	repSenderName[MAX_PLAYER_NAME],
	repReason[128],
	repClaimedByID,
	repCreatedAt
};

static bool:PlayerAdminDuty[MAX_PLAYERS];
static PlayerAdminJailSec[MAX_PLAYERS];
static bool:PlayerAdminJailLoaded[MAX_PLAYERS];

forward VRP_OnPlayerAdminJailLoaded(playerid, characterId);
stock bool:VRP_IsPlayerAdminJailLoaded(playerid)
{
	return (VRP_IsCharacterLoaded(playerid) && PlayerAdminJailLoaded[playerid]);
}
static ReportList[VRP_MAX_REPORTS][E_VRP_REPORT_DATA];

// Callbacks Headless
forward VRP_OnAdminDutyChanged(playerid, bool:onDuty);
forward VRP_OnAccountBanned(targetAccountId, adminAccountId, const reason[], expiresAt);
forward VRP_OnAdminJailStarted(playerid, seconds, const reason[]);
forward VRP_OnAdminJailEnded(playerid);
forward VRP_OnReportCreated(reportId, senderId, const reason[]);
forward VRP_OnReportClaimed(reportId, adminId);
forward VRP_OnReportClosed(reportId, adminId);

// Admin Duty
stock bool:VRP_IsPlayerAdminDuty(playerid)
{
	return (VRP_IsAccountLogged(playerid)
		&& VRP_GetAccountAdminLevel(playerid) > 0
		&& PlayerAdminDuty[playerid]);
}

stock bool:VRP_SetPlayerAdminDuty(playerid, bool:onDuty)
{
	if (!VRP_IsAccountLogged(playerid)) return false;
	if (onDuty && VRP_GetAccountAdminLevel(playerid) <= 0) return false;
	PlayerAdminDuty[playerid] = onDuty;
	CallLocalFunction("VRP_OnAdminDutyChanged", "db", playerid, onDuty);
	return true;
}

// Banimentos Persistentes (durationSec = 0 para permanente)
stock VRP_BanAccount(targetAccountId, adminAccountId, const reason[], durationSec = 0)
{
	if (targetAccountId <= 0 || adminAccountId < 0 || durationSec < 0) return 0;

	new expiresAt = (durationSec > 0) ? (gettime() + durationSec) : 0;

	new query[384];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_accounts` SET `is_banned` = 1, `ban_reason` = '%e', `ban_expires_at` = %d WHERE `id` = %d",
		reason, expiresAt, targetAccountId
	);
	mysql_tquery(VRP_GetDatabase(), query);

	CallLocalFunction("VRP_OnAccountBanned", "ddsd", targetAccountId, adminAccountId, reason, expiresAt);
	return 1;
}

stock VRP_UnbanAccount(targetAccountId)
{
	if (targetAccountId <= 0) return 0;

	new query[192];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_accounts` SET `is_banned` = 0, `ban_reason` = '', `ban_expires_at` = 0 WHERE `id` = %d",
		targetAccountId
	);
	mysql_tquery(VRP_GetDatabase(), query);
	return 1;
}

// Warns (Advertências na Conta)
stock VRP_AddAccountWarn(targetAccountId, adminAccountId, const reason[])
{
	if (targetAccountId <= 0 || adminAccountId <= 0 || !strlen(reason)) return 0;

	new query[320];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"INSERT INTO `vrp_account_warns` (`account_id`, `admin_account_id`, `reason`) VALUES (%d, %d, '%e')",
		targetAccountId, adminAccountId, reason
	);
	mysql_tquery(VRP_GetDatabase(), query);
	return 1;
}

// Prisão Administrativa (Admin Jail)
stock bool:VRP_SetPlayerAdminJail(playerid, seconds, const reason[] = "Rule Violation")
{
	if (!VRP_IsPlayerAdminJailLoaded(playerid) || seconds <= 0) return false;

	PlayerAdminJailSec[playerid] = seconds;

	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_characters` SET `admin_jail_sec` = %d WHERE `id` = %d",
		seconds, VRP_GetCharacterID(playerid)
	);
	mysql_tquery(VRP_GetDatabase(), query);

	CallLocalFunction("VRP_OnAdminJailStarted", "dds", playerid, seconds, reason);
	return true;
}

stock VRP_GetPlayerAdminJailTime(playerid)
{
	if (!VRP_IsPlayerAdminJailLoaded(playerid)) return 0;
	return PlayerAdminJailSec[playerid];
}

ptask VRP_AdminJailTick[1000](playerid)
{
	if (!VRP_IsPlayerAdminJailLoaded(playerid) || PlayerAdminJailSec[playerid] <= 0) return;

	PlayerAdminJailSec[playerid]--;
	if (PlayerAdminJailSec[playerid] <= 0)
	{
		PlayerAdminJailSec[playerid] = 0;

		new query[128];
		mysql_format(VRP_GetDatabase(), query, sizeof(query),
			"UPDATE `vrp_characters` SET `admin_jail_sec` = 0 WHERE `id` = %d",
			VRP_GetCharacterID(playerid)
		);
		mysql_tquery(VRP_GetDatabase(), query);

		CallLocalFunction("VRP_OnAdminJailEnded", "d", playerid);
	}
}

// Sistema de Reports / Chamados
stock VRP_CreateReport(playerid, const reason[])
{
	if (!VRP_IsAccountLogged(playerid)) return -1;

	for (new i = 0; i < VRP_MAX_REPORTS; i++)
	{
		if (!ReportList[i][repActive])
		{
			ReportList[i][repActive] = true;
			ReportList[i][repSenderID] = playerid;
			GetPlayerName(playerid, ReportList[i][repSenderName], MAX_PLAYER_NAME);
			format(ReportList[i][repReason], 128, "%s", reason);
			ReportList[i][repClaimedByID] = INVALID_PLAYER_ID;
			ReportList[i][repCreatedAt] = gettime();

			CallLocalFunction("VRP_OnReportCreated", "dds", i, playerid, reason);
			return i;
		}
	}
	return -1;
}

stock bool:VRP_ClaimReport(reportId, adminId)
{
	if (!VRP_IsAccountLogged(adminId) || VRP_GetAccountAdminLevel(adminId) <= 0) return false;
	if (reportId < 0 || reportId >= VRP_MAX_REPORTS || !ReportList[reportId][repActive]) return false;
	if (ReportList[reportId][repClaimedByID] != INVALID_PLAYER_ID
		&& ReportList[reportId][repClaimedByID] != adminId) return false;

	ReportList[reportId][repClaimedByID] = adminId;
	CallLocalFunction("VRP_OnReportClaimed", "dd", reportId, adminId);
	return true;
}

stock bool:VRP_CloseReport(reportId, adminId = INVALID_PLAYER_ID)
{
	if (adminId != INVALID_PLAYER_ID
		&& (!VRP_IsAccountLogged(adminId) || VRP_GetAccountAdminLevel(adminId) <= 0)) return false;
	if (reportId < 0 || reportId >= VRP_MAX_REPORTS || !ReportList[reportId][repActive]) return false;

	ReportList[reportId][repActive] = false;
	CallLocalFunction("VRP_OnReportClosed", "dd", reportId, adminId);
	return true;
}

hook VRP_OnCharacterLoaded(playerid, characterId)
{
	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT `admin_jail_sec` FROM `vrp_characters` WHERE `id` = %d LIMIT 1",
		characterId
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnAdminJailLoad", "ddd",
		playerid, VRP_GetPlayerSessionToken(playerid), characterId
	);
	return 1;
}

forward VRP_Internal_OnAdminJailLoad(playerid, sessionToken, characterId);
public VRP_Internal_OnAdminJailLoad(playerid, sessionToken, characterId)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId
		|| cache_num_rows() == 0) return 0;
	cache_get_value_name_int(0, "admin_jail_sec", PlayerAdminJailSec[playerid]);
	PlayerAdminJailLoaded[playerid] = true;
	CallLocalFunction("VRP_OnPlayerAdminJailLoaded", "dd", playerid, characterId);

	if (PlayerAdminJailSec[playerid] > 0)
	{
		CallLocalFunction("VRP_OnAdminJailStarted", "dds", playerid, PlayerAdminJailSec[playerid], "Pending Sentence");
	}
	return 1;
}

hook OnPlayerConnect(playerid)
{
	PlayerAdminDuty[playerid] = false;
	PlayerAdminJailSec[playerid] = 0;
	PlayerAdminJailLoaded[playerid] = false;
	return 1;
}

hook OnPlayerDisconnect(playerid, reason)
{
	if (VRP_IsPlayerAdminJailLoaded(playerid) && PlayerAdminJailSec[playerid] > 0)
	{
		new query[160];
		mysql_format(VRP_GetDatabase(), query, sizeof(query),
			"UPDATE `vrp_characters` SET `admin_jail_sec` = %d WHERE `id` = %d",
			PlayerAdminJailSec[playerid], VRP_GetCharacterID(playerid)
		);
		mysql_tquery(VRP_GetDatabase(), query);
	}
	return 1;
}
