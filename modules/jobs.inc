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

static stock VRP_Internal_SaveJobProgress(playerid, jobId)
{
	new query[320];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"INSERT INTO `vrp_character_jobs` (`character_id`, `job_name`, `level`, `xp`) VALUES (%d, '%e', %d, %d) ON DUPLICATE KEY UPDATE `level` = %d, `xp` = %d",
		VRP_GetCharacterID(playerid), RegisteredJobs[jobId][jDefName], VRP_GetPlayerJobLevel(playerid, jobId), PlayerJobXP[playerid][jobId],
		VRP_GetPlayerJobLevel(playerid, jobId), PlayerJobXP[playerid][jobId]
	);
	mysql_tquery(VRP_GetDatabase(), query);
}

// Encerrar expediente
stock bool:VRP_EndJobShift(playerid)
{
	if (!VRP_IsPlayerJobsLoaded(playerid) || !PlayerJobState[playerid][pJobWorking]) return false;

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
	if (!VRP_IsPlayerJobsLoaded(playerid) || !PlayerJobState[playerid][pJobWorking]) return false;

	new jobId = PlayerJobState[playerid][pJobID];
	if (jobId <= 0 || jobId >= VRP_MAX_JOBS || !RegisteredJobs[jobId][jDefExists]) return false;
	new level = VRP_GetPlayerJobLevel(playerid, jobId);

	// Pagamento base + 10% por nível acima do 1 + bônus opcional
	new Float:multiplier = 1.0 + (float(level - 1) * 0.10);
	new payout = floatround(float(RegisteredJobs[jobId][jDefBasePay]) * multiplier) + customBonus;
	new xpGained = RegisteredJobs[jobId][jDefXpPerTask];

	PlayerJobState[playerid][pJobDeliveriesCount]++;
	PlayerJobXP[playerid][jobId] += xpGained;

	new bool:leveledUp = false;
	new reqXp = RegisteredJobs[jobId][jDefXpPerLevel] * level;
	if (PlayerJobXP[playerid][jobId] >= reqXp)
	{
		PlayerJobXP[playerid][jobId] -= reqXp;
		PlayerJobLevel[playerid][jobId] = level + 1;
		leveledUp = true;
	}

	if (payout > 0)
	{
		VRP_GiveCash(playerid, payout, "Job Payout");
	}

	VRP_Internal_SaveJobProgress(playerid, jobId);
	CallLocalFunction("VRP_OnJobTaskCompleted", "ddddb", playerid, jobId, payout, xpGained, leveledUp);
	return true;
}

// Definir emprego atual (ex: na Agência de Empregos)
stock bool:VRP_SetPlayerJob(playerid, jobId)
{
	if (!VRP_IsPlayerJobsLoaded(playerid) || PlayerJobChangePending[playerid]) return false;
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
	new bool:success = (cache_errno() == 0);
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
	if (!VRP_IsPlayerJobsLoaded(playerid)) return false;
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
	if (!VRP_IsPlayerJobsLoaded(playerid) || !PlayerJobState[playerid][pJobWorking]) return false;

	new jobId = PlayerJobState[playerid][pJobID];
	PlayerJobState[playerid][pJobStep]++;

	if (PlayerJobState[playerid][pJobStep] > PlayerJobState[playerid][pJobTotalSteps])
	{
		// Concluiu todas as etapas da tarefa/rota atual e reinicia o ciclo para a próxima entrega
		VRP_CompleteJobTask(playerid);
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

	for (new i = 0; i < VRP_MAX_JOBS; i++)
	{
		PlayerJobLevel[playerid][i] = 1;
		PlayerJobXP[playerid][i] = 0;
	}
	return 1;
}
