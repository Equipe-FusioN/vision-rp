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
	#if defined VRP_MYSQL_FILE
		g_DatabaseHandle = mysql_connect_file(VRP_MYSQL_FILE);
	#else
		g_DatabaseHandle = mysql_connect_file();
	#endif

	if (g_DatabaseHandle == MYSQL_INVALID_HANDLE || mysql_errno(g_DatabaseHandle) != 0)
	{
		printf("[VRP ERROR] Failed to connect to MySQL (Error: %d).", mysql_errno(g_DatabaseHandle));
	}
	else
	{
		print("[VRP] MySQL connection established successfully.");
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
