#if defined _vrp_economy_included
	#endinput
#endif
#define _vrp_economy_included

#include <YSI_Coding\y_hooks>

enum E_VRP_ECONOMY_DATA
{
	ecoCash,
	ecoBank,
	bool:ecoLoaded
};

static EconomyData[MAX_PLAYERS][E_VRP_ECONOMY_DATA];

// Callbacks Headless
forward VRP_OnMoneyChanged(playerid, newCash, oldCash, const reason[]);
forward VRP_OnBankChanged(playerid, newBank, oldBank, const reason[]);
forward VRP_OnInvoiceCreated(targetCharId, invoiceId, amount, const title[]);
forward VRP_OnInvoicePaid(playerid, invoiceId, amount);

// Getters
stock VRP_GetCash(playerid)
{
	return EconomyData[playerid][ecoCash];
}

stock VRP_GetBank(playerid)
{
	return EconomyData[playerid][ecoBank];
}

// Dinheiro em Mãos (Carteira)
stock bool:VRP_GiveCash(playerid, amount, const reason[] = "System")
{
	if (!VRP_IsCharacterLoaded(playerid) || amount <= 0) return false;

	new old = EconomyData[playerid][ecoCash];
	EconomyData[playerid][ecoCash] += amount;

	ResetPlayerMoney(playerid);
	GivePlayerMoney(playerid, EconomyData[playerid][ecoCash]);

	VRP_Internal_SaveEconomy(playerid);
	CallLocalFunction("VRP_OnMoneyChanged", "ddds", playerid, EconomyData[playerid][ecoCash], old, reason);
	return true;
}

stock bool:VRP_TakeCash(playerid, amount, const reason[] = "System")
{
	if (!VRP_IsCharacterLoaded(playerid) || amount <= 0) return false;
	if (EconomyData[playerid][ecoCash] < amount) return false;

	new old = EconomyData[playerid][ecoCash];
	EconomyData[playerid][ecoCash] -= amount;

	ResetPlayerMoney(playerid);
	GivePlayerMoney(playerid, EconomyData[playerid][ecoCash]);

	VRP_Internal_SaveEconomy(playerid);
	CallLocalFunction("VRP_OnMoneyChanged", "ddds", playerid, EconomyData[playerid][ecoCash], old, reason);
	return true;
}

// Conta Bancária
stock bool:VRP_GiveBank(playerid, amount, const reason[] = "Bank Deposit")
{
	if (!VRP_IsCharacterLoaded(playerid) || amount <= 0) return false;

	new old = EconomyData[playerid][ecoBank];
	EconomyData[playerid][ecoBank] += amount;

	VRP_Internal_SaveEconomy(playerid);
	CallLocalFunction("VRP_OnBankChanged", "ddds", playerid, EconomyData[playerid][ecoBank], old, reason);
	return true;
}

stock bool:VRP_TakeBank(playerid, amount, const reason[] = "Bank Withdraw")
{
	if (!VRP_IsCharacterLoaded(playerid) || amount <= 0) return false;
	if (EconomyData[playerid][ecoBank] < amount) return false;

	new old = EconomyData[playerid][ecoBank];
	EconomyData[playerid][ecoBank] -= amount;

	VRP_Internal_SaveEconomy(playerid);
	CallLocalFunction("VRP_OnBankChanged", "ddds", playerid, EconomyData[playerid][ecoBank], old, reason);
	return true;
}

stock bool:VRP_TransferBank(fromPlayer, toPlayer, amount, const reason[] = "Transfer")
{
	if (!VRP_IsCharacterLoaded(fromPlayer) || !VRP_IsCharacterLoaded(toPlayer)) return false;
	if (!VRP_TakeBank(fromPlayer, amount, reason)) return false;

	VRP_GiveBank(toPlayer, amount, reason);
	return true;
}

// Sistema de Faturas / Multas
stock VRP_CreateInvoice(targetCharId, senderCharId, amount, const title[])
{
	if (amount <= 0) return 0;

	new query[384];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"INSERT INTO `vrp_invoices` (`target_char_id`, `sender_char_id`, `amount`, `title`) VALUES (%d, %d, %d, '%e')",
		targetCharId, senderCharId, amount, title
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnInvoiceInsert", "dds", targetCharId, amount, title);
	return 1;
}

forward VRP_Internal_OnInvoiceInsert(targetCharId, amount, const title[]);
public VRP_Internal_OnInvoiceInsert(targetCharId, amount, const title[])
{
	CallLocalFunction("VRP_OnInvoiceCreated", "ddds", targetCharId, cache_insert_id(), amount, title);
	return 1;
}

stock VRP_PayInvoice(playerid, invoiceId)
{
	if (!VRP_IsCharacterLoaded(playerid)) return 0;

	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT `amount` FROM `vrp_invoices` WHERE `id` = %d AND `target_char_id` = %d AND `is_paid` = 0 LIMIT 1",
		invoiceId, VRP_GetCharacterID(playerid)
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnInvoiceFetch", "dd", playerid, invoiceId);
	return 1;
}

forward VRP_Internal_OnInvoiceFetch(playerid, invoiceId);
public VRP_Internal_OnInvoiceFetch(playerid, invoiceId)
{
	if (!IsPlayerConnected(playerid) || cache_num_rows() == 0) return 0;

	new amount;
	cache_get_value_name_int(0, "amount", amount);

	if (!VRP_TakeBank(playerid, amount, "Invoice Payment")) return 0;

	new query[128];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_invoices` SET `is_paid` = 1 WHERE `id` = %d",
		invoiceId
	);
	mysql_tquery(VRP_GetDatabase(), query);

	CallLocalFunction("VRP_OnInvoicePaid", "ddd", playerid, invoiceId, amount);
	return 1;
}

static stock VRP_Internal_SaveEconomy(playerid)
{
	new query[192];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_characters` SET `cash` = %d, `bank` = %d WHERE `id` = %d",
		EconomyData[playerid][ecoCash], EconomyData[playerid][ecoBank], VRP_GetCharacterID(playerid)
	);
	mysql_tquery(VRP_GetDatabase(), query);
}

hook VRP_OnCharacterLoaded(playerid, characterId)
{
	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT `cash`, `bank` FROM `vrp_characters` WHERE `id` = %d LIMIT 1",
		characterId
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnEcoLoaded", "d", playerid);
	return 1;
}

forward VRP_Internal_OnEcoLoaded(playerid);
public VRP_Internal_OnEcoLoaded(playerid)
{
	if (!IsPlayerConnected(playerid) || cache_num_rows() == 0) return 0;

	cache_get_value_name_int(0, "cash", EconomyData[playerid][ecoCash]);
	cache_get_value_name_int(0, "bank", EconomyData[playerid][ecoBank]);
	EconomyData[playerid][ecoLoaded] = true;

	ResetPlayerMoney(playerid);
	GivePlayerMoney(playerid, EconomyData[playerid][ecoCash]);
	return 1;
}

hook OnPlayerConnect(playerid)
{
	EconomyData[playerid][ecoCash] = 0;
	EconomyData[playerid][ecoBank] = 0;
	EconomyData[playerid][ecoLoaded] = false;
	return 1;
}
