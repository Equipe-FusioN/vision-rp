#if defined _vrp_garages_included
	#endinput
#endif
#define _vrp_garages_included

enum E_VRP_GARAGE_DEF
{
	bool:garExists,
	garName[32],
	garType, // 0 = Pública, 1 = Pátio (Impound), 2 = Facção
	garFactionId,
	Float:garX,
	Float:garY,
	Float:garZ,
	Float:garSpawnX,
	Float:garSpawnY,
	Float:garSpawnZ,
	Float:garSpawnA
};

static RegisteredGarages[VRP_MAX_GARAGES][E_VRP_GARAGE_DEF];

// Callbacks Headless
forward VRP_OnGarageVehiclesFetched(playerid, garageId, count);
forward VRP_OnVehicleImpounded(vehDbId, officerCharId, fineAmount, const reason[]);
forward VRP_OnVehicleImpoundResult(vehDbId, bool:success);
forward VRP_OnVehReleasedFromImpound(playerid, vehDbId, finePaid);
forward VRP_OnVehicleReleaseResult(playerid, vehDbId, bool:success);

stock VRP_RegisterGarage(const name[], type, Float:x, Float:y, Float:z, Float:spawnX, Float:spawnY, Float:spawnZ, Float:spawnA, factionId = 0)
{
	for (new i = 0; i < VRP_MAX_GARAGES; i++)
	{
		if (!RegisteredGarages[i][garExists])
		{
			RegisteredGarages[i][garExists] = true;
			format(RegisteredGarages[i][garName], 32, "%s", name);
			RegisteredGarages[i][garType] = type;
			RegisteredGarages[i][garFactionId] = factionId;
			RegisteredGarages[i][garX] = x;
			RegisteredGarages[i][garY] = y;
			RegisteredGarages[i][garZ] = z;
			RegisteredGarages[i][garSpawnX] = spawnX;
			RegisteredGarages[i][garSpawnY] = spawnY;
			RegisteredGarages[i][garSpawnZ] = spawnZ;
			RegisteredGarages[i][garSpawnA] = spawnA;
			return i;
		}
	}
	return -1;
}

stock VRP_GetPlayerNearestGarage(playerid, Float:range = 3.0)
{
	if (!IsPlayerConnected(playerid)) return -1;

	new nearestGarage = -1;
	new Float:nearestDistance = 999999.0;
	for (new i = 0; i < VRP_MAX_GARAGES; i++)
	{
		if (RegisteredGarages[i][garExists]
			&& IsPlayerInRangeOfPoint(playerid, range, RegisteredGarages[i][garX], RegisteredGarages[i][garY], RegisteredGarages[i][garZ]))
		{
			new Float:distance = GetPlayerDistanceFromPoint(playerid,
				RegisteredGarages[i][garX], RegisteredGarages[i][garY], RegisteredGarages[i][garZ]);
			if (distance < nearestDistance)
			{
				nearestDistance = distance;
				nearestGarage = i;
			}
		}
	}
	return nearestGarage;
}

stock bool:VRP_GetGarageSpawnPos(garageId, &Float:x, &Float:y, &Float:z, &Float:a)
{
	if (garageId < 0 || garageId >= VRP_MAX_GARAGES || !RegisteredGarages[garageId][garExists]) return false;
	x = RegisteredGarages[garageId][garSpawnX];
	y = RegisteredGarages[garageId][garSpawnY];
	z = RegisteredGarages[garageId][garSpawnZ];
	a = RegisteredGarages[garageId][garSpawnA];
	return true;
}

// Listar veículos do personagem disponíveis naquela garagem (0 = normais, 1 = apreendidos)
stock bool:VRP_FetchPlayerGarageVehicles(playerid, garageId)
{
	if (!VRP_IsCharacterLoaded(playerid)) return false;
	if (garageId < 0 || garageId >= VRP_MAX_GARAGES || !RegisteredGarages[garageId][garExists]) return false;

	if (RegisteredGarages[garageId][garType] == 2 && RegisteredGarages[garageId][garFactionId] != VRP_GetPlayerFaction(playerid))
	{
		return false;
	}

	new isImpounded = (RegisteredGarages[garageId][garType] == 1) ? 1 : 0;

	new query[256];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT `id`, `model`, `plate`, `fuel`, `impound_fine` FROM `vrp_vehicles` WHERE `owner_char_id` = %d AND `is_impounded` = %d",
		VRP_GetCharacterID(playerid), isImpounded
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnGarageFetch", "dddd",
		playerid, garageId, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid)
	);
	return true;
}

forward VRP_Internal_OnGarageFetch(playerid, garageId, sessionToken, characterId);
public VRP_Internal_OnGarageFetch(playerid, garageId, sessionToken, characterId)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId) return 0;
	CallLocalFunction("VRP_OnGarageVehiclesFetched", "ddd", playerid, garageId, cache_num_rows());
	return 1;
}

// Helper para ler os resultados dentro de VRP_OnGarageVehiclesFetched
stock bool:VRP_GetFetchedGarageVehicle(rowIndex, &vehDbId, &model = 0, plate[] = "", plateLen = 12, &Float:fuel = 0.0, &impoundFine = 0)
{
	if (rowIndex < 0 || rowIndex >= cache_num_rows()) return false;
	cache_get_value_name_int(rowIndex, "id", vehDbId);
	cache_get_value_name_int(rowIndex, "model", model);
	cache_get_value_name(rowIndex, "plate", plate, plateLen);
	cache_get_value_name_float(rowIndex, "fuel", fuel);
	cache_get_value_name_int(rowIndex, "impound_fine", impoundFine);
	return true;
}

// Apreender veículo e mandar para o Pátio (Impound)
stock VRP_ImpoundVehicle(vehDbId, officerCharId, fineAmount, const reason[] = "Traffic Violation")
{
	if (vehDbId <= 0 || officerCharId < 0 || fineAmount < 0 || !strlen(reason) || strlen(reason) >= 64) return 0;
	new query[256];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_vehicles` SET `is_impounded` = 1, `impound_fine` = %d WHERE `id` = %d AND `is_impounded` = 0",
		fineAmount, vehDbId
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnVehicleImpoundUpdated", "ddds",
		vehDbId, officerCharId, fineAmount, reason);
	return 1;
}

forward VRP_Internal_OnVehicleImpoundUpdated(vehDbId, officerCharId, fineAmount, const reason[]);
public VRP_Internal_OnVehicleImpoundUpdated(vehDbId, officerCharId, fineAmount, const reason[])
{
	new bool:success = (cache_affected_rows() > 0);
	if (success)
		CallLocalFunction("VRP_OnVehicleImpounded", "ddds", vehDbId, officerCharId, fineAmount, reason);
	CallLocalFunction("VRP_OnVehicleImpoundResult", "dd", vehDbId, success);
	return success;
}

// Liberar veículo do Pátio pagando a multa
stock bool:VRP_ReleaseImpoundedVehicle(playerid, vehDbId, fineAmount)
{
	if (!VRP_IsEconomyLoaded(playerid) || vehDbId <= 0 || fineAmount < 0) return false;

	new query[384];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_vehicles` AS v "
		"INNER JOIN `vrp_characters` AS c ON c.`id` = v.`owner_char_id` "
		"SET v.`is_impounded` = 0, v.`impound_fine` = 0, c.`bank` = c.`bank` - %d "
		"WHERE v.`id` = %d AND v.`owner_char_id` = %d AND v.`is_impounded` = 1 "
		"AND v.`impound_fine` = %d AND c.`bank` >= %d",
		fineAmount, vehDbId, VRP_GetCharacterID(playerid), fineAmount, fineAmount
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnVehicleReleased", "ddddd",
		playerid, vehDbId, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid), fineAmount
	);
	return true;
}

forward VRP_Internal_OnVehicleReleased(playerid, vehDbId, sessionToken, characterId, fineAmount);
public VRP_Internal_OnVehicleReleased(playerid, vehDbId, sessionToken, characterId, fineAmount)
{
	if (cache_affected_rows() <= 0)
	{
		if (VRP_IsPlayerSessionValid(playerid, sessionToken))
			CallLocalFunction("VRP_OnVehicleReleaseResult", "ddd", playerid, vehDbId, 0);
		return 0;
	}

	new query[192];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT c.`bank` FROM `vrp_vehicles` AS v "
		"INNER JOIN `vrp_characters` AS c ON c.`id` = v.`owner_char_id` "
		"WHERE v.`id` = %d AND v.`owner_char_id` = %d AND v.`is_impounded` = 0 LIMIT 1",
		vehDbId, characterId
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnVehicleReleaseFetched", "ddddd",
		playerid, vehDbId, sessionToken, characterId, fineAmount
	);
	return 1;
}

forward VRP_Internal_OnVehicleReleaseFetched(playerid, vehDbId, sessionToken, characterId, fineAmount);
public VRP_Internal_OnVehicleReleaseFetched(playerid, vehDbId, sessionToken, characterId, fineAmount)
{
	if (cache_num_rows() == 0)
	{
		if (VRP_IsPlayerSessionValid(playerid, sessionToken))
			CallLocalFunction("VRP_OnVehicleReleaseResult", "ddd", playerid, vehDbId, 0);
		return 0;
	}

	new newBank;
	cache_get_value_name_int(0, "bank", newBank);

	if (fineAmount > 0)
	{
		new query[256];
		mysql_format(VRP_GetDatabase(), query, sizeof(query),
			"INSERT INTO `vrp_bank_transactions` (`character_id`, `type`, `amount`, `description`) "
			"VALUES (%d, 'debit', %d, 'Vehicle Impound Release')",
			characterId, fineAmount
		);
		mysql_tquery(VRP_GetDatabase(), query);
	}

	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId
		|| !VRP_IsEconomyLoaded(playerid)) return 1;

	// O saldo foi debitado na mesma instrução SQL que liberou o veículo.
	// Atualiza o cache pelo valor persistido, sem realizar um segundo débito.
	VRP_ApplyBankBalanceUpdate(playerid, newBank, "Vehicle Impound Release");
	CallLocalFunction("VRP_OnVehReleasedFromImpound", "ddd", playerid, vehDbId, fineAmount);
	CallLocalFunction("VRP_OnVehicleReleaseResult", "ddd", playerid, vehDbId, 1);
	return 1;
}
