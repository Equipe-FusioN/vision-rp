#if defined _vrp_messages_included
	#endinput
#endif
#define _vrp_messages_included

// Tipos padrão de notificação (estilo Toast / FiveM)
#define VRP_NOTIFY_INFO         "info"
#define VRP_NOTIFY_SUCCESS      "success"
#define VRP_NOTIFY_WARNING      "warning"
#define VRP_NOTIFY_ERROR        "error"

// Callback Headless: Se o gamemode retornar 1, o VRP entende que a UI customizada (ex: TextDraw) exibiu a notificação.
// Se retornar 0 (ou não for implementada), o VRP usa o fallback padrão no chat.
forward VRP_OnPlayerNotify(playerid, const type[], const message[], durationMs);

// 1. Notificação Headless (com suporte a formatação estilo printf via y_va)
stock VRP_Notify(playerid, const type[], durationMs = 4000, const fmat[], va_args<>)
{
	if (!IsPlayerConnected(playerid)) return 0;

	new text[256];
	va_format(text, sizeof(text), fmat, va_start<4>);

	if (!CallLocalFunction("VRP_OnPlayerNotify", "dssd", playerid, type, text, durationMs))
	{
		// Fallback limpo caso o gamemode não tenha UI customizada de notificação
		new color = 0xFFFFFFFF;
		if (!strcmp(type, VRP_NOTIFY_SUCCESS, true)) color = 0x55FF55FF;
		else if (!strcmp(type, VRP_NOTIFY_ERROR, true)) color = 0xFF5555FF;
		else if (!strcmp(type, VRP_NOTIFY_WARNING, true)) color = 0xFFAA00FF;
		else if (!strcmp(type, VRP_NOTIFY_INFO, true)) color = 0x55AAFFFF;

		SendClientMessage(playerid, color, text);
	}
	return 1;
}

// 2. Mensagem Formatada Direta (estilo SendClientMessageEx do messages.inc clássico)
stock VRP_SendMessage(playerid, color, const fmat[], va_args<>)
{
	if (!IsPlayerConnected(playerid)) return 0;

	new text[144];
	va_format(text, sizeof(text), fmat, va_start<3>);
	return SendClientMessage(playerid, color, text);
}

// 3. Mensagem Global Formatada
stock VRP_SendGlobalMessage(color, const fmat[], va_args<>)
{
	new text[144];
	va_format(text, sizeof(text), fmat, va_start<2>);
	return SendClientMessageToAll(color, text);
}

// 4. Mensagem por Proximidade (Ideal para chat local, /me, /do, grito e sussurro)
stock VRP_SendProximityMessage(playerid, Float:range, color, const fmat[], va_args<>)
{
	if (!IsPlayerConnected(playerid)) return 0;

	new text[144];
	va_format(text, sizeof(text), fmat, va_start<4>);

	new Float:x, Float:y, Float:z;
	GetPlayerPos(playerid, x, y, z);
	new vw = GetPlayerVirtualWorld(playerid);
	new interior = GetPlayerInterior(playerid);

	for (new i = 0; i < MAX_PLAYERS; i++)
	{
		if (VRP_IsCharacterLoaded(i) && GetPlayerVirtualWorld(i) == vw && GetPlayerInterior(i) == interior)
		{
			if (IsPlayerInRangeOfPoint(i, range, x, y, z))
			{
				SendClientMessage(i, color, text);
			}
		}
	}
	return 1;
}

// 5. Mensagem apenas para membros de uma Facção
stock VRP_SendFactionMessage(factionId, color, const fmat[], va_args<>)
{
	if (factionId <= 0) return 0;

	new text[144];
	va_format(text, sizeof(text), fmat, va_start<3>);

	for (new i = 0; i < MAX_PLAYERS; i++)
	{
		if (VRP_IsCharacterLoaded(i) && VRP_GetPlayerFaction(i) == factionId)
		{
			SendClientMessage(i, color, text);
		}
	}
	return 1;
}

// 6. Mensagem apenas para Administradores Online
stock VRP_SendAdminMessage(minAdminLevel = 1, color = 0xFF6347FF, const fmat[], va_args<>)
{
	new text[144];
	va_format(text, sizeof(text), fmat, va_start<3>);

	for (new i = 0; i < MAX_PLAYERS; i++)
	{
		if (VRP_IsCharacterLoaded(i) && VRP_GetAccountAdminLevel(i) >= minAdminLevel)
		{
			SendClientMessage(i, color, text);
		}
	}
	return 1;
}
