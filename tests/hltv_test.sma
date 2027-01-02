// Real key presses in the menus, and messages that an HLTV proxy does not get. The results go to the file of a_main_test.sma
#include <amxmodx>
#include <fakemeta>
#include <slot32>
#include "../../../../tests/hltv_client.inc"

#pragma semicolon 1

new const RESULTS[] = "test_results.txt";

enum KeyTest
{
	KeyTest_Name[80],
	KeyTest_Pressed[16],    // Commands of the client, in this order
	KeyTest_Received[16]    // The first call of a handler: its letter and the key
};

new const KEY_TESTS[][KeyTest] =
{
	{ "1 is the first item, 2 of a disabled item does nothing", "2 1", "K0" },
	{ "8 is Back", "8", "K7" },
	{ "9 is More", "9", "K8" },
	{ "10 is the item 0", "10", "K9" },
	{ "8 does nothing on the first page", "8 9", "K8" },
	{ "10 does nothing without the item 0", "10 1", "K0" },
	{ "a menu whose name contains another one calls the handler of the other", "1", "V0" },
	{ "a menu with another name is not mixed up", "1", "K0" }
};

new g_iPlayer;
new g_iTest;
new bool:g_bShow;
new g_iQuietFrames;
new bool:g_bPrinted;
new bool:g_bConfirmed;
new bool:g_bChat, bool:g_bColor, bool:g_bConsole;
new bool:g_bWrongChat, bool:g_bWrongConsole;

public plugin_init()
{
	register_plugin("Slot32 HLTV Test", "1.0.0", "belomaxorka");
	s32_menu_register("Slot32 Keys", "OnKeys");
	// The documentation forbids such names, this shows why
	s32_menu_register("VoteMap", "OnVote");
	s32_menu_register("VoteMap Confirm", "OnConfirm");

	register_forward(FM_StartFrame, "OnFrame");
	set_task(1.0, "Connect");
	set_task(12.0, "Finish");
}

public Connect()
{
	HltvConnect();
}

public client_putinserver(id)
{
	if (!g_iPlayer && !is_user_bot(id))
	{
		Check(bool:is_user_hltv(id), "hltv: the test client is an HLTV proxy and not a bot");
		g_iPlayer = id;
		g_bShow = true;
	}
}

public OnFrame()
{
	HltvFrame();

	if (g_bShow)
	{
		g_bShow = false;
		ShowTest();
	}

	// The text in the signon data, which comes in pieces, could not be found
	if (g_iTest == sizeof(KEY_TESTS) && !g_bPrinted && ++g_iQuietFrames > 20)
	{
		g_bPrinted = true;
		PrintAll();
	}
}

ShowTest()
{
	new szCommands[16], szKey[4];

	s32_menu_start(g_iPlayer, "Plugin", "Keys");

	if (1 <= g_iTest <= 4)
	{
		s32_menu_pages(g_iTest == 4 ? 0 : 1, 3);
	}

	s32_menu_item("1");
	s32_menu_item("2", .iState = S32_ITEM_DISABLED);
	s32_menu_show(g_iTest == 6 ? "VoteMap Confirm" : "Slot32 Keys", g_iTest == 5 ? "" : "EXIT");

	copy(szCommands, charsmax(szCommands), KEY_TESTS[g_iTest][KeyTest_Pressed]);

	while (szCommands[0])
	{
		argbreak(szCommands, szKey, charsmax(szKey), szCommands, charsmax(szCommands));
		HltvCommand(fmt("menuselect %s", szKey));
	}
}

public OnKeys(const id, const iKey)
{
	return Received('K', iKey);
}

public OnVote(const id, const iKey)
{
	return Received('V', iKey);
}

public OnConfirm(const id, const iKey)
{
	g_bConfirmed = true;
	return Received('C', iKey);
}

Received(const iHandler, const iKey)
{
	if (g_iTest < sizeof(KEY_TESTS))
	{
		new szReceived[16];
		formatex(szReceived, charsmax(szReceived), "%c%d", iHandler, iKey);
		Check(bool:equal(szReceived, KEY_TESTS[g_iTest][KeyTest_Received]), "key: %s (%s)", KEY_TESTS[g_iTest][KeyTest_Name], szReceived);
		g_bShow = ++g_iTest < sizeof(KEY_TESTS);
	}

	return PLUGIN_HANDLED;
}

// The client reads the messages in the same order, so after the last ones it is clear that the first ones were not sent
PrintAll()
{
	new szTime[16];
	s32_print(0, "Chat for everyone");
	s32_print(g_iPlayer, "Chat for everyone");

	// The other plugins must not notice this message
	get_localinfo(S32_AD_LOCALINFO, szTime, charsmax(szTime));
	set_localinfo(S32_AD_LOCALINFO, "");
	s32_ad_task();
	set_localinfo(S32_AD_LOCALINFO, szTime);

	client_print_color(g_iPlayer, print_team_default, "^3Color test");
	client_print(g_iPlayer, print_chat, "Chat test");
	client_print(g_iPlayer, print_console, "Console test");
}

OnHltvPacket(const bool:bFragment)
{
	if (bFragment)
	{
		g_iQuietFrames = 0;
	}

	g_bWrongChat |= HltvPacketHas("Chat for everyone");
	g_bWrongConsole |= HltvPacketHas(S32_AD_TEXT);
	g_bColor |= HltvPacketHas("Color test");
	g_bChat |= HltvPacketHas("Chat test");
	g_bConsole |= HltvPacketHas("Console test");
}

public Finish()
{
	Check(g_iTest == sizeof(KEY_TESTS), "key: all menus were answered (%d of %d)", g_iTest, sizeof(KEY_TESTS));
	Check(!g_bConfirmed, "key: the second handler never runs");
	// The client has been here for 11 seconds, longer than the 5 seconds between the checks of its map
	Check(g_iPlayer && is_user_hltv(g_iPlayer), "hltv: the server has not dropped the test client");
	Check(g_bChat && g_bColor && g_bConsole, "hltv: the test client receives chat and console messages (%d %d %d)", g_bChat, g_bColor, g_bConsole);
	Check(!g_bWrongChat, "hltv: s32_print() sends nothing");
	Check(!g_bWrongConsole, "hltv: no link in the console");
}

Check(const bool:bPassed, const szName[], any:...)
{
	new szText[192];
	vformat(szText, charsmax(szText), szName, 3);
	write_file(RESULTS, fmt("%s %s", bPassed ? "PASS" : "FAIL", szText));
}
// Trial line
