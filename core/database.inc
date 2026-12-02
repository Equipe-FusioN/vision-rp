#if defined _vrp_database_included
	#endinput
#endif
#define _vrp_database_included

#include <YSI_Coding\y_hooks>

static MySQL:g_DatabaseHandle = MYSQL_INVALID_HANDLE;

stock MySQL:VRP_GetDatabase()
{
	return g_DatabaseHandle;
}

hook OnGameModeInit()
{
	g_DatabaseHandle = mysql_connect_file(VRP_MYSQL_FILE);

	if (g_DatabaseHandle == MYSQL_INVALID_HANDLE || mysql_errno(g_DatabaseHandle) != 0)
	{
		printf("[VRP ERROR] Failed to connect to MySQL using file '%s' (Error: %d).", VRP_MYSQL_FILE, mysql_errno(g_DatabaseHandle));
	}
	else
	{
		printf("[VRP] MySQL connection established via '%s'.", VRP_MYSQL_FILE);
	}
	return 1;
}

hook OnGameModeExit()
{
	if (g_DatabaseHandle != MYSQL_INVALID_HANDLE)
	{
		mysql_close(g_DatabaseHandle);
		g_DatabaseHandle = MYSQL_INVALID_HANDLE;
		print("[VRP] MySQL connection closed.");
	}
	return 1;
}
