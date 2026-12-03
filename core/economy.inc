#if defined _vrp_economy_included
	#endinput
#endif
#define _vrp_economy_included

#include <YSI_Coding\y_hooks>

enum E_VRP_ECONOMY_DATA
{
	ecoCash,
	ecoBank,
	ecoDirtyMoney,
	bool:ecoLoaded
};

static EconomyData[MAX_PLAYERS][E_VRP_ECONOMY_DATA];

// Callbacks Headless
forward VRP_OnMoneyChanged(playerid, newCash, oldCash, const reason[]);
forward VRP_OnBankChanged(playerid, newBank, oldBank, const reason[]);
forward VRP_OnBankStatementFetched(playerid, count);
forward VRP_OnInvoiceCreated(targetCharId, invoiceId, amount, const title[]);
forward VRP_OnInvoiceCreationResult(targetCharId, invoiceId, bool:success);
forward VRP_OnInvoicePaid(playerid, invoiceId, amount);
forward VRP_OnInvoicePaymentResult(playerid, invoiceId, bool:success);
forward VRP_OnBankTransferResult(fromPlayer, toPlayer, amount, bool:success);
forward VRP_OnDirtyMoneyChanged(playerid, newDirty, oldDirty, const reason[]);
forward VRP_OnEconomyLoaded(playerid, characterId);
forward VRP_OnMoneyLaundered(playerid, dirtyAmount, cleanReceived, feeAmount);

// Getters
stock bool:VRP_IsEconomyLoaded(playerid)
{
	return (VRP_IsCharacterLoaded(playerid) && EconomyData[playerid][ecoLoaded]);
}

stock VRP_GetCash(playerid)
{
	if (!VRP_IsEconomyLoaded(playerid)) return 0;
	return EconomyData[playerid][ecoCash];
}

stock VRP_GetBank(playerid)
{
	if (!VRP_IsEconomyLoaded(playerid)) return 0;
	return EconomyData[playerid][ecoBank];
}

// Atualiza o cache após uma operação SQL que já alterou o saldo bancário.
stock bool:VRP_ApplyBankBalanceUpdateFrom(playerid, newBank, oldBank, const reason[])
{
	if (!VRP_IsEconomyLoaded(playerid) || newBank < 0) return false;

	EconomyData[playerid][ecoBank] = newBank;
	CallLocalFunction("VRP_OnBankChanged", "ddds", playerid, newBank, oldBank, reason);
	return true;
}

stock bool:VRP_ApplyBankBalanceUpdate(playerid, newBank, const reason[])
{
	if (!VRP_IsEconomyLoaded(playerid)) return false;
	return VRP_ApplyBankBalanceUpdateFrom(playerid, newBank, EconomyData[playerid][ecoBank], reason);
}

stock bool:VRP_ApplyCashBalanceUpdate(playerid, newCash, const reason[])
{
	if (!VRP_IsEconomyLoaded(playerid) || newCash < 0) return false;

	new oldCash = EconomyData[playerid][ecoCash];
	EconomyData[playerid][ecoCash] = newCash;
	ResetPlayerMoney(playerid);
	GivePlayerMoney(playerid, newCash);
	CallLocalFunction("VRP_OnMoneyChanged", "ddds", playerid, newCash, oldCash, reason);
	return true;
}

// Dinheiro em Mãos (Carteira)
stock bool:VRP_GiveCash(playerid, amount, const reason[] = "System")
{
	if (!VRP_IsEconomyLoaded(playerid) || amount <= 0
		|| amount > (2147483647 - EconomyData[playerid][ecoCash])) return false;

	new old = EconomyData[playerid][ecoCash];
	EconomyData[playerid][ecoCash] += amount;
	ResetPlayerMoney(playerid);
	GivePlayerMoney(playerid, EconomyData[playerid][ecoCash]);

	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_characters` SET `cash` = `cash` + %d WHERE `id` = %d AND `cash` <= %d",
		amount, VRP_GetCharacterID(playerid), 2147483647 - amount
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnCashMutationUpdated", "ddddds",
		playerid, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid), amount, 1, reason);
	CallLocalFunction("VRP_OnMoneyChanged", "ddds", playerid, EconomyData[playerid][ecoCash], old, reason);
	return true;
}

stock bool:VRP_TakeCash(playerid, amount, const reason[] = "System")
{
	if (!VRP_IsEconomyLoaded(playerid) || amount <= 0 || EconomyData[playerid][ecoCash] < amount) return false;

	new old = EconomyData[playerid][ecoCash];
	EconomyData[playerid][ecoCash] -= amount;
	ResetPlayerMoney(playerid);
	GivePlayerMoney(playerid, EconomyData[playerid][ecoCash]);

	new query[192];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_characters` SET `cash` = `cash` - %d WHERE `id` = %d AND `cash` >= %d",
		amount, VRP_GetCharacterID(playerid), amount
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnCashMutationUpdated", "ddddds",
		playerid, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid), amount, 0, reason);
	CallLocalFunction("VRP_OnMoneyChanged", "ddds", playerid, EconomyData[playerid][ecoCash], old, reason);
	return true;
}

forward VRP_Internal_OnCashMutationUpdated(playerid, sessionToken, characterId, amount, bool:isCredit, const reason[]);
public VRP_Internal_OnCashMutationUpdated(playerid, sessionToken, characterId, amount, bool:isCredit, const reason[])
{
	if (cache_affected_rows() > 0) return 1;
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid) || VRP_GetCharacterID(playerid) != characterId
		|| !VRP_IsEconomyLoaded(playerid)) return 0;

	new currentCash = EconomyData[playerid][ecoCash];
	new restoredCash = isCredit ? (currentCash - amount) : (currentCash + amount);
	if (restoredCash < 0 || restoredCash > 2147483647) return 0;
	VRP_ApplyCashBalanceUpdate(playerid, restoredCash, "Cash Operation Failed");
	return 0;
}

// Conta Bancária + Registro de Extrato
static stock VRP_Internal_LogBankTx(characterId, const type[], amount, const description[])
{
	new safeDescription[64];
	format(safeDescription, sizeof(safeDescription), "%s", description);

	new query[320];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"INSERT INTO `vrp_bank_transactions` (`character_id`, `type`, `amount`, `description`) VALUES (%d, '%e', %d, '%e')",
		characterId, type, amount, safeDescription
	);
	mysql_tquery(VRP_GetDatabase(), query);
}

stock bool:VRP_GiveBank(playerid, amount, const reason[] = "Bank Deposit")
{
	if (!VRP_IsEconomyLoaded(playerid) || amount <= 0
		|| amount > (2147483647 - EconomyData[playerid][ecoBank])) return false;

	new oldBank = EconomyData[playerid][ecoBank];
	EconomyData[playerid][ecoBank] += amount;

	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_characters` SET `bank` = `bank` + %d WHERE `id` = %d AND `bank` <= %d",
		amount, VRP_GetCharacterID(playerid), 2147483647 - amount
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnBankMutationUpdated", "dddddds",
		playerid, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid),
		amount, oldBank, 1, reason
	);
	return true;
}

stock bool:VRP_TakeBank(playerid, amount, const reason[] = "Bank Withdraw")
{
	if (!VRP_IsEconomyLoaded(playerid) || amount <= 0) return false;
	if (EconomyData[playerid][ecoBank] < amount) return false;

	new oldBank = EconomyData[playerid][ecoBank];
	EconomyData[playerid][ecoBank] -= amount;

	new query[192];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_characters` SET `bank` = `bank` - %d WHERE `id` = %d AND `bank` >= %d",
		amount, VRP_GetCharacterID(playerid), amount
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnBankMutationUpdated", "dddddds",
		playerid, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid),
		amount, oldBank, 0, reason
	);
	return true;
}

forward VRP_Internal_OnBankMutationUpdated(playerid, sessionToken, characterId, amount, oldBank, bool:isCredit, const reason[]);
public VRP_Internal_OnBankMutationUpdated(playerid, sessionToken, characterId, amount, oldBank, bool:isCredit, const reason[])
{
	if (cache_affected_rows() <= 0)
	{
		if (VRP_IsPlayerSessionValid(playerid, sessionToken)
			&& VRP_IsCharacterLoaded(playerid)
			&& VRP_GetCharacterID(playerid) == characterId
			&& VRP_IsEconomyLoaded(playerid))
		{
			new currentBank = EconomyData[playerid][ecoBank];
			new restoredBank = isCredit ? (currentBank - amount) : (currentBank + amount);
			VRP_ApplyBankBalanceUpdateFrom(playerid, restoredBank, currentBank, "Bank Operation Failed");
		}
		return 0;
	}

	if (isCredit)
		VRP_Internal_LogBankTx(characterId, "credit", amount, reason);
	else
		VRP_Internal_LogBankTx(characterId, "debit", amount, reason);

	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId
		|| !VRP_IsEconomyLoaded(playerid)) return 1;

	VRP_ApplyBankBalanceUpdateFrom(playerid, EconomyData[playerid][ecoBank], oldBank, reason);
	return 1;
}

stock bool:VRP_TransferBank(fromPlayer, toPlayer, amount, const reason[] = "Transfer")
{
	if (fromPlayer == toPlayer || amount <= 0
		|| !VRP_IsEconomyLoaded(fromPlayer) || !VRP_IsEconomyLoaded(toPlayer)) return false;

	new fromCharacterId = VRP_GetCharacterID(fromPlayer);
	new toCharacterId = VRP_GetCharacterID(toPlayer);
	if (fromCharacterId <= 0 || toCharacterId <= 0 || fromCharacterId == toCharacterId) return false;
	if (EconomyData[fromPlayer][ecoBank] < amount
		|| amount > (2147483647 - EconomyData[toPlayer][ecoBank])) return false;

	new oldFromBank = EconomyData[fromPlayer][ecoBank];
	new oldToBank = EconomyData[toPlayer][ecoBank];
	// Reserva os valores em memória enquanto a transferência é processada no banco.
	EconomyData[fromPlayer][ecoBank] -= amount;
	EconomyData[toPlayer][ecoBank] += amount;

	new query[384];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_characters` AS src "
		"INNER JOIN `vrp_characters` AS dst ON dst.`id` = %d "
		"SET src.`bank` = src.`bank` - %d, dst.`bank` = dst.`bank` + %d "
		"WHERE src.`id` = %d AND src.`bank` >= %d AND dst.`bank` <= %d",
		toCharacterId, amount, amount, fromCharacterId, amount, 2147483647 - amount
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnBankTransferUpdated", "ddddddddds",
		fromPlayer, toPlayer, fromCharacterId, toCharacterId,
		VRP_GetPlayerSessionToken(fromPlayer), VRP_GetPlayerSessionToken(toPlayer),
		amount, oldFromBank, oldToBank, reason
	);
	return true;
}

forward VRP_Internal_OnBankTransferUpdated(fromPlayer, toPlayer, fromCharacterId, toCharacterId, fromToken, toToken, amount, oldFromBank, oldToBank, const reason[]);
public VRP_Internal_OnBankTransferUpdated(fromPlayer, toPlayer, fromCharacterId, toCharacterId, fromToken, toToken, amount, oldFromBank, oldToBank, const reason[])
{
	if (cache_affected_rows() <= 0)
	{
		if (VRP_IsPlayerSessionValid(fromPlayer, fromToken)
			&& VRP_IsCharacterLoaded(fromPlayer)
			&& VRP_GetCharacterID(fromPlayer) == fromCharacterId)
		{
			VRP_ApplyBankBalanceUpdateFrom(fromPlayer, EconomyData[fromPlayer][ecoBank] + amount,
				EconomyData[fromPlayer][ecoBank], "Transfer Failed");
		}
		if (VRP_IsPlayerSessionValid(toPlayer, toToken)
			&& VRP_IsCharacterLoaded(toPlayer)
			&& VRP_GetCharacterID(toPlayer) == toCharacterId)
		{
			VRP_ApplyBankBalanceUpdateFrom(toPlayer, EconomyData[toPlayer][ecoBank] - amount,
				EconomyData[toPlayer][ecoBank], "Transfer Failed");
		}
		if (VRP_IsPlayerSessionValid(fromPlayer, fromToken))
			CallLocalFunction("VRP_OnBankTransferResult", "dddd", fromPlayer, toPlayer, amount, 0);
		return 0;
	}

	VRP_Internal_LogBankTx(fromCharacterId, "debit", amount, reason);
	VRP_Internal_LogBankTx(toCharacterId, "credit", amount, reason);

	new query[192];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT `id`, `bank` FROM `vrp_characters` WHERE `id` IN (%d, %d)",
		fromCharacterId, toCharacterId
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnBankTransferFetched", "ddddddddds",
		fromPlayer, toPlayer, fromCharacterId, toCharacterId, fromToken, toToken,
		amount, oldFromBank, oldToBank, reason
	);
	return 1;
}

forward VRP_Internal_OnBankTransferFetched(fromPlayer, toPlayer, fromCharacterId, toCharacterId, fromToken, toToken, amount, oldFromBank, oldToBank, const reason[]);
public VRP_Internal_OnBankTransferFetched(fromPlayer, toPlayer, fromCharacterId, toCharacterId, fromToken, toToken, amount, oldFromBank, oldToBank, const reason[])
{
	if (cache_num_rows() == 2)
	{
		new fromBank, toBank, rowCharacterId;
		for (new row = 0; row < 2; row++)
		{
			cache_get_value_name_int(row, "id", rowCharacterId);
			if (rowCharacterId == fromCharacterId)
				cache_get_value_name_int(row, "bank", fromBank);
			else if (rowCharacterId == toCharacterId)
				cache_get_value_name_int(row, "bank", toBank);
			else
				return 0;
		}

		if (VRP_IsPlayerSessionValid(fromPlayer, fromToken)
			&& VRP_IsCharacterLoaded(fromPlayer)
			&& VRP_GetCharacterID(fromPlayer) == fromCharacterId)
		{
			VRP_ApplyBankBalanceUpdateFrom(fromPlayer, fromBank, oldFromBank, reason);
		}
		if (VRP_IsPlayerSessionValid(toPlayer, toToken)
			&& VRP_IsCharacterLoaded(toPlayer)
			&& VRP_GetCharacterID(toPlayer) == toCharacterId)
		{
			VRP_ApplyBankBalanceUpdateFrom(toPlayer, toBank, oldToBank, reason);
		}
	}
	if (VRP_IsPlayerSessionValid(fromPlayer, fromToken))
		CallLocalFunction("VRP_OnBankTransferResult", "dddd", fromPlayer, toPlayer, amount, 1);
	return 1;
}

// Dinheiro Sujo (Carteira Ilegal)
stock VRP_GetDirtyMoney(playerid)
{
	if (!VRP_IsEconomyLoaded(playerid)) return 0;
	return EconomyData[playerid][ecoDirtyMoney];
}

stock bool:VRP_GiveDirtyMoney(playerid, amount, const reason[] = "Illegal Activity")
{
	if (!VRP_IsEconomyLoaded(playerid) || amount <= 0
		|| amount > (2147483647 - EconomyData[playerid][ecoDirtyMoney])) return false;

	new old = EconomyData[playerid][ecoDirtyMoney];
	EconomyData[playerid][ecoDirtyMoney] += amount;
	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_characters` SET `dirty_money` = `dirty_money` + %d WHERE `id` = %d AND `dirty_money` <= %d",
		amount, VRP_GetCharacterID(playerid), 2147483647 - amount);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnDirtyMoneyMutationUpdated", "ddddds",
		playerid, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid), amount, 1, reason);
	CallLocalFunction("VRP_OnDirtyMoneyChanged", "ddds", playerid, EconomyData[playerid][ecoDirtyMoney], old, reason);
	return true;
}

stock bool:VRP_TakeDirtyMoney(playerid, amount, const reason[] = "System")
{
	if (!VRP_IsEconomyLoaded(playerid) || amount <= 0 || EconomyData[playerid][ecoDirtyMoney] < amount) return false;

	new old = EconomyData[playerid][ecoDirtyMoney];
	EconomyData[playerid][ecoDirtyMoney] -= amount;
	new query[192];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_characters` SET `dirty_money` = `dirty_money` - %d WHERE `id` = %d AND `dirty_money` >= %d",
		amount, VRP_GetCharacterID(playerid), amount);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnDirtyMoneyMutationUpdated", "ddddds",
		playerid, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid), amount, 0, reason);
	CallLocalFunction("VRP_OnDirtyMoneyChanged", "ddds", playerid, EconomyData[playerid][ecoDirtyMoney], old, reason);
	return true;
}

forward VRP_Internal_OnDirtyMoneyMutationUpdated(playerid, sessionToken, characterId, amount, bool:isCredit, const reason[]);
public VRP_Internal_OnDirtyMoneyMutationUpdated(playerid, sessionToken, characterId, amount, bool:isCredit, const reason[])
{
	if (cache_affected_rows() > 0) return 1;
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid) || VRP_GetCharacterID(playerid) != characterId
		|| !VRP_IsEconomyLoaded(playerid)) return 0;

	new currentDirty = EconomyData[playerid][ecoDirtyMoney];
	new restoredDirty = isCredit ? (currentDirty - amount) : (currentDirty + amount);
	if (restoredDirty < 0 || restoredDirty > 2147483647) return 0;
	EconomyData[playerid][ecoDirtyMoney] = restoredDirty;
	CallLocalFunction("VRP_OnDirtyMoneyChanged", "ddds", playerid, restoredDirty, currentDirty, "Dirty Money Operation Failed");
	return 0;
}

// Lavagem de Dinheiro (converte dinheiro sujo após confirmação atômica no MySQL)
forward VRP_OnMoneyLaunderingResult(playerid, dirtyAmount, cleanReceived, feeAmount, bool:success);

stock bool:VRP_LaunderMoney(playerid, dirtyAmount, Float:feePercent = 20.0, bool:toBank = false)
{
	if (!VRP_IsEconomyLoaded(playerid) || dirtyAmount <= 0) return false;
	if (feePercent < 0.0 || feePercent > 100.0) return false;
	if (EconomyData[playerid][ecoDirtyMoney] < dirtyAmount) return false;

	new feeAmount = floatround(float(dirtyAmount) * (feePercent / 100.0));
	new cleanReceived = dirtyAmount - feeAmount;
	if (toBank && cleanReceived > (2147483647 - EconomyData[playerid][ecoBank])) return false;
	if (!toBank && cleanReceived > (2147483647 - EconomyData[playerid][ecoCash])) return false;

	new oldDirty = EconomyData[playerid][ecoDirtyMoney];
	new oldCash = EconomyData[playerid][ecoCash];
	new oldBank = EconomyData[playerid][ecoBank];
	EconomyData[playerid][ecoDirtyMoney] -= dirtyAmount;
	if (toBank)
		EconomyData[playerid][ecoBank] += cleanReceived;
	else
	{
		EconomyData[playerid][ecoCash] += cleanReceived;
		ResetPlayerMoney(playerid);
		GivePlayerMoney(playerid, EconomyData[playerid][ecoCash]);
	}

	new query[320];
	if (toBank)
	{
		mysql_format(VRP_GetDatabase(), query, sizeof(query),
			"UPDATE `vrp_characters` SET `dirty_money` = `dirty_money` - %d, `bank` = `bank` + %d "
			"WHERE `id` = %d AND `dirty_money` >= %d AND `bank` <= %d",
			dirtyAmount, cleanReceived, VRP_GetCharacterID(playerid), dirtyAmount, 2147483647 - cleanReceived);
	}
	else
	{
		mysql_format(VRP_GetDatabase(), query, sizeof(query),
			"UPDATE `vrp_characters` SET `dirty_money` = `dirty_money` - %d, `cash` = `cash` + %d "
			"WHERE `id` = %d AND `dirty_money` >= %d AND `cash` <= %d",
			dirtyAmount, cleanReceived, VRP_GetCharacterID(playerid), dirtyAmount, 2147483647 - cleanReceived);
	}
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnMoneyLaundered", "dddddddddd",
		playerid, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid),
		dirtyAmount, cleanReceived, feeAmount, toBank, oldDirty, oldCash, oldBank);
	return true;
}

forward VRP_Internal_OnMoneyLaundered(playerid, sessionToken, characterId, dirtyAmount, cleanReceived, feeAmount, bool:toBank, oldDirty, oldCash, oldBank);
public VRP_Internal_OnMoneyLaundered(playerid, sessionToken, characterId, dirtyAmount, cleanReceived, feeAmount, bool:toBank, oldDirty, oldCash, oldBank)
{
	new bool:success = (cache_affected_rows() > 0);
	if (success)
	{
		if (toBank && cleanReceived > 0)
		{
			new logQuery[256];
			mysql_format(VRP_GetDatabase(), logQuery, sizeof(logQuery),
				"INSERT INTO `vrp_bank_transactions` (`character_id`, `type`, `amount`, `description`) "
				"VALUES (%d, 'credit', %d, 'Laundered Funds')", characterId, cleanReceived);
			mysql_tquery(VRP_GetDatabase(), logQuery);
		}
	}
	else if (VRP_IsPlayerSessionValid(playerid, sessionToken)
		&& VRP_IsCharacterLoaded(playerid) && VRP_GetCharacterID(playerid) == characterId
		&& VRP_IsEconomyLoaded(playerid))
	{
		new currentDirty = EconomyData[playerid][ecoDirtyMoney];
		EconomyData[playerid][ecoDirtyMoney] += dirtyAmount;
		CallLocalFunction("VRP_OnDirtyMoneyChanged", "ddds", playerid,
			EconomyData[playerid][ecoDirtyMoney], currentDirty, "Money Laundering Failed");
		if (toBank)
		{
			new currentBank = EconomyData[playerid][ecoBank];
			if (currentBank >= cleanReceived)
				VRP_ApplyBankBalanceUpdateFrom(playerid, currentBank - cleanReceived, currentBank, "Money Laundering Failed");
		}
		else
		{
			new currentCash = EconomyData[playerid][ecoCash];
			if (currentCash >= cleanReceived)
				VRP_ApplyCashBalanceUpdate(playerid, currentCash - cleanReceived, "Money Laundering Failed");
		}
	}

	if (VRP_IsPlayerSessionValid(playerid, sessionToken)
		&& VRP_IsCharacterLoaded(playerid) && VRP_GetCharacterID(playerid) == characterId
		&& VRP_IsEconomyLoaded(playerid))
	{
		if (success)
		{
			CallLocalFunction("VRP_OnDirtyMoneyChanged", "ddds", playerid,
				EconomyData[playerid][ecoDirtyMoney], oldDirty, "Money Laundering");
			if (cleanReceived > 0)
			{
				if (toBank)
					CallLocalFunction("VRP_OnBankChanged", "ddds", playerid, EconomyData[playerid][ecoBank], oldBank, "Laundered Funds");
				else
					CallLocalFunction("VRP_OnMoneyChanged", "ddds", playerid, EconomyData[playerid][ecoCash], oldCash, "Laundered Funds");
			}
			CallLocalFunction("VRP_OnMoneyLaundered", "dddd", playerid, dirtyAmount, cleanReceived, feeAmount);
		}
		CallLocalFunction("VRP_OnMoneyLaunderingResult", "ddddd", playerid, dirtyAmount, cleanReceived, feeAmount, success);
	}
	return success;
}

// Cobrança de Imposto sobre o Saldo Bancário (ex: IPVA, IPTU, Imposto de Renda)
stock VRP_ApplyBankTax(playerid, Float:taxPercent, const taxReason[] = "Government Tax")
{
	if (!VRP_IsEconomyLoaded(playerid) || taxPercent <= 0.0 || taxPercent > 100.0) return 0;

	new bankBalance = EconomyData[playerid][ecoBank];
	if (bankBalance <= 0) return 0;

	new taxAmount = floatround(float(bankBalance) * (taxPercent / 100.0));
	if (taxAmount > 0)
	{
		VRP_TakeBank(playerid, taxAmount, taxReason);
	}
	return taxAmount;
}

// Consultar Extrato Bancário (últimas transações)
stock bool:VRP_FetchBankStatement(playerid, limit = 15)
{
	if (!VRP_IsEconomyLoaded(playerid) || limit <= 0) return false;
	if (limit > 100) limit = 100;

	new query[192];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT `type`, `amount`, `description`, `created_at` FROM `vrp_bank_transactions` WHERE `character_id` = %d ORDER BY `id` DESC LIMIT %d",
		VRP_GetCharacterID(playerid), limit
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnStatementFetch", "dd",
		playerid, VRP_GetPlayerSessionToken(playerid)
	);
	return true;
}

forward VRP_Internal_OnStatementFetch(playerid, sessionToken);
public VRP_Internal_OnStatementFetch(playerid, sessionToken)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken) || !VRP_IsEconomyLoaded(playerid)) return 0;
	CallLocalFunction("VRP_OnBankStatementFetched", "dd", playerid, cache_num_rows());
	return 1;
}

stock bool:VRP_GetFetchedTransaction(rowIndex, type[], typeLen = 12, &amount = 0, description[] = "", descLen = 64, dateStr[] = "", dateLen = 24)
{
	if (rowIndex < 0 || rowIndex >= cache_num_rows()) return false;
	cache_get_value_name(rowIndex, "type", type, typeLen);
	cache_get_value_name_int(rowIndex, "amount", amount);
	cache_get_value_name(rowIndex, "description", description, descLen);
	cache_get_value_name(rowIndex, "created_at", dateStr, dateLen);
	return true;
}

// Sistema de Faturas / Multas
stock VRP_CreateInvoice(targetCharId, senderCharId, amount, const title[])
{
	if (targetCharId <= 0 || senderCharId < 0 || amount <= 0
		|| !strlen(title) || strlen(title) >= 64) return 0;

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
	new invoiceId = cache_insert_id();
	if (invoiceId <= 0)
	{
		CallLocalFunction("VRP_OnInvoiceCreationResult", "ddd", targetCharId, 0, 0);
		return 0;
	}
	CallLocalFunction("VRP_OnInvoiceCreated", "ddds", targetCharId, invoiceId, amount, title);
	CallLocalFunction("VRP_OnInvoiceCreationResult", "ddd", targetCharId, invoiceId, 1);
	return 1;
}

stock VRP_PayInvoice(playerid, invoiceId)
{
	if (!VRP_IsEconomyLoaded(playerid) || invoiceId <= 0) return 0;

	new query[320];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_invoices` AS i "
		"INNER JOIN `vrp_characters` AS c ON c.`id` = i.`target_char_id` "
		"SET i.`is_paid` = 1, c.`bank` = c.`bank` - i.`amount` "
		"WHERE i.`id` = %d AND i.`target_char_id` = %d "
		"AND i.`is_paid` = 0 AND c.`bank` >= i.`amount`",
		invoiceId, VRP_GetCharacterID(playerid)
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnInvoicePaymentUpdated", "dddd",
		playerid, invoiceId, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid)
	);
	return 1;
}

forward VRP_Internal_OnInvoicePaymentUpdated(playerid, invoiceId, sessionToken, characterId);
public VRP_Internal_OnInvoicePaymentUpdated(playerid, invoiceId, sessionToken, characterId)
{
	// A única atualização que vence altera simultaneamente a fatura e o saldo.
	if (cache_affected_rows() <= 0) return 0;

	new query[192];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT i.`amount`, c.`bank` FROM `vrp_invoices` AS i "
		"INNER JOIN `vrp_characters` AS c ON c.`id` = i.`target_char_id` "
		"WHERE i.`id` = %d AND i.`target_char_id` = %d AND i.`is_paid` = 1 LIMIT 1",
		invoiceId, characterId
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnInvoicePaymentFetched", "dddd",
		playerid, invoiceId, sessionToken, characterId
	);
	return 1;
}

forward VRP_Internal_OnInvoicePaymentFetched(playerid, invoiceId, sessionToken, characterId);
public VRP_Internal_OnInvoicePaymentFetched(playerid, invoiceId, sessionToken, characterId)
{
	if (cache_num_rows() == 0)
	{
		if (VRP_IsPlayerSessionValid(playerid, sessionToken))
			CallLocalFunction("VRP_OnInvoicePaymentResult", "ddd", playerid, invoiceId, 0);
		return 0;
	}

	new amount, newBank;
	cache_get_value_name_int(0, "amount", amount);
	cache_get_value_name_int(0, "bank", newBank);

	VRP_Internal_LogBankTx(characterId, "debit", amount, "Invoice Payment");

	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId
		|| !VRP_IsEconomyLoaded(playerid)) return 1;

	new oldBank = EconomyData[playerid][ecoBank];
	EconomyData[playerid][ecoBank] = newBank;
	CallLocalFunction("VRP_OnBankChanged", "ddds", playerid, newBank, oldBank, "Invoice Payment");
	CallLocalFunction("VRP_OnInvoicePaid", "ddd", playerid, invoiceId, amount);
	CallLocalFunction("VRP_OnInvoicePaymentResult", "ddd", playerid, invoiceId, 1);
	return 1;
}


hook VRP_OnCharacterLoaded(playerid, characterId)
{
	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT `cash`, `bank`, `dirty_money` FROM `vrp_characters` WHERE `id` = %d LIMIT 1",
		characterId
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnEcoLoaded", "ddd",
		playerid, VRP_GetPlayerSessionToken(playerid), characterId
	);
	return 1;
}

forward VRP_Internal_OnEcoLoaded(playerid, sessionToken, characterId);
public VRP_Internal_OnEcoLoaded(playerid, sessionToken, characterId)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId
		|| cache_num_rows() == 0) return 0;

	cache_get_value_name_int(0, "cash", EconomyData[playerid][ecoCash]);
	cache_get_value_name_int(0, "bank", EconomyData[playerid][ecoBank]);
	cache_get_value_name_int(0, "dirty_money", EconomyData[playerid][ecoDirtyMoney]);
	EconomyData[playerid][ecoLoaded] = true;

	ResetPlayerMoney(playerid);
	GivePlayerMoney(playerid, EconomyData[playerid][ecoCash]);
	CallLocalFunction("VRP_OnEconomyLoaded", "dd", playerid, characterId);
	return 1;
}

hook OnPlayerConnect(playerid)
{
	EconomyData[playerid][ecoCash] = 0;
	EconomyData[playerid][ecoBank] = 0;
	EconomyData[playerid][ecoDirtyMoney] = 0;
	EconomyData[playerid][ecoLoaded] = false;
	return 1;
}
