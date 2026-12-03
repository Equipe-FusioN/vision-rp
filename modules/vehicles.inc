#if defined _vrp_vehicles_included
	#endinput
#endif
#define _vrp_vehicles_included

#define VRP_MAX_VEHICLE_MODS        (14)

enum E_VRP_VEHICLE_DATA
{
	vehDbID,
	vehOwnerCharID,
	vehLoadToken,
	vehGameID,
	vehModel,
	vehPlate[12],
	vehColor1,
	vehColor2,
	vehPaintjob,
	Float:vehHealth,
	Float:vehFuel,
	vehMods[VRP_MAX_VEHICLE_MODS],
	bool:vehLocked,
	bool:vehSpawned,
	bool:vehTrunkLoaded
};

enum E_VRP_TRUNK_SLOT
{
	bool:tSlotUsed,
	tSlotItemName[32],
	tSlotAmount,
	tSlotMetadata[128]
};

static VehicleData[VRP_MAX_OWNED_VEHICLES][E_VRP_VEHICLE_DATA];
static bool:VehicleSlotPending[VRP_MAX_OWNED_VEHICLES];
static bool:VehicleTrunkMutationPending[VRP_MAX_OWNED_VEHICLES];
static bool:VehicleSavePending[VRP_MAX_OWNED_VEHICLES];
static bool:VehicleDespawnPending[VRP_MAX_OWNED_VEHICLES];
static VehicleTrunk[VRP_MAX_OWNED_VEHICLES][VRP_VEHICLE_TRUNK_SLOTS][E_VRP_TRUNK_SLOT];
new Iterator:VRP_SpawnedVehicles<VRP_MAX_OWNED_VEHICLES>;

// Callbacks Headless
forward VRP_OnVehiclePurchased(playerid, vehDbId, const plate[]);
forward VRP_OnVehiclePurchaseFailed(playerid);
forward VRP_OnVehicleSpawned(vrpVehId, gameVehId);
forward VRP_OnVehicleDespawned(vrpVehId);
forward VRP_OnVehicleSaveResult(vrpVehId, bool:success);
forward VRP_OnVehicleTrunkMutationResult(vrpVehId, slot, bool:success);
forward VRP_OnVehicleLockChanged(vrpVehId, bool:locked);
forward VRP_OnVehicleFuelUpdated(vrpVehId, gameVehId, Float:fuel);
forward VRP_OnVehicleTrunkLoaded(vrpVehId, gameVehId);

// Getters e Helpers
stock VRP_GetVehicleSlotByGameID(gameVehId)
{
	foreach (new i : VRP_SpawnedVehicles)
	{
		if (VehicleData[i][vehGameID] == gameVehId) return i;
	}
	return -1;
}

stock Float:VRP_GetVehicleFuel(vrpVehId)
{
	if (!Iter_Contains(VRP_SpawnedVehicles, vrpVehId)) return 0.0;
	return VehicleData[vrpVehId][vehFuel];
}

stock VRP_SetVehicleFuel(vrpVehId, Float:fuel)
{
	if (!Iter_Contains(VRP_SpawnedVehicles, vrpVehId)) return 0;
	if (fuel < 0.0) fuel = 0.0;
	if (fuel > 100.0) fuel = 100.0;

	VehicleData[vrpVehId][vehFuel] = fuel;
	CallLocalFunction("VRP_OnVehicleFuelUpdated", "ddf", vrpVehId, VehicleData[vrpVehId][vehGameID], fuel);
	return 1;
}

stock VRP_SetVehiclePaintjob(vrpVehId, paintjobId)
{
	if (!Iter_Contains(VRP_SpawnedVehicles, vrpVehId)) return 0;
	VehicleData[vrpVehId][vehPaintjob] = paintjobId;
	ChangeVehiclePaintjob(VehicleData[vrpVehId][vehGameID], paintjobId);
	return 1;
}

stock VRP_SetVehicleColors(vrpVehId, color1, color2)
{
	if (!Iter_Contains(VRP_SpawnedVehicles, vrpVehId)) return 0;
	VehicleData[vrpVehId][vehColor1] = color1;
	VehicleData[vrpVehId][vehColor2] = color2;
	ChangeVehicleColor(VehicleData[vrpVehId][vehGameID], color1, color2);
	return 1;
}

// Verifica se o jogador é dono ou possui a chave física ("vehicle_key" com metadado "plate:PLACA")
stock bool:VRP_HasVehicleKey(playerid, vrpVehId)
{
	if (!Iter_Contains(VRP_SpawnedVehicles, vrpVehId)) return false;
	if (VehicleData[vrpVehId][vehOwnerCharID] == VRP_GetCharacterID(playerid)) return true;

	new expectedMeta[32], itemName[32], amount, meta[128];
	format(expectedMeta, sizeof(expectedMeta), "plate:%s", VehicleData[vrpVehId][vehPlate]);

	for (new s = 0; s < VRP_DEFAULT_INV_SLOTS; s++)
	{
		if (VRP_GetInventorySlotData(playerid, s, itemName, sizeof(itemName), amount, meta, sizeof(meta)))
		{
			if (!strcmp(itemName, "vehicle_key", false) && !strcmp(meta, expectedMeta, false))
			{
				return true;
			}
		}
	}
	return false;
}

stock bool:VRP_IsVehicleTrunkLoaded(vrpVehId)
{
	return (Iter_Contains(VRP_SpawnedVehicles, vrpVehId) && VehicleData[vrpVehId][vehTrunkLoaded]);
}

stock bool:VRP_GetVehicleTrunkSlot(vrpVehId, slot, itemName[], len = sizeof(itemName), &amount = 0, metadata[] = "", metaLen = 128)
{
	if (!VRP_IsVehicleTrunkLoaded(vrpVehId)
		|| slot < 0 || slot >= VRP_VEHICLE_TRUNK_SLOTS
		|| !VehicleTrunk[vrpVehId][slot][tSlotUsed]) return false;

	format(itemName, len, "%s", VehicleTrunk[vrpVehId][slot][tSlotItemName]);
	amount = VehicleTrunk[vrpVehId][slot][tSlotAmount];
	format(metadata, metaLen, "%s", VehicleTrunk[vrpVehId][slot][tSlotMetadata]);
	return true;
}

stock bool:VRP_TakeItemFromTrunk(vrpVehId, slot, amount = 1)
{
	if (!VRP_IsVehicleTrunkLoaded(vrpVehId) || VehicleTrunkMutationPending[vrpVehId]
		|| slot < 0 || slot >= VRP_VEHICLE_TRUNK_SLOTS
		|| !VehicleTrunk[vrpVehId][slot][tSlotUsed]
		|| amount <= 0 || VehicleTrunk[vrpVehId][slot][tSlotAmount] < amount) return false;

	new oldAmount = VehicleTrunk[vrpVehId][slot][tSlotAmount];
	new itemName[32], metadata[128];
	format(itemName, sizeof(itemName), "%s", VehicleTrunk[vrpVehId][slot][tSlotItemName]);
	format(metadata, sizeof(metadata), "%s", VehicleTrunk[vrpVehId][slot][tSlotMetadata]);
	VehicleTrunk[vrpVehId][slot][tSlotAmount] -= amount;
	if (VehicleTrunk[vrpVehId][slot][tSlotAmount] <= 0)
		VehicleTrunk[vrpVehId][slot][tSlotUsed] = false;

	new query[192];
	if (!VehicleTrunk[vrpVehId][slot][tSlotUsed])
		mysql_format(VRP_GetDatabase(), query, sizeof(query),
			"DELETE FROM `vrp_vehicle_trunks` WHERE `vehicle_id` = %d AND `slot` = %d",
			VehicleData[vrpVehId][vehDbID], slot);
	else
		mysql_format(VRP_GetDatabase(), query, sizeof(query),
			"UPDATE `vrp_vehicle_trunks` SET `amount` = %d WHERE `vehicle_id` = %d AND `slot` = %d",
			VehicleTrunk[vrpVehId][slot][tSlotAmount], VehicleData[vrpVehId][vehDbID], slot);
	VehicleTrunkMutationPending[vrpVehId] = true;
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnTrunkMutationSaved", "dddss",
		VehicleData[vrpVehId][vehDbID], slot, oldAmount, itemName, metadata);
	return true;
}

// Criar novo veículo no banco
stock VRP_CreateOwnedVehicle(playerid, model, const plate[], color1 = 1, color2 = 1)
{
	if (!VRP_IsCharacterLoaded(playerid) || model < 400 || model > 611
		|| !strlen(plate) || strlen(plate) >= 12
		|| color1 < 0 || color1 > 255 || color2 < 0 || color2 > 255) return 0;

	new query[384];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"INSERT INTO `vrp_vehicles` (`owner_char_id`, `model`, `plate`, `color1`, `color2`) VALUES (%d, %d, '%e', %d, %d)",
		VRP_GetCharacterID(playerid), model, plate, color1, color2
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnVehCreated", "dsdd",
		playerid, plate, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid)
	);
	return 1;
}

forward VRP_Internal_OnVehCreated(playerid, const plate[], sessionToken, characterId);
public VRP_Internal_OnVehCreated(playerid, const plate[], sessionToken, characterId)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId) return 0;
	new vehDbId = cache_insert_id();
	if (vehDbId <= 0)
	{
		CallLocalFunction("VRP_OnVehiclePurchaseFailed", "d", playerid);
		return 1;
	}

	new meta[32];
	format(meta, sizeof(meta), "plate:%s", plate);
	VRP_GiveItem(playerid, "vehicle_key", 1, meta);

	CallLocalFunction("VRP_OnVehiclePurchased", "dds", playerid, vehDbId, plate);
	return 1;
}

// Spawnar veículo da garagem pelo ID do banco
stock VRP_SpawnOwnedVehicle(vehDbId, Float:x, Float:y, Float:z, Float:a)
{
	if (vehDbId <= 0) return -1;

	new slot = -1;
	for (new i = 0; i < VRP_MAX_OWNED_VEHICLES; i++)
	{
		if (!Iter_Contains(VRP_SpawnedVehicles, i) && !VehicleSlotPending[i])
		{
			slot = i;
			break;
		}
	}
	if (slot == -1) return -1;

	VehicleSlotPending[slot] = true;
	new query[256];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT * FROM `vrp_vehicles` WHERE `id` = %d LIMIT 1",
		vehDbId
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnVehFetch", "dffff", slot, x, y, z, a);
	return slot;
}

forward VRP_Internal_OnVehFetch(slot, Float:x, Float:y, Float:z, Float:a);
public VRP_Internal_OnVehFetch(slot, Float:x, Float:y, Float:z, Float:a)
{
	if (slot < 0 || slot >= VRP_MAX_OWNED_VEHICLES || !VehicleSlotPending[slot]) return 0;
	if (cache_num_rows() == 0)
	{
		VehicleSlotPending[slot] = false;
		return 0;
	}

	new modsStr[128];
	cache_get_value_name_int(0, "id", VehicleData[slot][vehDbID]);
	cache_get_value_name_int(0, "owner_char_id", VehicleData[slot][vehOwnerCharID]);
	cache_get_value_name_int(0, "model", VehicleData[slot][vehModel]);
	cache_get_value_name(0, "plate", VehicleData[slot][vehPlate], 12);
	cache_get_value_name_int(0, "color1", VehicleData[slot][vehColor1]);
	cache_get_value_name_int(0, "color2", VehicleData[slot][vehColor2]);
	cache_get_value_name_int(0, "paintjob", VehicleData[slot][vehPaintjob]);
	cache_get_value_name_float(0, "health", VehicleData[slot][vehHealth]);
	cache_get_value_name_float(0, "fuel", VehicleData[slot][vehFuel]);
	cache_get_value_name(0, "mods", modsStr, sizeof(modsStr));

	new gameVehId = CreateVehicle(VehicleData[slot][vehModel], x, y, z, a, VehicleData[slot][vehColor1], VehicleData[slot][vehColor2], -1);
	if (gameVehId == INVALID_VEHICLE_ID)
	{
		VehicleSlotPending[slot] = false;
		return 0;
	}
	SetVehicleNumberPlate(gameVehId, VehicleData[slot][vehPlate]);

	if (VehicleData[slot][vehHealth] < 250.0) VehicleData[slot][vehHealth] = 250.0;
	SetVehicleHealth(gameVehId, VehicleData[slot][vehHealth]);

	if (VehicleData[slot][vehPaintjob] >= 0 && VehicleData[slot][vehPaintjob] <= 2)
	{
		ChangeVehiclePaintjob(gameVehId, VehicleData[slot][vehPaintjob]);
	}

	// O slot pode ter sido usado por outro veículo: não herde mods do ocupante anterior.
	for (new m = 0; m < VRP_MAX_VEHICLE_MODS; m++) VehicleData[slot][vehMods][m] = 0;

	// Parse dos 14 componentes de tuning salvos como "mod0,mod1,...,mod13"
	if (modsStr[0] != '\0')
	{
		sscanf(modsStr, "p<,>a<d>[14]", VehicleData[slot][vehMods]);
		for (new m = 0; m < VRP_MAX_VEHICLE_MODS; m++)
		{
			if (VehicleData[slot][vehMods][m] > 0)
			{
				AddVehicleComponent(gameVehId, VehicleData[slot][vehMods][m]);
			}
		}
	}

	VehicleTrunkMutationPending[slot] = false;
	VehicleSavePending[slot] = false;
	VehicleDespawnPending[slot] = false;
	VehicleData[slot][vehGameID] = gameVehId;
	VehicleData[slot][vehLocked] = true;
	VehicleData[slot][vehSpawned] = true;
	VehicleData[slot][vehLoadToken]++;
	if (VehicleData[slot][vehLoadToken] <= 0) VehicleData[slot][vehLoadToken] = 1;
	VehicleSlotPending[slot] = false;
	for (new t = 0; t < VRP_VEHICLE_TRUNK_SLOTS; t++)
	{
		VehicleTrunk[slot][t][tSlotUsed] = false;
	}
	VehicleData[slot][vehTrunkLoaded] = false;
	Iter_Add(VRP_SpawnedVehicles, slot);

	new engine, lights, alarm, doors, bonnet, boot, objective;
	GetVehicleParamsEx(gameVehId, engine, lights, alarm, doors, bonnet, boot, objective);
	SetVehicleParamsEx(gameVehId, engine, lights, alarm, VEHICLE_PARAMS_ON, bonnet, boot, objective);

	// Carrega porta-malas
	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT `slot`, `item_name`, `amount`, `metadata` FROM `vrp_vehicle_trunks` WHERE `vehicle_id` = %d",
		VehicleData[slot][vehDbID]
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnTrunkLoaded", "ddd",
		slot, VehicleData[slot][vehLoadToken], VehicleData[slot][vehDbID]
	);

	CallLocalFunction("VRP_OnVehicleSpawned", "dd", slot, gameVehId);
	return 1;
}

forward VRP_Internal_OnTrunkLoaded(slot, loadToken, vehDbId);
public VRP_Internal_OnTrunkLoaded(slot, loadToken, vehDbId)
{
	if (slot < 0 || slot >= VRP_MAX_OWNED_VEHICLES
		|| !Iter_Contains(VRP_SpawnedVehicles, slot)
		|| VehicleData[slot][vehLoadToken] != loadToken
		|| VehicleData[slot][vehDbID] != vehDbId) return 0;

	new rows = cache_num_rows();
	for (new i = 0; i < rows; i++)
	{
		new tSlot;
		cache_get_value_name_int(i, "slot", tSlot);
		if (tSlot >= 0 && tSlot < VRP_VEHICLE_TRUNK_SLOTS)
		{
			VehicleTrunk[slot][tSlot][tSlotUsed] = true;
			cache_get_value_name(i, "item_name", VehicleTrunk[slot][tSlot][tSlotItemName], 32);
			cache_get_value_name_int(i, "amount", VehicleTrunk[slot][tSlot][tSlotAmount]);
			cache_get_value_name(i, "metadata", VehicleTrunk[slot][tSlot][tSlotMetadata], 128);
		}
	}
	VehicleData[slot][vehTrunkLoaded] = true;
	CallLocalFunction("VRP_OnVehicleTrunkLoaded", "dd", slot, VehicleData[slot][vehGameID]);
	return 1;
}

// Salvar estado completo do veículo (Saúde, Combustível, Cores, Paintjob e Tuning)
stock bool:VRP_SaveOwnedVehicle(vrpVehId)
{
	if (!Iter_Contains(VRP_SpawnedVehicles, vrpVehId) || VehicleSavePending[vrpVehId]) return false;

	new gameVeh = VehicleData[vrpVehId][vehGameID];
	GetVehicleHealth(gameVeh, VehicleData[vrpVehId][vehHealth]);

	new modsStr[128];
	for (new m = 0; m < VRP_MAX_VEHICLE_MODS; m++)
	{
		VehicleData[vrpVehId][vehMods][m] = GetVehicleComponentInSlot(gameVeh, m);
		format(modsStr, sizeof(modsStr), "%s%d%s", modsStr, VehicleData[vrpVehId][vehMods][m], (m < VRP_MAX_VEHICLE_MODS - 1) ? "," : "");
	}

	new query[512];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_vehicles` SET `color1` = %d, `color2` = %d, `paintjob` = %d, `health` = %f, `fuel` = %f, `mods` = '%e' WHERE `id` = %d",
		VehicleData[vrpVehId][vehColor1], VehicleData[vrpVehId][vehColor2], VehicleData[vrpVehId][vehPaintjob],
		VehicleData[vrpVehId][vehHealth], VehicleData[vrpVehId][vehFuel], modsStr, VehicleData[vrpVehId][vehDbID]
	);
	VehicleSavePending[vrpVehId] = true;
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnOwnedVehicleSaved", "dd",
		vrpVehId, VehicleData[vrpVehId][vehDbID]);
	return true;
}

forward VRP_Internal_OnOwnedVehicleSaved(vrpVehId, vehicleDbId);
public VRP_Internal_OnOwnedVehicleSaved(vrpVehId, vehicleDbId)
{
	if (vrpVehId < 0 || vrpVehId >= VRP_MAX_OWNED_VEHICLES
		|| !Iter_Contains(VRP_SpawnedVehicles, vrpVehId)
		|| VehicleData[vrpVehId][vehDbID] != vehicleDbId) return 0;

	new bool:success = (cache_errno() == 0);
	VehicleSavePending[vrpVehId] = false;
	CallLocalFunction("VRP_OnVehicleSaveResult", "dd", vrpVehId, success);
	if (VehicleDespawnPending[vrpVehId])
	{
		VehicleDespawnPending[vrpVehId] = false;
		if (success)
		{
			DestroyVehicle(VehicleData[vrpVehId][vehGameID]);
			VehicleData[vrpVehId][vehSpawned] = false;
			Iter_Remove(VRP_SpawnedVehicles, vrpVehId);
			CallLocalFunction("VRP_OnVehicleDespawned", "d", vrpVehId);
		}
	}
	return success;
}

// O veículo só é removido do mundo depois que o estado persistido for confirmado.
stock bool:VRP_DespawnOwnedVehicle(vrpVehId)
{
	if (!Iter_Contains(VRP_SpawnedVehicles, vrpVehId)
		|| VehicleSavePending[vrpVehId] || VehicleTrunkMutationPending[vrpVehId]
		|| VehicleDespawnPending[vrpVehId]) return false;

	VehicleDespawnPending[vrpVehId] = true;
	if (!VRP_SaveOwnedVehicle(vrpVehId))
	{
		VehicleDespawnPending[vrpVehId] = false;
		return false;
	}
	return true;
}

// Trancar / Destrancar
stock bool:VRP_ToggleVehicleLock(vrpVehId)
{
	if (!Iter_Contains(VRP_SpawnedVehicles, vrpVehId)) return false;

	VehicleData[vrpVehId][vehLocked] = !VehicleData[vrpVehId][vehLocked];
	new engine, lights, alarm, doors, bonnet, boot, objective;
	GetVehicleParamsEx(VehicleData[vrpVehId][vehGameID], engine, lights, alarm, doors, bonnet, boot, objective);
	SetVehicleParamsEx(VehicleData[vrpVehId][vehGameID], engine, lights, alarm, VehicleData[vrpVehId][vehLocked] ? VEHICLE_PARAMS_ON : VEHICLE_PARAMS_OFF, bonnet, boot, objective);

	CallLocalFunction("VRP_OnVehicleLockChanged", "db", vrpVehId, VehicleData[vrpVehId][vehLocked]);
	return true;
}

forward VRP_Internal_OnTrunkMutationSaved(vehicleDbId, slot, oldAmount, const itemName[], const metadata[]);
public VRP_Internal_OnTrunkMutationSaved(vehicleDbId, slot, oldAmount, const itemName[], const metadata[])
{
	new bool:success = (cache_affected_rows() > 0);
	foreach (new i : VRP_SpawnedVehicles)
	{
		if (VehicleData[i][vehDbID] != vehicleDbId) continue;
		VehicleTrunkMutationPending[i] = false;
		CallLocalFunction("VRP_OnVehicleTrunkMutationResult", "ddd", i, slot, success);
		if (!success && slot >= 0 && slot < VRP_VEHICLE_TRUNK_SLOTS)
		{
			if (oldAmount == 0)
				VehicleTrunk[i][slot][tSlotUsed] = false;
			else
			{
				VehicleTrunk[i][slot][tSlotUsed] = true;
				format(VehicleTrunk[i][slot][tSlotItemName], 32, "%s", itemName);
				VehicleTrunk[i][slot][tSlotAmount] = oldAmount;
				format(VehicleTrunk[i][slot][tSlotMetadata], 128, "%s", metadata);
			}
		}
		return success;
	}
	return success;
}

// Porta-Malas API
stock bool:VRP_PutItemInTrunk(vrpVehId, const itemName[], amount = 1, const metadata[] = "")
{
	if (!VRP_IsVehicleTrunkLoaded(vrpVehId) || VehicleTrunkMutationPending[vrpVehId] || amount <= 0
		|| VRP_GetItemIdByName(itemName) == -1 || strlen(itemName) >= 32
		|| strlen(metadata) >= 128) return false;

	for (new i = 0; i < VRP_VEHICLE_TRUNK_SLOTS; i++)
	{
		if (!VehicleTrunk[vrpVehId][i][tSlotUsed])
		{
			VehicleTrunk[vrpVehId][i][tSlotUsed] = true;
            format(VehicleTrunk[vrpVehId][i][tSlotItemName], 32, "%s", itemName);
            VehicleTrunk[vrpVehId][i][tSlotAmount] = amount;
            format(VehicleTrunk[vrpVehId][i][tSlotMetadata], 128, "%s", metadata);
            new query[512];
            mysql_format(VRP_GetDatabase(), query, sizeof(query),
                "INSERT INTO vrp_vehicle_trunks (vehicle_id, slot, item_name, amount, metadata) VALUES (%d, %d, '%e', %d, '%e')",
            VehicleData[vrpVehId][vehDbID], i, itemName, amount, metadata);
            VehicleTrunkMutationPending[vrpVehId] = true;
            mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnTrunkMutationSaved", "dddss",
                VehicleData[vrpVehId][vehDbID], i, 0, itemName, metadata);
            return true;
        }
    }
    return false;
}

// Timer de consumo de combustível
task VRP_FuelConsumptionTask[VRP_FUEL_TICK_INTERVAL]()
{
    new engine, lights, alarm, doors, bonnet, boot, objective;
    foreach (new i : VRP_SpawnedVehicles)
    {
        new gameVeh = VehicleData[i][vehGameID];
        GetVehicleParamsEx(gameVeh, engine, lights, alarm, doors, bonnet, boot, objective);
        if (engine == VEHICLE_PARAMS_ON && VehicleData[i][vehFuel] > 0.0)
        {
            VRP_SetVehicleFuel(i, VehicleData[i][vehFuel] - 0.3);
            if (VehicleData[i][vehFuel] <= 0.0)
            {
                SetVehicleParamsEx(gameVeh, VEHICLE_PARAMS_OFF, lights, alarm, doors, bonnet, boot, objective);
            }
        }
    }
}
