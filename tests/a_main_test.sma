// Checks the functions of slot32.inc. Loaded first: the ad plugins read the settings file that is written here
#define S32_AD_MINUTE 2.0

#include <amxmodx>
#include <fakemeta>
#include <slot32>

#pragma semicolon 1

new const RESULTS[] = "test_results.txt";
new const AD_LOG[] = "ad_test.txt";
// Alone, because the letters after it could be taken for a part of the last number
new const NOTEPAD_MARK[] = "^xEF^xBB^xBF";

new g_szSettings[PLATFORM_MAX_PATH];

public plugin_init()
{
	register_plugin("Slot32 Include Test", "1.0.0", "belomaxorka");
	delete_file(RESULTS);
	delete_file(AD_LOG);

	get_localinfo("amxx_configsdir", g_szSettings, charsmax(g_szSettings));
	add(g_szSettings, charsmax(g_szSettings), "/slot32.ini");

	TestSettings();
	TestNoTag();
	TestTag();
	s32_menu_register("Slot32 Test", "OnMenu");
	remove_task();
	Check(bool:task_exists(S32_AD_TASK), "remove_task() of a plugin does not stop the ad");
	remove_task(S32_AD_TASK);

	set_task(1.0, "TestPrint");
	set_task(9.0, "PauseFirstAd");
	set_task(15.0, "PauseSecondAd");
	set_task(22.0, "TestAd");
}

TestSettings()
{
	Check(!file_exists(g_szSettings), "there is no settings file on a new server");
	s32_read_settings();
	Check(bool:file_exists(g_szSettings), "the settings file is created");
	Check(g_bS32Ad && g_flS32AdInterval == 5.0 * S32_AD_MINUTE, "default: on, every 5 minutes");

	ResetSettings();
	s32_read_settings();
	Check(g_bS32Ad && g_flS32AdInterval == 5.0 * S32_AD_MINUTE, "the created file has the same defaults");

	ReadSettings("console_ad = 0");
	Check(!g_bS32Ad, "the ad can be turned off");
	Check(g_flS32AdInterval == 5.0 * S32_AD_MINUTE, "a missing setting keeps its default");

	ReadSettings("; console_ad=0^nunknown = 7^nconsole_ad=1^nconsole_ad_interval=2.5");
	Check(g_bS32Ad && g_flS32AdInterval == 2.5 * S32_AD_MINUTE, "comments, unknown settings and missing spaces are fine");

	ReadSettings("console_ad_interval = 0");
	Check(g_flS32AdInterval == S32_AD_MINUTE, "the interval is at least a minute");

	ReadSettings(fmt("%sconsole_ad = 0^nconsole_ad_interval = 3", NOTEPAD_MARK));
	Check(!g_bS32Ad && g_flS32AdInterval == 3.0 * S32_AD_MINUTE, "a setting on the first line after the mark of Notepad is read");

	ReadSettings(fmt("%s; console_ad = 0^nconsole_ad_interval = 3", NOTEPAD_MARK));
	Check(g_bS32Ad && g_flS32AdInterval == 3.0 * S32_AD_MINUTE, "a comment after the mark of Notepad stays a comment");

	ReadSettings(fmt("%schat_tag = Мой сервер", NOTEPAD_MARK));
	Check(IsTag("Мой сервер"), "the shared tag after the mark of Notepad is read");

	// The buffer of the line has 127 letters: the setting stands right behind them
	new szLong[256] = ";";

	while (strlen(szLong) < 127)
	{
		add(szLong, charsmax(szLong), "-");
	}

	add(szLong, charsmax(szLong), "console_ad = 0^nconsole_ad_interval = 3");
	ReadSettings(szLong);
	Check(g_bS32Ad && g_flS32AdInterval == 3.0 * S32_AD_MINUTE, "the rest of a long line is not read as a setting, the next line is");

	// The other plugins read this file, one of them is built with version 1.0.0
	ReadSettings("console_ad_interval = 1^nchat_tag = My Server");

	new szLine[64];
	read_file(g_szSettings, 0, szLine, charsmax(szLine));
	Check(bool:equal(szLine, "console_ad_interval = 1"), "a file of the server owner is not overwritten");
}

TestNoTag()
{
	new iCvars = get_plugins_cvarsnum();
	s32_init();
	Check(get_plugins_cvarsnum() == iCvars && IsOwnTag(""), "without parameters no tag cvar is created");
	Check(bool:task_exists(S32_AD_TASK), "without parameters the ad is started");
	remove_task(S32_AD_TASK);
}

TestTag()
{
	new szTag[32];
	s32_init("s32test_tag", "Default Tag");
	get_cvar_string("s32test_tag", szTag, charsmax(szTag));
	Check(equal(szTag, "Default Tag") && IsOwnTag("Default Tag"), "the tag cvar has the default value");

	set_cvar_string("s32test_tag", "Other");
	Check(IsOwnTag("Other"), "a new value of the tag is used at once");
	Check(IsTag("My Server"), "the shared tag is used instead of the tag of the plugin");

	ReadSettings("console_ad_interval = 1^nchat_tag =");
	Check(IsTag("Other"), "an empty shared tag leaves the tag of the plugin");

	ReadSettings("console_ad_interval = 1");
	Check(IsTag("Other"), "a file without the shared tag leaves the tag of the plugin");

	ReadSettings("chat_tag = Мой сервер = 1");
	Check(IsTag("Мой сервер = 1"), "the shared tag may have other letters and the sign =");

	ReadSettings("chat_tag = 1234567890123456789012345678901234567890");
	Check(IsTag("1234567890123456789012345678901"), "a long shared tag is cut");

	TestLongTag("Сервер у Михалыча", "Сервер у Михалыч", "32 bytes");
	TestLongTag("1 Сервер Михалыча", "1 Сервер Михалыча", "31 bytes");
	TestLongTag("Сервер Михалыча 24/7, заходите все, кто хочет играть", "Сервер Михалыча 2", "90 bytes");
	TestLongTag("服务器服务器服务器服务器", "服务器服务器服务器服", "letters of three bytes");
	TestLongTag("1234567890123456789012345678901234567890", "1234567890123456789012345678901", "40 bytes without other letters");

	set_cvar_string("s32test_tag", "");
	ReadSettings("console_ad_interval = 1^nchat_tag = My Server");
	Check(IsTag("My Server"), "the shared tag is used when the plugin has none");
}

// A letter must not be cut in the middle, whichever setting the tag comes from
TestLongTag(const szTag[], const szExpected[], const szName[])
{
	ReadSettings("console_ad_interval = 1");
	set_cvar_string("s32test_tag", szTag);
	Check(IsTag(szExpected), "the tag of the plugin: %s", szName);

	ReadSettings(fmt("chat_tag = %s", szTag));
	Check(IsTag(szExpected), "the shared tag: %s", szName);
}

// The tag from the cvar of the plugin, as if there were no shared one
bool:IsOwnTag(const szExpected[])
{
	new szShared[32];
	copy(szShared, charsmax(szShared), g_szS32SharedTag);
	g_szS32SharedTag[0] = EOS;
	new bool:bSame = IsTag(szExpected);
	copy(g_szS32SharedTag, charsmax(g_szS32SharedTag), szShared);
	return bSame;
}

bool:IsTag(const szExpected[])
{
	new szTag[32];
	s32_get_tag(szTag, charsmax(szTag));
	return bool:equal(szTag, szExpected);
}

// Bots do not get messages, so this only shows that nothing breaks. The look is checked in the game
public TestPrint()
{
	new szReject[128];
	new id = engfunc(EngFunc_CreateFakeClient, "Bot");
	dllfunc(DLLFunc_ClientConnect, id, "Bot", "127.0.0.1", szReject);
	dllfunc(DLLFunc_ClientPutInServer, id);

	s32_print(0, "To everyone: %d%%", 100);
	s32_print(id, "To one player");
	s32_print(MAX_PLAYERS, "To an empty slot");
	g_szS32SharedTag[0] = EOS;
	s32_print(0, "Without a tag");
	Check(bool:is_user_connected(id), "printing to everyone, a bot and an empty slot");

	TestAccess(id);
	TestMenu(id);
}

TestAccess(const id)
{
	remove_user_flags(id);
	set_user_flags(id, read_flags("bt"));

	Check(s32_has_access(id, ""), "no flags in the cvar: access for everyone");
	Check(s32_has_access(id, "0"), "0 in the cvar: access for everyone");
	Check(s32_has_access(id, "t"), "the player has the flag");
	Check(s32_has_access(id, "mt"), "one of several flags is enough");
	Check(!s32_has_access(id, "m"), "the player has other flags");

	remove_user_flags(id);
	Check(!s32_has_access(id, "t"), "a lost flag is noticed at once");
	Check(s32_has_access(id, ""), "a player without flags has access when the cvar is empty");
}

TestMenu(const id)
{
	s32_menu_start(id, "Plugin", "You have %s points", s32_menu_accent("%d", 44));
	s32_menu_column("Price");
	s32_menu_info("Ends in %s days", s32_menu_box("%d", 23));
	s32_menu_item("First", "value");
	s32_menu_item(fmt("Second %s", s32_menu_note("8000$")), .szRight = "5");
	s32_menu_item(fmt("Take %s now", s32_menu_accent("16000$")));
	s32_menu_show("Slot32 Test");
	CheckMenu("\r[\yPlugin\r]\w You have \r44\w points\y\RPrice^n\wEnds in \r[\y23\r]\w days^n^n\r1.\w First: \yvalue^n\r2.\w Second \r(\y8000$\r)\w\y\R5^n\r3.\w Take \y16000$\w now^n^n\r0.\w Exit",
		"accents, brackets, a line under the title and the right column");

	s32_menu_start(id, "Plugin", "States");
	s32_menu_item("Chosen", .iState = S32_ITEM_CHOSEN);
	s32_menu_item("Off", "30%", S32_ITEM_DISABLED, "5");
	s32_menu_item(fmt("Wait %s %s %s", s32_menu_accent("50%%"), s32_menu_note("note"), s32_menu_box("160")), .iState = S32_ITEM_DISABLED);
	s32_menu_gap();
	s32_menu_item("Danger", .iState = S32_ITEM_DANGER);
	s32_menu_show("Slot32 Test", "");
	CheckMenu("\r[\yPlugin\r]\w States^n^n\r1.\y Chosen^n\d2.\d Off: 30%\d\R5^n\d3.\d Wait \d50%\d (note) \r[\y160\r]\d^n^n\r4.\r Danger", "chosen, disabled, dangerous, a separate group and no zero");

	new iMenu, iKeys;
	get_user_menu(id, iMenu, iKeys);
	Check(iMenu == register_menuid("Slot32 Test") && iKeys == (MENU_KEY_1 | MENU_KEY_4), "menu: the player has it, the keys of disabled items and of a missing zero do not work");

	set_user_info(id, "lang", "ru");
	s32_menu_start(id, "Plugin", "%l", "YES");
	s32_menu_item(fmt("%l", "NO"));
	s32_menu_show("Slot32 Test", "BACK");
	CheckMenu("\r[\yPlugin\r]\w Да^n^n\r1.\w Нет^n^n\r0.\w Назад", "Back and the language of the player");

	TestPages(id);
	TestMarks();

	s32_menu_start(id, "Plugin", "Many");

	for (new i = 1; i <= 12; i++)
	{
		s32_menu_item("Item with a very long text that does not fit into the menu of the client");
	}

	s32_menu_show("Slot32 Test");
	get_user_menu(id, iMenu, iKeys);
	Check(iKeys == 1023 && strlen(g_szS32Menu) == charsmax(g_szS32Menu), "menu: too many items and too much text do no harm");
}

TestPages(const id)
{
	new iMenu, iKeys;
	set_user_info(id, "lang", "en");

	s32_menu_start(id, "Plugin", "Pages");
	s32_menu_pages(0, 2);

	for (new i = 1; i <= 9; i++)
	{
		s32_menu_item(fmt("%d", i));
	}

	s32_menu_show("Slot32 Test");
	CheckMenu("\r[\yPlugin\r]\w Pages\R1/2^n^n\r1.\w 1^n\r2.\w 2^n\r3.\w 3^n\r4.\w 4^n\r5.\w 5^n\r6.\w 6^n\r7.\w 7^n^n\d8. Back^n\r9.\w More^n\r0.\w Exit", "the first page has seven items");
	get_user_menu(id, iMenu, iKeys);
	Check(iKeys == 1023 & ~MENU_KEY_8, "menu: there is no way back from the first page");

	s32_menu_start(id, "Plugin", "Pages");
	s32_menu_pages(1, 2);
	s32_menu_item("8");
	s32_menu_show("Slot32 Test", "BACK");
	CheckMenu("\r[\yPlugin\r]\w Pages\R2/2^n^n\r1.\w 8^n^n\r8.\w Back^n\d9. More^n\r0.\w Back", "the last page keeps the numbers 8 and 9");
	get_user_menu(id, iMenu, iKeys);
	Check(iKeys == (MENU_KEY_1 | MENU_KEY_8 | MENU_KEY_0), "menu: keys without an item do not work on the last page");

	s32_menu_start(id, "Plugin", "Pages");
	s32_menu_pages(0, 1);
	s32_menu_item("1");
	s32_menu_show("Slot32 Test");
	CheckMenu("\r[\yPlugin\r]\w Pages^n^n\r1.\w 1^n^n\r0.\w Exit", "one page looks like a menu without pages");
}

TestMarks()
{
	new const LONG[] = "1234567890123456789012345678901234567890123456789012345678901234567890";
	new szText[64];
	formatex(szText, charsmax(szText), "%.61s", LONG);

	Check(bool:equal(s32_menu_accent(LONG), fmt("%s%s%s", S32_MARK_ACCENT, szText, S32_MARK_ACCENT_END)), "menu: a marked text has up to 61 bytes and both marks");
}

CheckMenu(const szExpected[], const szName[])
{
	// equal() compares cells, and the same letter may have another sign in a string of the compiler
	new szMenu[512], szCopy[512];
	formatex(szMenu, charsmax(szMenu), "%s", g_szS32Menu);
	formatex(szCopy, charsmax(szCopy), "%s", szExpected);
	new bool:bSame = bool:equal(szMenu, szCopy);
	Check(bSame, "menu: %s", szName);

	if (!bSame)
	{
		write_file(RESULTS, szMenu);
	}
}

public OnMenu(const id, const iKey)
{
	return PLUGIN_HANDLED;
}

public PauseFirstAd()
{
	pause("ac", "ad_a.amxx");
}

public PauseSecondAd()
{
	pause("ac", "ad_b.amxx");
}

public TestAd()
{
	new szLine[32], szPlugin[4], szTime[16];
	new iFirst, iSecond, iOld;
	new bool:bOrder = true, bool:bSingle = true;
	new Float:flTime, Float:flLast = -100.0;

	for (new iLine = 0; read_file(AD_LOG, iLine, szLine, charsmax(szLine)); iLine++)
	{
		if (parse(szLine, szPlugin, charsmax(szPlugin), szTime, charsmax(szTime)) < 2)
		{
			continue;
		}

		flTime = str_to_float(szTime);

		if (flTime - flLast < 1.5)
		{
			bSingle = false;
		}

		flLast = flTime;

		if (szPlugin[0] == 'a')
		{
			iFirst++;
			bOrder = bOrder && !iSecond && !iOld;
		}
		else if (szPlugin[0] == 'b')
		{
			iSecond++;
			bOrder = bOrder && !iOld;
		}
		else
		{
			iOld++;
		}
	}

	Check(bSingle, "three plugins print one message in each interval");
	Check(iFirst >= 3 && iSecond >= 2 && bOrder, "the second plugin goes on when the first one is paused (%d and %d)", iFirst, iSecond);
	Check(iOld >= 2, "a plugin with version 1.0.0 reads the same file and goes on after them (%d)", iOld);

	Write("DONE");
	server_cmd("quit");
}

ReadSettings(const szText[])
{
	delete_file(g_szSettings);
	write_file(g_szSettings, szText);
	ResetSettings();
	s32_read_settings();
}

ResetSettings()
{
	g_bS32SettingsRead = false;
	g_bS32Ad = true;
	g_flS32AdInterval = 0.0;
	g_szS32SharedTag[0] = EOS;
}

Check(const bool:bPassed, const szName[], any:...)
{
	new szText[192];
	vformat(szText, charsmax(szText), szName, 3);
	Write("%s %s", bPassed ? "PASS" : "FAIL", szText);
}

Write(const szFormat[], any:...)
{
	new szText[256];
	vformat(szText, charsmax(szText), szFormat, 2);
	write_file(RESULTS, szText);
}
