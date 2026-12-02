#if defined _vrp_logs_included
	#endinput
#endif
#define _vrp_logs_included

#include <a_http>

forward VRP_OnLogCreated(const category[], const message[]);

stock VRP_Log(const category[], const message[], const webhookUrl[] = "")
{
	new query[512];
	mysql_format(VRP_GetDatabase(), query, sizeof(query),
		"INSERT INTO `vrp_logs` (`category`, `message`) VALUES ('%e', '%e')",
		category, message
	);
	mysql_tquery(VRP_GetDatabase(), query);

	if (webhookUrl[0] != '\0')
	{
		new payload[512];
		format(payload, sizeof(payload), "{\"content\":\"**[VRP - %s]** %s\"}", category, message);
		HTTP(0, HTTP_POST, webhookUrl, payload, "VRP_OnWebhookResponse");
	}

	CallLocalFunction("VRP_OnLogCreated", "ss", category, message);
	return 1;
}

forward VRP_OnWebhookResponse(index, response_code, data[]);
public VRP_OnWebhookResponse(index, response_code, data[])
{
	if (response_code != 200 && response_code != 204)
	{
		printf("[VRP WARN] Discord Webhook returned HTTP %d.", response_code);
	}
	return 1;
}
