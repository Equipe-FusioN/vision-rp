#if defined _vrp_sampvoice_included
	#endinput
#endif
#define _vrp_sampvoice_included

#if !defined _sampvoice_included
	#tryinclude <sampvoice>
#endif

#if defined _sampvoice_included

#include <YSI_Coding\y_hooks>

#define VRP_MAX_RADIO_CHANNELS  (100)

static SV_LSTREAM:PlayerLocalStream[MAX_PLAYERS] = {SV_NULL, ...};
static SV_GSTREAM:RadioChannelStream[VRP_MAX_RADIO_CHANNELS] = {SV_NULL, ...};
static PlayerRadioFreq[MAX_PLAYERS] = {0, ...};

stock VRP_SetPlayerRadioFrequency(playerid, frequency)
{
	if (frequency < 0 || frequency >= VRP_MAX_RADIO_CHANNELS) return 0;

	// Remove da frequência anterior
	if (PlayerRadioFreq[playerid] > 0 && RadioChannelStream[PlayerRadioFreq[playerid]] != SV_NULL)
	{
		SvDetachListenerFromStream(RadioChannelStream[PlayerRadioFreq[playerid]], playerid);
	}

	PlayerRadioFreq[playerid] = frequency;

	if (frequency > 0)
	{
		if (RadioChannelStream[frequency] == SV_NULL)
		{
			RadioChannelStream[frequency] = SvCreateGStream(0xFF0000FF, "VRP_Radio");
		}
		SvAttachListenerToStream(RadioChannelStream[frequency], playerid);
	}
	return 1;
}

stock VRP_GetPlayerRadioFrequency(playerid)
{
	return PlayerRadioFreq[playerid];
}

public SV_VOID:OnPlayerActivationKeyPress(SV_UINT:playerid, SV_UINT:keyid)
{
	// Tecla B (0x42) para falar no rádio, Tecla N (0x4E) para falar por proximidade
	if (keyid == 0x42 && PlayerRadioFreq[playerid] > 0 && RadioChannelStream[PlayerRadioFreq[playerid]] != SV_NULL)
	{
		SvAttachSpeakerToStream(RadioChannelStream[PlayerRadioFreq[playerid]], playerid);
	}
	else if (keyid == 0x4E && PlayerLocalStream[playerid] != SV_NULL)
	{
		SvAttachSpeakerToStream(PlayerLocalStream[playerid], playerid);
	}
}

public SV_VOID:OnPlayerActivationKeyRelease(SV_UINT:playerid, SV_UINT:keyid)
{
	if (keyid == 0x42 && PlayerRadioFreq[playerid] > 0 && RadioChannelStream[PlayerRadioFreq[playerid]] != SV_NULL)
	{
		SvDetachSpeakerFromStream(RadioChannelStream[PlayerRadioFreq[playerid]], playerid);
	}
	else if (keyid == 0x4E && PlayerLocalStream[playerid] != SV_NULL)
	{
		SvDetachSpeakerFromStream(PlayerLocalStream[playerid], playerid);
	}
}

hook OnPlayerConnect(playerid)
{
	if (SvGetVersion(playerid) != SV_NULL)
	{
		PlayerLocalStream[playerid] = SvCreateDLStreamAtPlayer(20.0, SV_INFINITY, playerid, 0x00FF00FF, "Local");
		if (PlayerLocalStream[playerid] != SV_NULL)
		{
			SvAddKey(playerid, 0x4E); // Tecla N (Proximidade)
			SvAddKey(playerid, 0x42); // Tecla B (Rádio)
		}
	}
	PlayerRadioFreq[playerid] = 0;
	return 1;
}

hook OnPlayerDisconnect(playerid, reason)
{
	if (PlayerRadioFreq[playerid] > 0)
	{
		VRP_SetPlayerRadioFrequency(playerid, 0);
	}
	if (PlayerLocalStream[playerid] != SV_NULL)
	{
		SvDeleteStream(PlayerLocalStream[playerid]);
		PlayerLocalStream[playerid] = SV_NULL;
	}
	return 1;
}

#else
	#warning [VRP] VRP_USE_SAMPVOICE is defined, but <sampvoice> include was not found!
#endif
