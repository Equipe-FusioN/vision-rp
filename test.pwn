#define VRP_MYSQL_FILE          "mysql.ini"

// Descomente a linha abaixo apenas se tiver <sampvoice> instalado no ambiente de teste
// #define VRP_USE_SAMPVOICE

#include "vrp.inc"

main()
{
	print("==================================================");
	print("  Vision RP (VRP) - Build & Coverage Verification ");
	print("==================================================");

	new bool:runCoverage = false;
	if (runCoverage)
	{
		VRP_RunCompileCoverage();
	}

}

// Fun��o nunca executada em runtime, mas for�a o compilador Pawn a validar
// a sintaxe e tipagem de TODAS as fun��es stock dos 24 m�dulos do framework.
stock VRP_RunCompileCoverage()
{
	new playerid = 0, targetid = 1;
	new strBuf[128], intVal, Float:fVal, bool:boolVal;
	new Float:fx, Float:fy, Float:fz, Float:fa, interior, vw;

	// 1. core/database.inc & core/logs.inc
	new MySQL:db = VRP_GetDatabase();
	#pragma unused db
	VRP_Log("TEST", "Coverage test log", "");

	// 2. core/messages.inc
	VRP_Notify(playerid, VRP_NOTIFY_INFO, 3000, "Test notify %d", 1);
	VRP_SendMessage(playerid, -1, "Test msg %s", "ok");
	VRP_SendGlobalMessage(-1, "Global msg %d", 1);
	VRP_SendProximityMessage(playerid, 15.0, -1, "Prox msg %s", "hi");
	VRP_SendFactionMessage(1, -1, "Faction msg %d", 1);
	VRP_SendAdminMessage(1, -1, "Admin msg %d", 1);

	// 3. core/account.inc & core/admin.inc
	boolVal = VRP_IsAccountLogged(playerid);
	intVal = VRP_GetAccountID(playerid);
	intVal = VRP_GetAccountAdminLevel(playerid);
	VRP_SetAccountAdminLevel(playerid, 5);
	VRP_CheckAccount(playerid, "TestUser");
	VRP_RegisterAccount(playerid, "TestUser", "123456", "test@vrp.com");
	VRP_LoginAccount(playerid, "TestUser", "123456");

	boolVal = VRP_IsPlayerAdminDuty(playerid);
	VRP_SetPlayerAdminDuty(playerid, true);
	VRP_BanAccount(1, 1, "Test ban", 3600);
	VRP_UnbanAccount(1);
	VRP_AddAccountWarn(1, 1, "Test warn");
	VRP_SetPlayerAdminJail(playerid, 120, "Test jail");
	boolVal = VRP_IsPlayerAdminJailLoaded(playerid);
	intVal = VRP_GetPlayerAdminJailTime(playerid);
	new repId = VRP_CreateReport(playerid, "Need help");
	VRP_ClaimReport(repId, playerid);
	VRP_CloseReport(repId, playerid);

	// 4. core/character.inc & core/metadata.inc
	boolVal = VRP_IsCharacterLoaded(playerid);
	intVal = VRP_GetCharacterID(playerid);
	VRP_GetCharacterName(playerid, strBuf, sizeof(strBuf));
	VRP_GetCharacterLastPos(playerid, fx, fy, fz, fa, interior, vw);
	VRP_CreateCharacter(playerid, 26, 0.0, 0.0, 3.0, 0.0);
	VRP_LoadCharacter(playerid);
	VRP_SaveCharacter(playerid);

	boolVal = VRP_IsMetadataLoaded(playerid);
	VRP_SetMetadata(playerid, "test_key", "test_val");
	VRP_GetMetadata(playerid, "test_key", strBuf, sizeof(strBuf));
	VRP_SetMetadataInt(playerid, "test_int", 42);
	intVal = VRP_GetMetadataInt(playerid, "test_int", 0);

	// 5. core/economy.inc
	boolVal = VRP_IsEconomyLoaded(playerid);
	intVal = VRP_GetCash(playerid);
	intVal = VRP_GetBank(playerid);
	VRP_GiveCash(playerid, 100, "Test");
	VRP_TakeCash(playerid, 50, "Test");
	VRP_GiveBank(playerid, 500, "Test");
	VRP_TakeBank(playerid, 100, "Test");
	VRP_TransferBank(playerid, targetid, 50, "Test");
	intVal = VRP_GetDirtyMoney(playerid);
	VRP_GiveDirtyMoney(playerid, 1000, "Heist");
	VRP_TakeDirtyMoney(playerid, 200, "Seized");
	VRP_LaunderMoney(playerid, 500, 15.0, true);
	intVal = VRP_ApplyBankTax(playerid, 2.5, "Tax");
	VRP_FetchBankStatement(playerid, 10);
	VRP_GetFetchedTransaction(0, strBuf, sizeof(strBuf), intVal, strBuf, sizeof(strBuf), strBuf, sizeof(strBuf));
	VRP_CreateInvoice(1, 2, 250, "Speeding Ticket");
	VRP_PayInvoice(playerid, 1);

	// 6. core/status.inc & core/interact.inc
	boolVal = VRP_IsStatusLoaded(playerid);
	fVal = VRP_GetHunger(playerid);
	fVal = VRP_GetThirst(playerid);
	fVal = VRP_GetStress(playerid);
	VRP_SetHunger(playerid, 80.0);
	VRP_SetThirst(playerid, 75.0);
	VRP_SetStress(playerid, 10.0);

	new ptId = VRP_CreateInteractPoint("test_point", 0.0, 0.0, 3.0, 2.0, -1, -1, 1);
	intVal = VRP_GetPlayerNearestInteract(playerid);
	VRP_DestroyInteractPoint(ptId);

	// 7. modules/inventory.inc & modules/drops.inc
	boolVal = VRP_IsInventoryLoaded(playerid);
	intVal = VRP_RegisterItem("burger", 0.3, true);
	intVal = VRP_GetItemIdByName("burger");
	fVal = VRP_GetPlayerInventoryWeight(playerid);
	VRP_GiveItem(playerid, "burger", 2, "");
	boolVal = VRP_HasItem(playerid, "burger", 1);
	VRP_GetInventorySlotData(playerid, 0, strBuf, sizeof(strBuf), intVal, strBuf, sizeof(strBuf));
	VRP_UseInventorySlot(playerid, 0);
	new dropId = VRP_DropInventorySlot(playerid, 0, 1);
	intVal = VRP_GetPlayerNearestDrop(playerid, 2.0);
	VRP_PickupGroundDrop(playerid, dropId);
	VRP_RemoveItemFromSlot(playerid, 0, 1);

	// 8. modules/vehicles.inc & modules/garages.inc
	VRP_CreateOwnedVehicle(playerid, 411, "VRP0001", 1, 1);
	new vSlot = VRP_SpawnOwnedVehicle(1, 0.0, 0.0, 3.0, 0.0);
	intVal = VRP_GetVehicleSlotByGameID(1);
	fVal = VRP_GetVehicleFuel(vSlot);
	VRP_SetVehicleFuel(vSlot, 90.0);
	VRP_SetVehiclePaintjob(vSlot, 0);
	VRP_SetVehicleColors(vSlot, 3, 3);
	boolVal = VRP_HasVehicleKey(playerid, vSlot);
	VRP_ToggleVehicleLock(vSlot);
	boolVal = VRP_IsVehicleTrunkLoaded(vSlot);
	VRP_GetVehicleTrunkSlot(vSlot, 0, strBuf, sizeof(strBuf), intVal, strBuf, sizeof(strBuf));
	VRP_PutItemInTrunk(vSlot, "burger", 1, "");
	VRP_TakeItemFromTrunk(vSlot, 0, 1);
	VRP_SaveOwnedVehicle(vSlot);
	VRP_DespawnOwnedVehicle(vSlot);

	new gId = VRP_RegisterGarage("Central Garage", 0, 0.0, 0.0, 3.0, 5.0, 5.0, 3.0, 90.0, 0);
	intVal = VRP_GetPlayerNearestGarage(playerid, 3.0);
	VRP_GetGarageSpawnPos(gId, fx, fy, fz, fa);
	VRP_FetchPlayerGarageVehicles(playerid, gId);
	VRP_GetFetchedGarageVehicle(0, intVal, intVal, strBuf, sizeof(strBuf), fVal, intVal);
	VRP_ImpoundVehicle(1, 1, 500, "Illegal Parking");
	VRP_ReleaseImpoundedVehicle(playerid, 1, 500);

	// 9. modules/properties.inc
	VRP_LoadAllProperties();
	new propId = VRP_GetPlayerNearestProperty(playerid, 2.0, boolVal);
	VRP_BuyProperty(playerid, propId);
	VRP_TogglePropertyLock(playerid, propId);
	VRP_EnterProperty(playerid, propId);
	VRP_ExitProperty(playerid, propId);
	intVal = VRP_GetPropertySafeCash(propId);
	VRP_DepositPropertySafe(playerid, propId, 100);
	VRP_WithdrawPropertySafe(playerid, propId, 50);
	VRP_PutItemInPropertyStorage(playerid, propId, "burger", 1, "");
	VRP_GetPropertyStorageSlot(propId, 0, strBuf, sizeof(strBuf), intVal, strBuf, sizeof(strBuf));
	VRP_TakeItemFromPropertyStorage(playerid, propId, 0, 1);

	// 10. modules/factions.inc, modules/jobs.inc, modules/police.inc & modules/medical.inc
	boolVal = VRP_IsPlayerFactionLoaded(playerid);
	boolVal = VRP_IsPlayerJobsLoaded(playerid);
	new facId = VRP_RegisterFaction("Police", "police");
	VRP_SetFactionRankSalary(facId, 0, 1500);
	VRP_SetPlayerFaction(playerid, facId, 0);
	intVal = VRP_GetPlayerFaction(playerid);
	intVal = VRP_GetPlayerFactionRank(playerid);
	VRP_SetPlayerDuty(playerid, true);
	boolVal = VRP_IsPlayerOnDuty(playerid);

	new jobId = VRP_RegisterJob("Trucker", 300, 15, 100);
	intVal = VRP_GetJobIdByName("Trucker");
	VRP_SetPlayerJob(playerid, jobId);
	intVal = VRP_GetPlayerJob(playerid);
	intVal = VRP_GetPlayerJobLevel(playerid, jobId);
	intVal = VRP_GetPlayerJobXP(playerid, jobId);
	VRP_StartJobShift(playerid, 2);
	boolVal = VRP_IsPlayerWorking(playerid);
	intVal = VRP_GetPlayerJobStep(playerid);
	VRP_AdvanceJobStep(playerid);
	VRP_CompleteJobTask(playerid, 50);
	VRP_EndJobShift(playerid);

	VRP_SetPlayerCuffed(playerid, true, targetid);
	boolVal = VRP_IsPlayerCuffed(playerid);
	VRP_SetPlayerEscort(playerid, targetid);
	VRP_JailPlayer(playerid, 300, targetid, "Robbery");
	intVal = VRP_GetPlayerJailTime(playerid);
	VRP_ReducePlayerJailTime(playerid, 30);
	VRP_AddCriminalRecord(1, 2, "Grand Theft Auto", 1000, 300);

	VRP_SetPlayerDowned(playerid, targetid, 24);
	boolVal = VRP_IsPlayerDowned(playerid);
	intVal = VRP_GetPlayerBleedoutTime(playerid);
	VRP_RevivePlayer(playerid, targetid, 60.0);
	VRP_ForceBleedout(playerid);

	// 11. modules/shops.inc, modules/crafting.inc, modules/appearance.inc, modules/phone.inc & modules/crime.inc
	new shopId = VRP_RegisterShop("24/7 Market", 0);
	VRP_AddShopItem(shopId, "burger", 25);
	intVal = VRP_GetShopItemCount(shopId);
	VRP_GetShopItemData(shopId, 0, strBuf, sizeof(strBuf), intVal);
	VRP_BuyShopItem(playerid, shopId, 0, 1, false);

	new recId = VRP_RegisterRecipe("Burger Meal", "burger", 1, 3000);
	VRP_AddRecipeIngredient(recId, "burger", 1);
	boolVal = VRP_CanPlayerCraft(playerid, recId);
	VRP_StartCrafting(playerid, recId);

	boolVal = VRP_AreCharAccessoriesLoaded(playerid);
	VRP_SetCharacterSkin(playerid, 294);
	VRP_SetCharacterAccessory(playerid, 0, 18926, 2);
	VRP_ReapplyCharAccessories(playerid);
	VRP_RemoveCharacterAccessory(playerid, 0);

	VRP_GetPlayerPhoneNumber(playerid, strBuf, sizeof(strBuf));
	intVal = VRP_GetPlayerByPhoneNumber("555-0001");
	VRP_AddPhoneContact(playerid, "Mechanic", "555-0002");
	VRP_SendPhoneSMS(playerid, "555-0002", "Need a tow");
	VRP_StartPhoneCall(playerid, "555-0002");
	VRP_AnswerPhoneCall(targetid);
	VRP_HangupPhoneCall(playerid);

	new robId = VRP_RegisterRobberyPoint("Store Vault", 0.0, 0.0, 3.0, 900);
	VRP_StartRobbery(playerid, robId, 15000);
	VRP_StartVehicleChop(playerid, 1, 10000);

	#if defined _sampvoice_included
		VRP_SetPlayerRadioFrequency(playerid, 1);
		intVal = VRP_GetPlayerRadioFrequency(playerid);
	#endif

	#pragma unused intVal, fVal, boolVal
}

// Valida��o de assinaturas das Callbacks Headless
public VRP_OnCharacterLoaded(playerid, characterId)
{
	return 1;
}

public VRP_OnCharacterLoadFailed(playerid)
{
	return 1;
}

public VRP_OnEconomyLoaded(playerid, characterId)
{
	return 1;
}

public VRP_OnInventoryLoaded(playerid, characterId)
{
	return 1;
}

public VRP_OnInventoryPendingItemFail(playerid, const itemName[], amount)
{
	return 1;
}

public VRP_OnInvAsyncGiveResult(playerid, requestId, sessionToken, characterId, bool:success)
{
	return 1;
}

public VRP_OnMetadataLoaded(playerid, characterId)
{
	return 1;
}

public VRP_OnStatusLoaded(playerid, characterId)
{
	return 1;
}

public VRP_OnPlayerFactionLoaded(playerid, characterId)
{
	return 1;
}

public VRP_OnPlayerJobsLoaded(playerid, characterId)
{
	return 1;
}

public VRP_OnCharAccessoriesLoaded(playerid, characterId)
{
	return 1;
}

public VRP_OnPlayerAdminJailLoaded(playerid, characterId)
{
	return 1;
}

public VRP_OnVehiclePurchaseFailed(playerid)
{
	return 1;
}

public VRP_OnVehicleImpoundResult(vehDbId, bool:success)
{
	return 1;
}

public VRP_OnVehicleTrunkLoaded(vrpVehId, gameVehId)
{
	return 1;
}

public VRP_OnCraftCancelled(playerid, recipeId)
{
	return 1;
}

public VRP_OnBankTransferResult(fromPlayer, toPlayer, amount, bool:success)
{
	return 1;
}

public VRP_OnMoneyLaunderingResult(playerid, dirtyAmount, cleanReceived, feeAmount, bool:success)
{
	return 1;
}

public VRP_OnPropertySafeCashChanged(playerid, propId, amount, bool:deposit, bool:success)
{
	return 1;
}

public VRP_OnShopItemPurchased(playerid, shopId, const itemName[], amount, totalPrice)
{
	return 1;
}

public VRP_OnShopItemPurchaseResult(playerid, shopId, const itemName[], amount, totalPrice, bool:success)
{
	return 1;
}

// Callbacks adicionais das operacoes assincronas e persistencia.
public VRP_OnCharacterCreated(playerid, characterId) { return 1; }
public VRP_OnCharacterCreationFailed(playerid) { return 1; }
public VRP_OnCharacterNotFound(playerid) { return 1; }
public VRP_OnCharacterSaved(playerid, characterId) { return 1; }
public VRP_OnCharacterSaveResult(playerid, characterId, bool:success) { return 1; }
public VRP_OnCharSaveQueue(playerid, characterId) { return 1; }

public VRP_OnMetadataMutationResult(playerid, const key[], bool:success) { return 1; }
public VRP_OnStatusSaved(playerid, characterId, bool:success) { return 1; }
public VRP_OnStatusUpdated(playerid, Float:hunger, Float:thirst, Float:stress) { return 1; }
public VRP_OnStatusCritical(playerid, const statusType[]) { return 1; }

public VRP_OnInventoryUpdated(playerid) { return 1; }
public VRP_OnInventoryMutationResult(playerid, characterId, slot, bool:success) { return 1; }

public VRP_OnPlayerFactionChanged(playerid, factionId, rank) { return 1; }
public VRP_OnPlayerFactionChangeResult(playerid, factionId, rank, bool:success) { return 1; }
public VRP_OnPlayerDutyChanged(playerid, bool:onDuty) { return 1; }
public VRP_OnPlayerPaycheckReceived(playerid, amount) { return 1; }

public VRP_OnPlayerJobChanged(playerid, newJobId, oldJobId) { return 1; }
public VRP_OnPlayerJobChangeResult(playerid, newJobId, oldJobId, bool:success) { return 1; }
public VRP_OnJobShiftStarted(playerid, jobId) { return 1; }
public VRP_OnJobShiftEnded(playerid, jobId, totalDeliveries) { return 1; }
public VRP_OnJobStepUpdated(playerid, jobId, currentStep, totalSteps) { return 1; }
public VRP_OnJobTaskCompleted(playerid, jobId, payout, xpGained, bool:leveledUp) { return 1; }
public VRP_OnJobTaskResult(playerid, jobId, payout, bool:success) { return 1; }

public VRP_OnPropertyStorageLoaded(propId) { return 1; }
public VRP_OnPropertiesLoaded(count) { return 1; }
public VRP_OnPropertyPurchased(playerid, propId) { return 1; }
public VRP_OnPropertyPurchaseResult(playerid, propId, bool:success) { return 1; }
public VRP_OnPropertyLockChanged(propId, bool:locked) { return 1; }
public VRP_OnPropertyStorageUpdated(propId) { return 1; }
public VRP_OnPropStorageMutationResult(propId, slot, bool:success) { return 1; }

public VRP_OnVehiclePurchased(playerid, vehDbId, const plate[]) { return 1; }
public VRP_OnVehicleSpawned(vrpVehId, gameVehId) { return 1; }
public VRP_OnVehicleDespawned(vrpVehId) { return 1; }
public VRP_OnVehicleSaveResult(vrpVehId, bool:success) { return 1; }
public VRP_OnVehTrunkMutationResult(vrpVehId, slot, bool:success) { return 1; }
public VRP_OnVehicleLockChanged(vrpVehId, bool:locked) { return 1; }
public VRP_OnVehicleFuelUpdated(vrpVehId, gameVehId, Float:fuel) { return 1; }

public VRP_OnPlayerPoliceJailLoaded(playerid, characterId) { return 1; }
public VRP_OnPlayerCuffChanged(playerid, officerid, bool:cuffed) { return 1; }
public VRP_OnPlayerJailed(playerid, officerid, seconds, const reason[]) { return 1; }
public VRP_OnPlayerReleasedFromJail(playerid) { return 1; }
public VRP_OnCriminalRecordAdded(targetCharId, officerCharId, const offense[], fineAmount, jailSeconds) { return 1; }
public VRP_OnPlayerJailMutationResult(playerid, characterId, seconds, bool:success) { return 1; }
public VRP_OnCriminalRecordAddResult(targetCharId, bool:success) { return 1; }

public VRP_OnPhoneSMSReceived(playerid, const senderNumber[], const message[]) { return 1; }
public VRP_OnPhoneIncomingCall(targetPlayer, callerPlayer, const callerNumber[]) { return 1; }
public VRP_OnPhoneCallAnswered(playerid, otherPlayer) { return 1; }
public VRP_OnPhoneCallEnded(playerid, otherPlayer) { return 1; }
public VRP_OnPhoneContactSaved(playerid, bool:success) { return 1; }
public VRP_OnPhoneSMSStored(playerid, bool:success) { return 1; }


// Callbacks obrigatorios para chamadas diretas dos modulos VRP.
// O gamemode pode substituir estes stubs por implementacoes proprias.
public VRP_OnLogCreated(const category[], const message[])
{
	return 1;
}

public VRP_OnAdminDutyChanged(playerid, bool:onDuty)
{
	return 1;
}

public VRP_OnAccountBanned(targetAccountId, adminAccountId, const reason[], expiresAt)
{
	return 1;
}

public VRP_OnAdminJailStarted(playerid, seconds, const reason[])
{
	return 1;
}

public VRP_OnAdminJailEnded(playerid)
{
	return 1;
}

public VRP_OnReportCreated(reportId, senderId, const reason[])
{
	return 1;
}

public VRP_OnReportClaimed(reportId, adminId)
{
	return 1;
}

public VRP_OnReportClosed(reportId, adminId)
{
	return 1;
}

public VRP_OnAccountChecked(playerid, bool:exists)
{
	return 1;
}

public VRP_OnAccountRegistered(playerid, accountId)
{
	return 1;
}

public VRP_OnAccountLogged(playerid, accountId)
{
	return 1;
}

public VRP_OnAccountLoginFailed(playerid, reason)
{
	return 1;
}

public VRP_OnAccountRegistrationFailed(playerid)
{
	return 1;
}

public VRP_OnRobberyStarted(playerid, robberyId, const name[], Float:x, Float:y, Float:z)
{
	return 1;
}

public VRP_OnRobberyCompleted(playerid, robberyId, const name[])
{
	return 1;
}

public VRP_OnVehicleChopCompleted(playerid, gameVehId, model)
{
	return 1;
}

public VRP_OnItemDroppedOnGround(dropId, playerid, const itemName[], amount, const metadata[], Float:x, Float:y, Float:z, vw, interior)
{
	return 1;
}

public VRP_OnGroundDropPickedUp(dropId, playerid, const itemName[], amount, const metadata[])
{
	return 1;
}

public VRP_OnGroundDropRemoved(dropId)
{
	return 1;
}

public VRP_OnGarageVehiclesFetched(playerid, garageId, count)
{
	return 1;
}

public VRP_OnVehicleImpounded(vehDbId, officerCharId, fineAmount, const reason[])
{
	return 1;
}

public VRP_OnVehReleasedFromImpound(playerid, vehDbId, finePaid)
{
	return 1;
}

public VRP_OnVehicleReleaseResult(playerid, vehDbId, bool:success)
{
	return 1;
}

public VRP_OnCraftStarted(playerid, recipeId, const resultItem[], durationMs)
{
	return 1;
}

public VRP_OnCraftCompleted(playerid, recipeId, const resultItem[], amount)
{
	return 1;
}

public VRP_OnSkinChanged(playerid, newSkin)
{
	return 1;
}

public VRP_OnAccessoryUpdated(playerid, slot, bool:equipped)
{
	return 1;
}

public VRP_OnItemUsed(playerid, slot, const itemName[], const metadata[])
{
	return 1;
}

public VRP_OnMoneyChanged(playerid, newCash, oldCash, const reason[])
{
	return 1;
}

public VRP_OnBankChanged(playerid, newBank, oldBank, const reason[])
{
	return 1;
}

public VRP_OnBankStatementFetched(playerid, count)
{
	return 1;
}

public VRP_OnInvoiceCreated(targetCharId, invoiceId, amount, const title[])
{
	return 1;
}

public VRP_OnInvoiceCreationResult(targetCharId, invoiceId, bool:success)
{
	return 1;
}

public VRP_OnInvoicePaid(playerid, invoiceId, amount)
{
	return 1;
}

public VRP_OnInvoicePaymentResult(playerid, invoiceId, bool:success)
{
	return 1;
}

public VRP_OnDirtyMoneyChanged(playerid, newDirty, oldDirty, const reason[])
{
	return 1;
}

public VRP_OnMoneyLaundered(playerid, dirtyAmount, cleanReceived, feeAmount)
{
	return 1;
}

public VRP_OnPlayerInteract(playerid, pointId, const tag[], extraId)
{
	return 1;
}

public VRP_OnPlayerNotify(playerid, const type[], const message[], durationMs)
{
	return 0;
}
