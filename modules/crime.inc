#if defined _vrp_crime_included
	#endinput
#endif
#define _vrp_crime_included

enum E_VRP_ROBBERY_POINT
{
	bool:robExists,
	robName[32],
	Float:robX,
	Float:robY,
	Float:robZ,
	robCooldownSec,
	robNextAvailableTime,
	bool:robInProgress
};

static RobberyPoints[VRP_MAX_ROBBERY_POINTS][E_VRP_ROBBERY_POINT];

// Callbacks Headless
forward VRP_OnRobberyStarted(playerid, robberyId, const name[], Float:x, Float:y, Float:z);
forward VRP_OnRobberyCompleted(playerid, robberyId, const name[]);
forward VRP_OnVehicleChopCompleted(playerid, gameVehId, model);

stock VRP_RegisterRobberyPoint(const name[], Float:x, Float:y, Float:z, cooldownSec = 900)
{
	if (cooldownSec < 0) return -1;
	for (new i = 0; i < VRP_MAX_ROBBERY_POINTS; i++)
	{
		if (!RobberyPoints[i][robExists])
		{
			RobberyPoints[i][robExists] = true;
			format(RobberyPoints[i][robName], 32, "%s", name);
			RobberyPoints[i][robX] = x;
			RobberyPoints[i][robY] = y;
			RobberyPoints[i][robZ] = z;
			RobberyPoints[i][robCooldownSec] = cooldownSec;
			RobberyPoints[i][robNextAvailableTime] = 0;
			RobberyPoints[i][robInProgress] = false;
			return i;
		}
	}
	return -1;
}

stock bool:VRP_StartRobbery(playerid, robberyId, durationMs = 30000)
{
	if (!VRP_IsCharacterLoaded(playerid) || durationMs <= 0) return false;
	if (robberyId < 0 || robberyId >= VRP_MAX_ROBBERY_POINTS || !RobberyPoints[robberyId][robExists]) return false;
	if (RobberyPoints[robberyId][robInProgress] || gettime() < RobberyPoints[robberyId][robNextAvailableTime]) return false;

	RobberyPoints[robberyId][robInProgress] = true;
	SetTimerEx("VRP_Internal_FinishRobbery", durationMs, false, "ddd",
		playerid, robberyId, VRP_GetPlayerSessionToken(playerid)
	);

	CallLocalFunction("VRP_OnRobberyStarted", "ddsfff", playerid, robberyId, RobberyPoints[robberyId][robName],
		RobberyPoints[robberyId][robX], RobberyPoints[robberyId][robY], RobberyPoints[robberyId][robZ]
	);
	return true;
}

forward VRP_Internal_FinishRobbery(playerid, robberyId, sessionToken);
public VRP_Internal_FinishRobbery(playerid, robberyId, sessionToken)
{
	RobberyPoints[robberyId][robInProgress] = false;
	RobberyPoints[robberyId][robNextAvailableTime] = gettime() + RobberyPoints[robberyId][robCooldownSec];

	if (VRP_IsPlayerSessionValid(playerid, sessionToken)
		&& VRP_IsCharacterLoaded(playerid))
	{
		CallLocalFunction("VRP_OnRobberyCompleted", "dds", playerid, robberyId, RobberyPoints[robberyId][robName]);
	}
	return 1;
}

// Desmanche de Veículo
stock bool:VRP_StartVehicleChop(playerid, gameVehId, durationMs = 20000)
{
	if (!VRP_IsCharacterLoaded(playerid) || durationMs <= 0 || !IsValidVehicle(gameVehId)) return false;

	SetTimerEx("VRP_Internal_FinishChop", durationMs, false, "ddddd",
		playerid, gameVehId, GetVehicleModel(gameVehId),
		VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid)
	);
	return true;
}

forward VRP_Internal_FinishChop(playerid, gameVehId, model, sessionToken, characterId);
public VRP_Internal_FinishChop(playerid, gameVehId, model, sessionToken, characterId)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId
		|| !IsValidVehicle(gameVehId)) return 0;

	new vrpVehId = VRP_GetVehicleSlotByGameID(gameVehId);
	if (vrpVehId != -1)
	{
		VRP_DespawnOwnedVehicle(vrpVehId);
	}
	else
	{
		DestroyVehicle(gameVehId);
	}

	CallLocalFunction("VRP_OnVehicleChopCompleted", "ddd", playerid, gameVehId, model);
	return 1;
}
