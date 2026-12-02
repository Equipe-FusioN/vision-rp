#if defined _vrp_interact_included
	#endinput
#endif
#define _vrp_interact_included

#include <YSI_Coding\y_hooks>

enum E_VRP_INTERACT_POINT
{
	Float:intX,
	Float:intY,
	Float:intZ,
	Float:intRange,
	intVW,
	intInterior,
	intTag[32],
	intExtraId
};

static InteractPoints[VRP_MAX_INTERACT_POINTS][E_VRP_INTERACT_POINT];
new Iterator:VRP_InteractIter<VRP_MAX_INTERACT_POINTS>;

// Callback Headless disparada ao apertar F perto do ponto
forward VRP_OnPlayerInteract(playerid, pointId, const tag[], extraId);

stock VRP_CreateInteractPoint(const tag[], Float:x, Float:y, Float:z, Float:range = 2.0, vw = -1, interior = -1, extraId = 0)
{
	new id = Iter_Free(VRP_InteractIter);
	if (id == ITER_NONE) return -1;

	InteractPoints[id][intX] = x;
	InteractPoints[id][intY] = y;
	InteractPoints[id][intZ] = z;
	InteractPoints[id][intRange] = range;
	InteractPoints[id][intVW] = vw;
	InteractPoints[id][intInterior] = interior;
	InteractPoints[id][intExtraId] = extraId;
	format(InteractPoints[id][intTag], 32, "%s", tag);

	Iter_Add(VRP_InteractIter, id);
	return id;
}

stock bool:VRP_DestroyInteractPoint(pointId)
{
	if (!Iter_Contains(VRP_InteractIter, pointId)) return false;
	Iter_Remove(VRP_InteractIter, pointId);
	return true;
}

stock VRP_GetPlayerNearestInteract(playerid)
{
	if (!IsPlayerConnected(playerid)) return -1;

	new vw = GetPlayerVirtualWorld(playerid);
	new interior = GetPlayerInterior(playerid);

	new nearestPoint = -1;
	new Float:nearestDistance = 999999.0;

	foreach (new i : VRP_InteractIter)
	{
		if (InteractPoints[i][intVW] != -1 && InteractPoints[i][intVW] != vw) continue;
		if (InteractPoints[i][intInterior] != -1 && InteractPoints[i][intInterior] != interior) continue;

		if (IsPlayerInRangeOfPoint(playerid, InteractPoints[i][intRange], InteractPoints[i][intX], InteractPoints[i][intY], InteractPoints[i][intZ]))
		{
			new Float:distance = GetPlayerDistanceFromPoint(playerid,
				InteractPoints[i][intX], InteractPoints[i][intY], InteractPoints[i][intZ]);
			if (distance < nearestDistance)
			{
				nearestDistance = distance;
				nearestPoint = i;
			}
		}
	}
	return nearestPoint;
}

hook OnPlayerKeyStateChange(playerid, newkeys, oldkeys)
{
	// Tecla F (KEY_SECONDARY_ATTACK) pressionada a pé
	if ((newkeys & KEY_SECONDARY_ATTACK) && !(oldkeys & KEY_SECONDARY_ATTACK) && GetPlayerState(playerid) == PLAYER_STATE_ONFOOT)
	{
		if (!VRP_IsCharacterLoaded(playerid)) return 1;

		new pointId = VRP_GetPlayerNearestInteract(playerid);
		if (pointId != -1)
		{
			CallLocalFunction("VRP_OnPlayerInteract", "ddsd", playerid, pointId, InteractPoints[pointId][intTag], InteractPoints[pointId][intExtraId]);
		}
	}
	return 1;
}
