#if defined _vrp_jobs_included
	#endinput
#endif
#define _vrp_jobs_included

#include <YSI_Coding\y_hooks>

enum E_VRP_JOB_DEF
{
	bool:jDefExists,
	jDefName[32],
	jDefBasePay,
	jDefXpPerTask,
	jDefXpPerLevel
};

enum E_VRP_PLAYER_JOB_STATE
{
	pJobID,
	bool:pJobWorking,
	pJobStep,
	pJobTotalSteps,
	pJobDeliveriesCount
};

static RegisteredJobs[VRP_MAX_JOBS][E_VRP_JOB_DEF];
static PlayerJobState[MAX_PLAYERS][E_VRP_PLAYER_JOB_STATE];
static PlayerJobLevel[MAX_PLAYERS][VRP_MAX_JOBS];
static PlayerJobXP[MAX_PLAYERS][VRP_MAX_JOBS];
static bool:PlayerJobCoreLoaded[MAX_PLAYERS];
static bool:PlayerJobStatsLoaded[MAX_PLAYERS];
static bool:PlayerJobChangePending[MAX_PLAYERS];
static bool:PlayerJobTaskPending[MAX_PLAYERS];
static PlayerJobPendingOldLevel[MAX_PLAYERS];
static PlayerJobPendingOldXP[MAX_PLAYERS];
static PlayerJobPendingNewLevel[MAX_PLAYERS];
static PlayerJobPendingNewXP[MAX_PLAYERS];
static PlayerJobPendingPayout[MAX_PLAYERS];
static PlayerJobPendingJobId[MAX_PLAYERS];
static PlayerJobPendingSession[MAX_PLAYERS];
static PlayerJobPendingCharacter[MAX_PLAYERS];
static PlayerJobPendingXPGained[MAX_PLAYERS];
static bool:PlayerJobPendingLeveled[MAX_PLAYERS];

forward VRP_OnPlayerJobsLoaded(playerid, characterId);
stock bool:VRP_IsPlayerJobsLoaded(playerid)
{
	return (VRP_IsCharacterLoaded(playerid)
		&& PlayerJobCoreLoaded[playerid] && PlayerJobStatsLoaded[playerid]);
}

// Callbacks Headless para o Gamemode (BRC)
forward VRP_OnPlayerJobChanged(playerid, newJobId, oldJobId);
forward VRP_OnPlayerJobChangeResult(playerid, newJobId, oldJobId, bool:success);
forward VRP_OnJobShiftStarted(playerid, jobId);
forward VRP_OnJobShiftEnded(playerid, jobId, totalDeliveries);
forward VRP_OnJobStepUpdated(playerid, jobId, currentStep, totalSteps);
forward VRP_OnJobTaskCompleted(playerid, jobId, payout, xpGained, bool:leveledUp);
forward VRP_OnJobTaskResult(playerid, jobId, payout, bool:success);

// Registrar um novo emprego civil (chamado no OnGameModeInit)
stock VRP_RegisterJob(const jobName[], basePay = 250, xpPerTask = 10, xpPerLevel = 100)
{
	if (!strlen(jobName) || basePay < 0 || xpPerTask < 0 || xpPerLevel <= 0) return -1;
	for (new i = 1; i < VRP_MAX_JOBS; i++) // 0 = Desempregado
	{
		if (!RegisteredJobs[i][jDefExists])
		{
			RegisteredJobs[i][jDefExists] = true;
			format(RegisteredJobs[i][jDefName], 32, "%s", jobName);
			RegisteredJobs[i][jDefBasePay] = basePay;
			RegisteredJobs[i][jDefXpPerTask] = xpPerTask;
			RegisteredJobs[i][jDefXpPerLevel] = xpPerLevel;
			return i;
		}
	}
	return -1;
}

stock VRP_GetJobIdByName(const jobName[])
{
	for (new i = 1; i < VRP_MAX_JOBS; i++)
	{
		if (RegisteredJobs[i][jDefExists] && !strcmp(RegisteredJobs[i][jDefName], jobName, false))
		{
			return i;
		}
	}
	return 0;
}

// Getters Públicos
stock VRP_GetPlayerJob(playerid)
{
	if (!VRP_IsPlayerJobsLoaded(playerid)) return 0;
	return PlayerJobState[playerid][pJobID];
}

stock bool:VRP_IsPlayerWorking(playerid)
{
	return (VRP_IsPlayerJobsLoaded(playerid) && PlayerJobState[playerid][pJobWorking]);
}

stock VRP_GetPlayerJobStep(playerid)
{
	if (!VRP_IsPlayerJobsLoaded(playerid)) return 0;
	return PlayerJobState[playerid][pJobStep];
}

stock VRP_GetPlayerJobLevel(playerid, jobId)
{
	if (!VRP_IsPlayerJobsLoaded(playerid) || jobId <= 0 || jobId >= VRP_MAX_JOBS) return 0;
	return (PlayerJobLevel[playerid][jobId] < 1) ? 1 : PlayerJobLevel[playerid][jobId];
}

stock VRP_GetPlayerJobXP(playerid, jobId)
{
	if (!VRP_IsPlayerJobsLoaded(playerid) || jobId <= 0 || jobId >= VRP_MAX_JOBS) return 0;
	return PlayerJobXP[playerid][jobId];
}

static stock bool:VRP_Internal_SaveJobProgress(playerid, jobId, level, xp, payout, xpGained, bool:leveledUp)
{
	if (PlayerJobTaskPending[playerid] || !VRP_IsPlayerJobsLoaded(playerid)
		|| jobId <= 0 || jobId >= VRP_MAX_JOBS || !RegisteredJobs[jobId][jDefExists]
		|| payout < 0) return false;

	PlayerJobTaskPending[playerid] = true;
	PlayerJobPendingOldLevel[playerid] = PlayerJobLevel[playerid][jobId];
	PlayerJobPendingOldXP[playerid] = PlayerJobXP[playerid][jobId];
	PlayerJobPendingNewLevel[playerid] = level;
	PlayerJobPendingNewXP[playerid] = xp;
	PlayerJobPendingPayout[playerid] = payout;
	PlayerJobPendingJobId[playerid] = jobId;
	PlayerJobPendingSession[playerid] = VRP_GetPlayerSessionToken(playerid);
	PlayerJobPendingCharacter[playerid] = VRP_GetCharacterID(playerid);
	PlayerJobPendingXPGained[playerid] = xpGained;
	PlayerJobPendingLeveled[playerid] = leveledUp;

	new query[384];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"CALL `vrp_complete_job_task`(%d, '%e', %d, %d, %d)",
		PlayerJobPendingCharacter[playerid], RegisteredJobs[jobId][jDefName], level, xp, payout);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnJobTaskSettled", "dddd",
		playerid, PlayerJobPendingSession[playerid], PlayerJobPendingCharacter[playerid], jobId);
	return true;
}

forward VRP_Internal_OnJobTaskSettled(playerid, sessionToken, characterId, jobId);
public VRP_Internal_OnJobTaskSettled(playerid, sessionToken, characterId, jobId)
{
	if (playerid < 0 || playerid >= MAX_PLAYERS || !PlayerJobTaskPending[playerid]
		|| PlayerJobPendingSession[playerid] != sessionToken
		|| PlayerJobPendingCharacter[playerid] != characterId
		|| PlayerJobPendingJobId[playerid] != jobId) return 0;

	new successValue;
	new bool:success = (mysql_errno(VRP_GetDatabase()) == 0 && cache_num_rows() > 0);
	if (success)
	{
		cache_get_value_name_int(0, "success", successValue);
		success = (successValue == 1);
	}

	// O resultado pertence ao character_id capturado, mesmo se a sessão do
	// jogador mudou enquanto a transação estava em andamento.
	if (VRP_IsCharacterLoaded(playerid) && VRP_GetCharacterID(playerid) == characterId)
	{
		if (success)
		{
			PlayerJobLevel[playerid][jobId] = PlayerJobPendingNewLevel[playerid];
			PlayerJobXP[playerid][jobId] = PlayerJobPendingNewXP[playerid];
			PlayerJobState[playerid][pJobDeliveriesCount]++;
			if (PlayerJobPendingPayout[playerid] > 0 && VRP_IsEconomyLoaded(playerid))
			{
				new refresh[160];
				mysql_format(VRP_GetDatabase(), refresh, sizeof(refresh),
					"SELECT `cash` FROM `vrp_characters` WHERE `id` = %d LIMIT 1", characterId);
				mysql_tquery(VRP_GetDatabase(), refresh, "VRP_Intern_OnJobPayCacheRefresh", "ddd",
					playerid, VRP_GetPlayerSessionToken(playerid), characterId);
			}
		}
		else if (PlayerJobState[playerid][pJobWorking])
		{
			// Mantém a última etapa para que o gamemode possa tentar concluir novamente.
			PlayerJobState[playerid][pJobStep] = PlayerJobState[playerid][pJobTotalSteps];
		}
	}
	PlayerJobTaskPending[playerid] = false;

	if (VRP_IsPlayerSessionValid(playerid, sessionToken))
	{
		if (success)
			CallLocalFunction("VRP_OnJobTaskCompleted", "ddddb", playerid, jobId,
				PlayerJobPendingPayout[playerid], PlayerJobPendingXPGained[playerid], PlayerJobPendingLeveled[playerid]);
		CallLocalFunction("VRP_OnJobTaskResult", "dddd", playerid, jobId, PlayerJobPendingPayout[playerid], success);
	}
	return success;
}

forward VRP_Intern_OnJobPayCacheRefresh(playerid, sessionToken, characterId);
public VRP_Intern_OnJobPayCacheRefresh(playerid, sessionToken, characterId)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken) || !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId || !VRP_IsEconomyLoaded(playerid)
		|| cache_num_rows() == 0) return 0;
	new cash;
	cache_get_value_name_int(0, "cash", cash);
	VRP_ApplyCashBalanceUpdate(playerid, cash, "Job Payout");
	return 1;
}

// Encerrar expediente
stock bool:VRP_EndJobShift(playerid)
{
	if (!VRP_IsPlayerJobsLoaded(playerid) || !PlayerJobState[playerid][pJobWorking] || PlayerJobTaskPending[playerid]) return false;

	new jobId = PlayerJobState[playerid][pJobID];
	new deliveries = PlayerJobState[playerid][pJobDeliveriesCount];

	PlayerJobState[playerid][pJobWorking] = false;
	PlayerJobState[playerid][pJobStep] = 0;
	PlayerJobState[playerid][pJobTotalSteps] = 0;
	PlayerJobState[playerid][pJobDeliveriesCount] = 0;

	CallLocalFunction("VRP_OnJobShiftEnded", "ddd", playerid, jobId, deliveries);
	return true;
}

// Concluir tarefa/entrega, calcular pagamento com bônus de nível e dar XP
stock bool:VRP_CompleteJobTask(playerid, customBonus = 0)
{
	if (!VRP_IsPlayerJobsLoaded(playerid) || !PlayerJobState[playerid][pJobWorking]
		|| PlayerJobTaskPending[playerid]) return false;

	new jobId = PlayerJobState[playerid][pJobID];
	if (jobId <= 0 || jobId >= VRP_MAX_JOBS || !RegisteredJobs[jobId][jDefExists]) return false;
	new level = VRP_GetPlayerJobLevel(playerid, jobId);
	new Float:multiplier = 1.0 + (float(level - 1) * 0.10);
	new payout = floatround(float(RegisteredJobs[jobId][jDefBasePay]) * multiplier) + customBonus;
	if (payout < 0 || payout > 2147483647) return false;

	new xpGained = RegisteredJobs[jobId][jDefXpPerTask];
	if (PlayerJobXP[playerid][jobId] > (2147483647 - xpGained)
		|| RegisteredJobs[jobId][jDefXpPerLevel] > (2147483647 / level)) return false;
	new nextXP = PlayerJobXP[playerid][jobId] + xpGained;
	new nextLevel = level;
	new bool:leveledUp = false;
	new reqXp = RegisteredJobs[jobId][jDefXpPerLevel] * level;
	if (nextXP >= reqXp)
	{
		nextXP -= reqXp;
		if (nextLevel >= 65535) return false;
		nextLevel++;
		leveledUp = true;
	}
	return VRP_Internal_SaveJobProgress(playerid, jobId, nextLevel, nextXP, payout, xpGained, leveledUp);
}

// Definir emprego atual (ex: na Agência de Empregos)
stock bool:VRP_SetPlayerJob(playerid, jobId)
{
	if (!VRP_IsPlayerJobsLoaded(playerid) || PlayerJobChangePending[playerid] || PlayerJobTaskPending[playerid]) return false;
	if (jobId < 0 || jobId >= VRP_MAX_JOBS) return false;
	if (jobId > 0 && !RegisteredJobs[jobId][jDefExists]) return false;

	if (PlayerJobState[playerid][pJobWorking])
	{
		VRP_EndJobShift(playerid);
	}

	new oldJob = PlayerJobState[playerid][pJobID];
	PlayerJobState[playerid][pJobID] = jobId;
	PlayerJobChangePending[playerid] = true;

	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"UPDATE `vrp_characters` SET `job_id` = %d WHERE `id` = %d",
		jobId, VRP_GetCharacterID(playerid)
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnPlayerJobChanged", "dddd",
		playerid, VRP_GetPlayerSessionToken(playerid), VRP_GetCharacterID(playerid), oldJob);
	return true;
}

forward VRP_Internal_OnPlayerJobChanged(playerid, sessionToken, characterId, oldJob);
public VRP_Internal_OnPlayerJobChanged(playerid, sessionToken, characterId, oldJob)
{
	new bool:success = (mysql_errno(VRP_GetDatabase()) == 0);
	if (VRP_IsPlayerSessionValid(playerid, sessionToken)
		&& VRP_IsCharacterLoaded(playerid) && VRP_GetCharacterID(playerid) == characterId)
	{
		PlayerJobChangePending[playerid] = false;
		new newJob = PlayerJobState[playerid][pJobID];
		if (!success) PlayerJobState[playerid][pJobID] = oldJob;
		else CallLocalFunction("VRP_OnPlayerJobChanged", "ddd", playerid, newJob, oldJob);
		CallLocalFunction("VRP_OnPlayerJobChangeResult", "dddd", playerid, newJob, oldJob, success);
	}
	return success;
}

// Iniciar expediente / turno de trabalho
stock bool:VRP_StartJobShift(playerid, totalSteps = 1)
{
	if (!VRP_IsPlayerJobsLoaded(playerid) || PlayerJobTaskPending[playerid]) return false;
	new jobId = PlayerJobState[playerid][pJobID];
	if (jobId <= 0 || jobId >= VRP_MAX_JOBS || !RegisteredJobs[jobId][jDefExists]
		|| PlayerJobState[playerid][pJobWorking]) return false;

	PlayerJobState[playerid][pJobWorking] = true;
	PlayerJobState[playerid][pJobStep] = 1;
	PlayerJobState[playerid][pJobTotalSteps] = (totalSteps < 1) ? 1 : totalSteps;
	PlayerJobState[playerid][pJobDeliveriesCount] = 0;

	CallLocalFunction("VRP_OnJobShiftStarted", "dd", playerid, jobId);
	CallLocalFunction("VRP_OnJobStepUpdated", "dddd", playerid, jobId, 1, PlayerJobState[playerid][pJobTotalSteps]);
	return true;
}

// Avançar etapa da rota (ex: carregou o caminhão -> vai para etapa 2: descarregar)
stock bool:VRP_AdvanceJobStep(playerid)
{
	if (!VRP_IsPlayerJobsLoaded(playerid) || !PlayerJobState[playerid][pJobWorking]
		|| PlayerJobTaskPending[playerid]) return false;

	new jobId = PlayerJobState[playerid][pJobID];
	PlayerJobState[playerid][pJobStep]++;

	if (PlayerJobState[playerid][pJobStep] > PlayerJobState[playerid][pJobTotalSteps])
	{
		// Só reinicia o ciclo quando a persistência da conclusão foi enfileirada.
		if (!VRP_CompleteJobTask(playerid))
		{
			PlayerJobState[playerid][pJobStep] = PlayerJobState[playerid][pJobTotalSteps];
			return false;
		}
		PlayerJobState[playerid][pJobStep] = 1;
	}

	CallLocalFunction("VRP_OnJobStepUpdated", "dddd", playerid, jobId, PlayerJobState[playerid][pJobStep], PlayerJobState[playerid][pJobTotalSteps]);
	return true;
}

hook VRP_OnCharacterLoaded(playerid, characterId)
{
	new query[160];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT `job_id` FROM `vrp_characters` WHERE `id` = %d LIMIT 1",
		characterId
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnJobLoaded", "ddd", playerid, VRP_GetPlayerSessionToken(playerid), characterId);

	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"SELECT `job_name`, `level`, `xp` FROM `vrp_character_jobs` WHERE `character_id` = %d",
		characterId
	);
	mysql_tquery(VRP_GetDatabase(), query, "VRP_Internal_OnJobStatsLoaded", "ddd", playerid, VRP_GetPlayerSessionToken(playerid), characterId);
	return 1;
}

forward VRP_Internal_OnJobLoaded(playerid, sessionToken, characterId);
public VRP_Internal_OnJobLoaded(playerid, sessionToken, characterId)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId) return 0;
	if (cache_num_rows() > 0)
		cache_get_value_name_int(0, "job_id", PlayerJobState[playerid][pJobID]);
	new jobId = PlayerJobState[playerid][pJobID];
	if (jobId < 0 || jobId >= VRP_MAX_JOBS
		|| (jobId > 0 && !RegisteredJobs[jobId][jDefExists]))
	{
		PlayerJobState[playerid][pJobID] = 0;
	}
	PlayerJobCoreLoaded[playerid] = true;
	VRP_Internal_CheckJobsLoaded(playerid, characterId);
	return 1;
}

forward VRP_Internal_OnJobStatsLoaded(playerid, sessionToken, characterId);
public VRP_Internal_OnJobStatsLoaded(playerid, sessionToken, characterId)
{
	if (!VRP_IsPlayerSessionValid(playerid, sessionToken)
		|| !VRP_IsCharacterLoaded(playerid)
		|| VRP_GetCharacterID(playerid) != characterId) return 0;

	for (new j = 0; j < VRP_MAX_JOBS; j++)
	{
		PlayerJobLevel[playerid][j] = 1;
		PlayerJobXP[playerid][j] = 0;
	}
	new rows = cache_num_rows();
	for (new i = 0; i < rows; i++)
	{
		new jName[32], lvl, xp;
		cache_get_value_name(i, "job_name", jName, sizeof(jName));
		cache_get_value_name_int(i, "level", lvl);
		cache_get_value_name_int(i, "xp", xp);

		new jobId = VRP_GetJobIdByName(jName);
		if (jobId > 0)
		{
			PlayerJobLevel[playerid][jobId] = lvl;
			PlayerJobXP[playerid][jobId] = xp;
		}
	}
	PlayerJobStatsLoaded[playerid] = true;
	VRP_Internal_CheckJobsLoaded(playerid, characterId);
	return 1;
}

static stock VRP_Internal_CheckJobsLoaded(playerid, characterId)
{
	if (PlayerJobCoreLoaded[playerid] && PlayerJobStatsLoaded[playerid])
	{
		CallLocalFunction("VRP_OnPlayerJobsLoaded", "dd", playerid, characterId);
	}
}

hook OnPlayerConnect(playerid)
{
	static const empty_job[E_VRP_PLAYER_JOB_STATE];
	PlayerJobState[playerid] = empty_job;
	PlayerJobCoreLoaded[playerid] = false;
	PlayerJobStatsLoaded[playerid] = false;
	PlayerJobChangePending[playerid] = false;
	// Não limpar PlayerJobTaskPending aqui: a rotina SQL pode ainda estar em
	// andamento para o mesmo slot após uma reconexão. O callback da operação
	// antiga libera o bloqueio quando receber a confirmação.

	for (new i = 0; i < VRP_MAX_JOBS; i++)
	{
		PlayerJobLevel[playerid][i] = 1;
		PlayerJobXP[playerid][i] = 0;
	}
	return 1;
}
