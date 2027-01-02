// An HLTV proxy made of a UDP socket. Unlike a bot it is a real client for the engine: its commands go through the hooks
// of AMX Mod X, and it receives messages. Only what the tests need: nothing is sent reliably, the signon data is not read.
//
// The protocol is taken from ReHLDS: net_chan.cpp, COM_Munge2() in common.cpp, SV_ConnectClient(), SV_Spawn_f() and
// SV_CheckMapDifferences()

#include <amxmodx>
#include <sockets>

new const MUNGE_TABLE[] = { 0x05, 0x61, 0x7A, 0xED, 0x1B, 0xCA, 0x0D, 0x9B, 0x4A, 0xF1, 0x64, 0xC7, 0xB5, 0x8E, 0xDF, 0xA0 };

const CLC_NOP = 1;
const CLC_STRINGCMD = 3;
const PACKET_HEADER = 8;
const PACKET_RELIABLE = 1 << 31;
const PACKET_FRAGMENT = 1 << 30;

// The first map of a server has this number
const MAP_NUMBER = 1;

new g_iSocket = -1;
new g_iSequence = 1;
new g_iAcknowledged;
new g_iReliable;
new g_iPacket[4096];
new g_iPacketLength;

// The answers come in the next frames: call HltvFrame() in all of them
bool:HltvConnect()
{
	new iError;
	g_iSocket = socket_open("127.0.0.1", get_cvar_num("port"), SOCKET_UDP, iError, SOCK_NON_BLOCKING);
	HltvSendText("getchallenge^n");
	return g_iSocket > 0;
}

// Reads what has come. Calls OnHltvPacket() for every packet, its text can be looked for with HltvPacketHas()
HltvFrame()
{
	new iFirst, bool:bAnswer;

	while (g_iSocket > 0 && socket_is_readable(g_iSocket, 0))
	{
		arrayset(g_iPacket, 0, sizeof(g_iPacket));
		g_iPacketLength = socket_recv(g_iSocket, g_iPacket, sizeof(g_iPacket));

		if (g_iPacketLength < PACKET_HEADER)
		{
			break;
		}

		for (new i = 0; i < g_iPacketLength; i++)
		{
			g_iPacket[i] &= 0xFF;
		}

		iFirst = GetInt(g_iPacket, 0);

		if (iFirst == -1)
		{
			HltvAnswer();
			continue;
		}

		if (iFirst & PACKET_RELIABLE)
		{
			g_iReliable ^= PACKET_RELIABLE;
		}

		g_iAcknowledged = (iFirst & ~(PACKET_RELIABLE | PACKET_FRAGMENT)) | g_iReliable;
		Munge(g_iPacket[PACKET_HEADER], g_iPacketLength - PACKET_HEADER, iFirst & 0xFF, false);
		OnHltvPacket(bool:(iFirst & PACKET_FRAGMENT));
		bAnswer = true;
	}

	if (bAnswer)
	{
		HltvCommand("");
	}
}

bool:HltvPacketHas(const szText[])
{
	for (new i = PACKET_HEADER, j; i < g_iPacketLength; i++)
	{
		for (j = 0; szText[j] && i + j < g_iPacketLength && g_iPacket[i + j] == szText[j] & 0xFF; j++) {}

		if (!szText[j])
		{
			return true;
		}
	}

	return false;
}

// What the player types in the console, or presses. Empty: only tells the server which packets have come
HltvCommand(const szCommand[])
{
	new iData[128];
	new iLength = PACKET_HEADER;

	if (szCommand[0])
	{
		iData[iLength++] = CLC_STRINGCMD;
		iLength += copy(iData[iLength], 100, szCommand) + 1;
	}

	while (iLength < 16 || iLength % 4)
	{
		iData[iLength++] = CLC_NOP;
	}

	SetInt(iData, 0, g_iSequence);
	SetInt(iData, 4, g_iAcknowledged);
	Munge(iData[PACKET_HEADER], iLength - PACKET_HEADER, g_iSequence & 0xFF, true);
	g_iSequence++;
	socket_send2(g_iSocket, iData, iLength);
}

HltvAnswer()
{
	if (g_iPacket[4] == 'A')
	{
		// A00000000 challenge protocol
		new szNumber[16], szChallenge[16], szText[256];
		parse(g_iPacket[4], szNumber, charsmax(szNumber), szChallenge, charsmax(szChallenge));
		formatex(szText, charsmax(szText), "connect 48 %s ^"\prot\2\unique\-1\raw\0123456789abcdef0123456789abcdef^" ^"\name\HLTV Test\*hltv\1\rate\20000\cl_updaterate\100\model\gordon^"^n", szChallenge);
		HltvSendText(szText);
	}
	else if (g_iPacket[4] == 'B')
	{
		// Every 5 seconds the server drops the clients with a wrong checksum of the map, and the reason it gives is
		// "Reliable channel overflowed". It decodes the checksum first, so a plain 0 is a wrong one. Only a 0 after the
		// decoding means that the client did not tell its checksum
		new iChecksum[4];
		Munge(iChecksum, sizeof(iChecksum), (-1 - MAP_NUMBER) & 0xFF, true);

		HltvCommand("new");
		HltvCommand(fmt("spawn %d %d", MAP_NUMBER, GetInt(iChecksum, 0)));
	}
}

HltvSendText(const szText[])
{
	new iData[300] = { 0xFF, 0xFF, 0xFF, 0xFF, 0, ... };
	socket_send2(g_iSocket, iData, copy(iData[4], charsmax(iData) - 4, szText) + 4);
}

Munge(iData[], const iLength, const iSequence, const bool:bPack)
{
	for (new i = 0, iValue, iMask; i < iLength / 4; i++)
	{
		iValue = GetInt(iData, i * 4);
		iMask = 0;

		for (new j = 0; j < 4; j++)
		{
			iMask |= ((0xA5 | (j << j) | j | MUNGE_TABLE[(i + j) & 15]) & 0xFF) << (8 * j);
		}

		if (bPack)
		{
			iValue = SwapBytes(iValue ^ ~iSequence) ^ iMask ^ iSequence;
		}
		else
		{
			iValue = SwapBytes(iValue ^ iSequence ^ iMask) ^ ~iSequence;
		}

		SetInt(iData, i * 4, iValue);
	}
}

GetInt(const iData[], const iStart)
{
	return iData[iStart] | iData[iStart + 1] << 8 | iData[iStart + 2] << 16 | iData[iStart + 3] << 24;
}

SetInt(iData[], const iStart, const iValue)
{
	for (new i = 0; i < 4; i++)
	{
		iData[iStart + i] = iValue >>> (8 * i) & 0xFF;
	}
}

SwapBytes(const iValue)
{
	return iValue << 24 | (iValue & 0xFF00) << 8 | (iValue >>> 8 & 0xFF00) | iValue >>> 24;
}
