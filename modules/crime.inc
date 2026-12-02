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
	if (robberyId < 0 || robberyId >= VRP_MAX_ROBBERY_POINTS || !RobberyPoints[robberyId][robExists]) return false;
	if (RobberyPoints[robberyId][robInProgress] || gettime() < RobberyPoints[robberyId][robNextAvailableTime]) return false;

	RobberyPoints[robberyId][robInProgress] = true;
	SetTimerEx("VRP_Internal_FinishRobbery", durationMs, false, "dd", playerid, robberyId);

	CallLocalFunction("VRP_OnRobberyStarted", "ddsfff", playerid, robberyId, RobberyPoints[robberyId][robName],
		RobberyPoints[robberyId][robX], RobberyPoints[robberyId][robY], RobberyPoints[robberyId][robZ]
	);
	return true;
}

forward VRP_Internal_FinishRobbery(playerid, robberyId);
public VRP_Internal_FinishRobbery(playerid, robberyId)
{
	RobberyPoints[robberyId][robInProgress] = false;
	RobberyPoints[robberyId][robNextAvailableTime] = gettime() + RobberyPoints[robberyId][robCooldownSec];

	if (IsPlayerConnected(playerid))
	{
		CallLocalFunction("VRP_OnRobberyCompleted", "dds", playerid, robberyId, RobberyPoints[robberyId][robName]);
	}
	return 1;
}

// Desmanche de Veículo
stock bool:VRP_StartVehicleChop(playerid, gameVehId, durationMs = 20000)
{
	if (!VRP_IsCharacterLoaded(playerid) || !IsValidVehicle(gameVehId)) return false;

	SetTimerEx("VRP_Internal_FinishChop", durationMs, false, "ddd", playerid, gameVehId, GetVehicleModel(gameVehId));
	return true;
}

forward VRP_Internal_FinishChop(playerid, gameVehId, model);
public VRP_Internal_FinishChop(playerid, gameVehId, model)
{
	if (!IsPlayerConnected(playerid) || !IsValidVehicle(gameVehId)) return 0;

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
