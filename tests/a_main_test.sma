// Checks the functions of slot32.inc. Loaded first: the ad plugins read the settings file that is written here
#define S32_AD_MINUTE 2.0

#include <amxmodx>
#include <fakemeta>
#include <slot32>

#pragma semicolon 1

new const RESULTS[] = "test_results.txt";
new const AD_LOG[] = "ad_test.txt";

new g_szSettings[PLATFORM_MAX_PATH];

public plugin_init()
{
	register_plugin("Slot32 Include Test", "1.0.0", "belomaxorka");
	delete_file(RESULTS);
	delete_file(AD_LOG);

	get_localinfo("amxx_configsdir", g_szSettings, charsmax(g_szSettings));
	add(g_szSettings, charsmax(g_szSettings), "/slot32.ini");

	TestSettings();
	TestTag();
	remove_task();
	Check(bool:task_exists(S32_AD_TASK), "remove_task() of a plugin does not stop the ad");
	remove_task(S32_AD_TASK);

	set_task(1.0, "TestPrint");
	set_task(9.0, "PauseFirstAd");
	set_task(18.0, "TestAd");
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

	ReadSettings("console_ad_interval = 1");

	new szLine[64];
	read_file(g_szSettings, 0, szLine, charsmax(szLine));
	Check(bool:equal(szLine, "console_ad_interval = 1"), "a file of the server owner is not overwritten");
}

TestTag()
{
	new szTag[32];
	s32_init("s32test_tag", "Default Tag");
	get_cvar_string("s32test_tag", szTag, charsmax(szTag));
	Check(equal(szTag, "Default Tag") && equal(g_szS32Tag, "Default Tag"), "the tag cvar has the default value");

	set_cvar_string("s32test_tag", "Other");
	Check(bool:equal(g_szS32Tag, "Other"), "a new value of the tag is used at once");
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
	set_cvar_string("s32test_tag", "");
	s32_print(0, "Without a tag");
	Check(bool:is_user_connected(id), "printing to everyone, a bot and an empty slot");
}

public PauseFirstAd()
{
	pause("ac", "ad_a.amxx");
}

public TestAd()
{
	new szLine[32], szPlugin[4], szTime[16];
	new iFirst, iSecond;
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
			bOrder = bOrder && !iSecond;
		}
		else
		{
			iSecond++;
		}
	}

	Check(bSingle, "two plugins print one message in each interval");
	Check(iFirst >= 3 && iSecond >= 3 && bOrder, "the second plugin goes on when the first one is paused (%d and %d)", iFirst, iSecond);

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
