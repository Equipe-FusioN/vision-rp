#if defined _vrp_phone_included
	#endinput
#endif
#define _vrp_phone_included

#include <YSI_Coding\y_hooks>

static PlayerPhoneNumber[MAX_PLAYERS][16];
static PlayerInCallWith[MAX_PLAYERS] = {INVALID_PLAYER_ID, ...};

// Callbacks Headless
forward VRP_OnPhoneSMSReceived(playerid, const senderNumber[], const message[]);
forward VRP_OnPhoneIncomingCall(targetPlayer, callerPlayer, const callerNumber[]);
forward VRP_OnPhoneCallAnswered(playerid, otherPlayer);
forward VRP_OnPhoneCallEnded(playerid, otherPlayer);

stock VRP_GetPlayerPhoneNumber(playerid, dest[], len = sizeof(dest))
{
	format(dest, len, "%s", PlayerPhoneNumber[playerid]);
}

stock VRP_GetPlayerByPhoneNumber(const number[])
{
	if (number[0] == '\0') return INVALID_PLAYER_ID;
	for (new i = 0; i < MAX_PLAYERS; i++)
	{
		if (VRP_IsCharacterLoaded(i) && !strcmp(PlayerPhoneNumber[i], number, false))
		{
			return i;
		}
	}
	return INVALID_PLAYER_ID;
}

// Agenda de Contatos
stock VRP_AddPhoneContact(playerid, const contactName[], const contactNumber[])
{
	if (!VRP_IsCharacterLoaded(playerid)) return 0;

	new query[256];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"INSERT INTO `vrp_phone_contacts` (`character_id`, `contact_name`, `contact_number`) VALUES (%d, '%e', '%e')",
		VRP_GetCharacterID(playerid), contactName, contactNumber
	);
	mysql_tquery(VRP_GetDatabase(), query);
	return 1;
}

// Enviar SMS (salva no histórico e notifica o destinatário se estiver online)
stock bool:VRP_SendPhoneSMS(playerid, const targetNumber[], const message[])
{
	if (!VRP_IsCharacterLoaded(playerid) || PlayerPhoneNumber[playerid][0] == '\0') return false;

	new query[384];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"INSERT INTO `vrp_phone_messages` (`sender_number`, `receiver_number`, `message`) VALUES ('%e', '%e', '%e')",
		PlayerPhoneNumber[playerid], targetNumber, message
	);
	mysql_tquery(VRP_GetDatabase(), query);

	new targetId = VRP_GetPlayerByPhoneNumber(targetNumber);
	if (targetId != INVALID_PLAYER_ID)
	{
		CallLocalFunction("VRP_OnPhoneSMSReceived", "dss", targetId, PlayerPhoneNumber[playerid], message);
	}
	return true;
}

// Sistema de Chamadas
stock bool:VRP_StartPhoneCall(playerid, const targetNumber[])
{
	if (!VRP_IsCharacterLoaded(playerid) || PlayerInCallWith[playerid] != INVALID_PLAYER_ID) return false;

	new targetId = VRP_GetPlayerByPhoneNumber(targetNumber);
	if (targetId == INVALID_PLAYER_ID || targetId == playerid || PlayerInCallWith[targetId] != INVALID_PLAYER_ID) return false;

	PlayerInCallWith[playerid] = targetId;
	PlayerInCallWith[targetId] = playerid;

	CallLocalFunction("VRP_OnPhoneIncomingCall", "dds", targetId, playerid, PlayerPhoneNumber[playerid]);
	return true;
}

stock bool:VRP_AnswerPhoneCall(playerid)
{
	new caller = PlayerInCallWith[playerid];
	if (caller == INVALID_PLAYER_ID) return false;

	CallLocalFunction("VRP_OnPhoneCallAnswered", "dd", playerid, caller);
	return true;
}

stock bool:VRP_HangupPhoneCall(playerid)
{
	new other = PlayerInCallWith[playerid];
	if (other == INVALID_PLAYER_ID) return false;

	PlayerInCallWith[playerid] = INVALID_PLAYER_ID;
	PlayerInCallWith[other] = INVALID_PLAYER_ID;

	CallLocalFunction("VRP_OnPhoneCallEnded", "dd", playerid, other);
	return true;
}

hook VRP_OnCharacterLoaded(playerid, characterId)
{
	// Gera um número único automático baseado no ID do personagem caso ainda não tenha (ex: 555-0001)
	format(PlayerPhoneNumber[playerid], 16, "555-%04d", characterId);
	PlayerInCallWith[playerid] = INVALID_PLAYER_ID;
	return 1;
}

hook OnPlayerDisconnect(playerid, reason)
{
	if (PlayerInCallWith[playerid] != INVALID_PLAYER_ID)
	{
		VRP_HangupPhoneCall(playerid);
	}
	PlayerPhoneNumber[playerid][0] = '\0';
	return 1;
}
