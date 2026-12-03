#if defined _vrp_drops_included
	#endinput
#endif
#define _vrp_drops_included

enum E_VRP_GROUND_DROP
{
	dropItemName[32],
	dropAmount,
	dropMetadata[128],
	Float:dropX,
	Float:dropY,
	Float:dropZ,
	dropVW,
	dropInterior,
	dropCreatedAt
};

static GroundDrops[VRP_MAX_GROUND_DROPS][E_VRP_GROUND_DROP];
new Iterator:VRP_DropsIter<VRP_MAX_GROUND_DROPS>;

// Callbacks Headless
forward VRP_OnItemDroppedOnGround(dropId, playerid, const itemName[], amount, const metadata[], Float:x, Float:y, Float:z, vw, interior);
forward VRP_OnGroundDropPickedUp(dropId, playerid, const itemName[], amount, const metadata[]);
forward VRP_OnGroundDropRemoved(dropId);

// Jogar item de um slot do inventário no chão
stock VRP_DropInventorySlot(playerid, slot, amount = 1)
{
	if (!VRP_IsCharacterLoaded(playerid) || amount <= 0) return -1;

	new itemName[32], slotAmt, meta[128];
	if (!VRP_GetInventorySlotData(playerid, slot, itemName, sizeof(itemName), slotAmt, meta, sizeof(meta))) return -1;
	if (slotAmt < amount) return -1;

	new dropId = Iter_Free(VRP_DropsIter);
	if (dropId == ITER_NONE) return -1;

	if (!VRP_RemoveItemFromSlot(playerid, slot, amount)) return -1;

	new Float:x, Float:y, Float:z;
	GetPlayerPos(playerid, x, y, z);
	new vw = GetPlayerVirtualWorld(playerid);
	new interior = GetPlayerInterior(playerid);

	format(GroundDrops[dropId][dropItemName], 32, "%s", itemName);
	GroundDrops[dropId][dropAmount] = amount;
	format(GroundDrops[dropId][dropMetadata], 128, "%s", meta);
	GroundDrops[dropId][dropX] = x;
	GroundDrops[dropId][dropY] = y;
	GroundDrops[dropId][dropZ] = z;
	GroundDrops[dropId][dropVW] = vw;
	GroundDrops[dropId][dropInterior] = interior;
	GroundDrops[dropId][dropCreatedAt] = gettime();

	Iter_Add(VRP_DropsIter, dropId);

	CallLocalFunction("VRP_OnItemDroppedOnGround", "ddsdsfffdd", dropId, playerid, itemName, amount, meta, x, y, z, vw, interior);
	return dropId;
}

// Encontrar drop mais próximo via IsPlayerInRangeOfPoint
stock VRP_GetPlayerNearestDrop(playerid, Float:range = 2.0)
{
	if (!IsPlayerConnected(playerid)) return -1;

	new vw = GetPlayerVirtualWorld(playerid);
	new interior = GetPlayerInterior(playerid);
	new nearestDrop = -1;
	new Float:nearestDistance = 999999.0;

	foreach (new i : VRP_DropsIter)
	{
		if (GroundDrops[i][dropVW] != vw || GroundDrops[i][dropInterior] != interior) continue;
		if (IsPlayerInRangeOfPoint(playerid, range, GroundDrops[i][dropX], GroundDrops[i][dropY], GroundDrops[i][dropZ]))
		{
			new Float:distance = GetPlayerDistanceFromPoint(playerid,
				GroundDrops[i][dropX], GroundDrops[i][dropY], GroundDrops[i][dropZ]);
			if (distance < nearestDistance)
			{
				nearestDistance = distance;
				nearestDrop = i;
			}
		}
	}
	return nearestDrop;
}

// Pegar drop do chão
stock bool:VRP_PickupGroundDrop(playerid, dropId)
{
	if (!VRP_IsCharacterLoaded(playerid) || !Iter_Contains(VRP_DropsIter, dropId)) return false;

	if (!VRP_GiveItem(playerid, GroundDrops[dropId][dropItemName], GroundDrops[dropId][dropAmount], GroundDrops[dropId][dropMetadata]))
	{
		return false; // Inventário cheio ou excedeu peso máximo
	}

	new itemName[32], amount, meta[128];
	format(itemName, 32, "%s", GroundDrops[dropId][dropItemName]);
	amount = GroundDrops[dropId][dropAmount];
	format(meta, 128, "%s", GroundDrops[dropId][dropMetadata]);

	Iter_Remove(VRP_DropsIter, dropId);

	CallLocalFunction("VRP_OnGroundDropPickedUp", "ddsds", dropId, playerid, itemName, amount, meta);
	CallLocalFunction("VRP_OnGroundDropRemoved", "d", dropId);
	return true;
}
