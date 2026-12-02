#if defined _vrp_medical_included
	#endinput
#endif
#define _vrp_medical_included

#include <YSI_Coding\y_hooks>

enum E_VRP_MEDICAL_STATE
{
	bool:medDowned,
	medBleedoutRemaining,
	Float:medDownX,
	Float:medDownY,
	Float:medDownZ,
	Float:medDownA,
	medDownInterior,
	medDownVW
};

static MedicalState[MAX_PLAYERS][E_VRP_MEDICAL_STATE];

// Callbacks Headless para o Gamemode (BRC)
forward VRP_OnPlayerDowned(playerid, killerid, weaponid, Float:x, Float:y, Float:z);
forward VRP_OnPlayerBleedoutTick(playerid, secondsRemaining);
forward VRP_OnPlayerBleedout(playerid);
forward VRP_OnPlayerRevived(playerid, medicid);

// Getters Públicos
stock bool:VRP_IsPlayerDowned(playerid)
{
	if (!IsPlayerConnected(playerid)) return false;
	return MedicalState[playerid][medDowned];
}

stock VRP_GetPlayerBleedoutTime(playerid)
{
	if (!MedicalState[playerid][medDowned]) return 0;
	return MedicalState[playerid][medBleedoutRemaining];
}

// Colocar jogador em estado ferido/desacordado (pode ser chamado manualmente ou pelo hook de dano)
stock bool:VRP_SetPlayerDowned(playerid, killerid = INVALID_PLAYER_ID, weaponid = 0)
{
	if (!VRP_IsCharacterLoaded(playerid) || MedicalState[playerid][medDowned]) return false;

	GetPlayerPos(playerid, MedicalState[playerid][medDownX], MedicalState[playerid][medDownY], MedicalState[playerid][medDownZ]);
	GetPlayerFacingAngle(playerid, MedicalState[playerid][medDownA]);
	MedicalState[playerid][medDownInterior] = GetPlayerInterior(playerid);
	MedicalState[playerid][medDownVW] = GetPlayerVirtualWorld(playerid);

	MedicalState[playerid][medDowned] = true;
	MedicalState[playerid][medBleedoutRemaining] = VRP_BLEEDOUT_TIME_SEC;

	if (IsPlayerInAnyVehicle(playerid))
	{
		RemovePlayerFromVehicle(playerid);
	}

	SetPlayerHealth(playerid, 100.0);
	SetPlayerArmour(playerid, 0.0);
	TogglePlayerControllable(playerid, false);
	ApplyAnimation(playerid, "CRACK", "crckdeth2", 4.1, 0, 1, 1, 1, 0, 1);

	CallLocalFunction("VRP_OnPlayerDowned", "dddfff", playerid, killerid, weaponid,
		MedicalState[playerid][medDownX], MedicalState[playerid][medDownY], MedicalState[playerid][medDownZ]
	);
	return true;
}

// Reanimar jogador (chamado pelo EMS ou comando administrativo)
stock bool:VRP_RevivePlayer(playerid, medicid = INVALID_PLAYER_ID, Float:health = 50.0)
{
	if (!VRP_IsCharacterLoaded(playerid) || !MedicalState[playerid][medDowned]) return false;

	MedicalState[playerid][medDowned] = false;
	MedicalState[playerid][medBleedoutRemaining] = 0;

	ClearAnimations(playerid, 1);
	TogglePlayerControllable(playerid, true);
	SetPlayerHealth(playerid, health);

	CallLocalFunction("VRP_OnPlayerRevived", "dd", playerid, medicid);
	return true;
}

// Forçar sangramento total imediato (ex: jogador escolheu "Desistir / Ir para o Hospital")
stock bool:VRP_ForceBleedout(playerid)
{
	if (!VRP_IsCharacterLoaded(playerid) || !MedicalState[playerid][medDowned]) return false;

	MedicalState[playerid][medDowned] = false;
	MedicalState[playerid][medBleedoutRemaining] = 0;

	ClearAnimations(playerid, 1);
	TogglePlayerControllable(playerid, true);

	CallLocalFunction("VRP_OnPlayerBleedout", "d", playerid);
	return true;
}

// Intercepta dano fatal antes que o GTA mate o personagem
hook OnPlayerTakeDamage(playerid, issuerid, Float:amount, weaponid, bodypart)
{
	if (!VRP_IsCharacterLoaded(playerid)) return 1;

	// Se já está caído, ignora novos danos para não matar no GTA padrão
	if (MedicalState[playerid][medDowned])
	{
		SetPlayerHealth(playerid, 100.0);
		return 1;
	}

	new Float:hp, Float:ap;
	GetPlayerHealth(playerid, hp);
	GetPlayerArmour(playerid, ap);

	if ((hp + ap) <= amount)
	{
		VRP_SetPlayerDowned(playerid, issuerid, weaponid);
	}
	return 1;
}

// Fallback caso o jogador morra por queda, explosão ou afogamento onde OnPlayerTakeDamage não segurou
hook OnPlayerDeath(playerid, killerid, reason)
{
	if (VRP_IsCharacterLoaded(playerid) && !MedicalState[playerid][medDowned])
	{
		GetPlayerPos(playerid, MedicalState[playerid][medDownX], MedicalState[playerid][medDownY], MedicalState[playerid][medDownZ]);
		GetPlayerFacingAngle(playerid, MedicalState[playerid][medDownA]);
		MedicalState[playerid][medDownInterior] = GetPlayerInterior(playerid);
		MedicalState[playerid][medDownVW] = GetPlayerVirtualWorld(playerid);

		MedicalState[playerid][medDowned] = true;
		MedicalState[playerid][medBleedoutRemaining] = VRP_BLEEDOUT_TIME_SEC;
	}
	return 1;
}

// Garante que se o GTA forçou respawn após OnPlayerDeath, ele volta para o local onde caiu
hook OnPlayerSpawn(playerid)
{
	if (VRP_IsCharacterLoaded(playerid) && MedicalState[playerid][medDowned])
	{
		SetPlayerInterior(playerid, MedicalState[playerid][medDownInterior]);
		SetPlayerVirtualWorld(playerid, MedicalState[playerid][medDownVW]);
		SetPlayerPos(playerid, MedicalState[playerid][medDownX], MedicalState[playerid][medDownY], MedicalState[playerid][medDownZ]);
		SetPlayerFacingAngle(playerid, MedicalState[playerid][medDownA]);

		SetPlayerHealth(playerid, 100.0);
		TogglePlayerControllable(playerid, false);
		ApplyAnimation(playerid, "CRACK", "crckdeth2", 4.1, 0, 1, 1, 1, 0, 1);

		CallLocalFunction("VRP_OnPlayerDowned", "dddfff", playerid, INVALID_PLAYER_ID, 0,
			MedicalState[playerid][medDownX], MedicalState[playerid][medDownY], MedicalState[playerid][medDownZ]
		);
	}
	return 1;
}

// Cronômetro de 1 segundo para contagem de sangramento
ptask VRP_MedicalBleedoutTask[1000](playerid)
{
	if (!VRP_IsCharacterLoaded(playerid) || !MedicalState[playerid][medDowned]) return;

	// Mantém a animação ativa caso algum evento a limpe
	if (GetPlayerAnimationIndex(playerid) != 386)
	{
		ApplyAnimation(playerid, "CRACK", "crckdeth2", 4.1, 0, 1, 1, 1, 0, 1);
	}

	MedicalState[playerid][medBleedoutRemaining]--;
	CallLocalFunction("VRP_OnPlayerBleedoutTick", "dd", playerid, MedicalState[playerid][medBleedoutRemaining]);

	if (MedicalState[playerid][medBleedoutRemaining] <= 0)
	{
		VRP_ForceBleedout(playerid);
	}
}

hook OnPlayerConnect(playerid)
{
	static const empty_med[E_VRP_MEDICAL_STATE];
	MedicalState[playerid] = empty_med;
	return 1;
}
