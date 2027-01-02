// The official dictionary of a plugin and the own one of the server owner. The results go to the file of a_main_test.sma.
// Every step is a start of the plugin after a change of the files. AMX Mod X 1.9 keeps the texts between maps, 1.10 does
// not. Here they are kept on both versions, because the map stays the same
#include <amxmodx>
#include <slot32>

#pragma semicolon 1

new const RESULTS[] = "test_results.txt";
new const OFFICIAL[] = "s32test.txt";
new const OWN[] = "s32test_custom.txt";
// Alone, because the letters after it could be taken for a part of the last number
new const NOTEPAD_MARK[] = "^xEF^xBB^xBF";

new g_szOfficial[PLATFORM_MAX_PATH], g_szOwn[PLATFORM_MAX_PATH], g_szLog[PLATFORM_MAX_PATH];
new g_iLogSize;

public plugin_init()
{
	register_plugin("Slot32 Dictionary Test", "1.0.0", "belomaxorka");
	s32_lang_path(OFFICIAL, g_szOfficial, charsmax(g_szOfficial));
	s32_lang_path(OWN, g_szOwn, charsmax(g_szOwn));
	delete_file(g_szOfficial);
	delete_file(g_szOwn);

	TestPlaces();

	// The time of a file has whole seconds, and an unchanged time means an unchanged file
	set_task(1.5, "TestWithoutOwn");
	set_task(3.0, "TestOwn");
	set_task(4.5, "TestUpdate");
	set_task(6.0, "TestRemovedLine");
	set_task(7.5, "TestMistakes");
	set_task(9.0, "TestEncoding");
	set_task(10.5, "TestRemovedFile");
}

TestPlaces()
{
	CheckPlaces("Plain", "");
	CheckPlaces("%s has %d points", "%s %d");
	CheckPlaces("%-5s %02d %.1f%%", "%s %d %f");
	CheckPlaces("100%% %% 50%", "");
	CheckPlaces("50%active", "%a");
	CheckPlaces("100% done, 5%% of %d", "% %d");
	CheckPlaces("100%точно", "%");
}

CheckPlaces(const szText[], const szExpected[])
{
	new szPlaces[32];
	s32_get_places(szText, szPlaces, charsmax(szPlaces));
	Check(bool:equal(szPlaces, szExpected), "dictionary: the format of ^"%s^"", szText);
}

public TestWithoutOwn()
{
	WriteFile(g_szOfficial, "[en]^nS32T_A = official^nS32T_B = %s has %d^nS32T_C = plain^n^n[ru]^nS32T_A = официальный^nS32T_B = у %s есть %d^n");
	Start();
	CheckText("en", "S32T_A", "official", "without an own file the official text is used");
	Check(!LogHas(OWN), "dictionary: nothing in the log without an own file");
	Check(!file_exists(g_szOwn), "dictionary: the own file is not created");
}

public TestOwn()
{
	new szText[1024];
	formatex(szText, charsmax(szText), "%s; a comment with a colon:^r^n// S32T_C = not a text^r^n[en]^r^nS32T_A = own^r^nS32T_NEW=\
		a^^nb^^4 c^^td 100%%%%^r^nS32T_QUOTES = ^" quoted ^"^r^n^r^n[RU]^r^n  S32T_A = свой = текст  ^r^n[uk]^r^nS32T_B = %%s має %%02d", NOTEPAD_MARK);
	WriteFile(g_szOwn, szText);
	Start();
	CheckText("en", "S32T_A", "own", "the own text is used, also after the mark of Notepad and a comment");
	CheckText("ru", "S32T_A", "свой = текст", "the own text in a language with other letters, written [RU]");
	CheckText("en", "S32T_B", "%s has %d", "a key that the own file does not have is official");
	CheckText("ru", "S32T_B", "у %s есть %d", "a key that the own file does not have is official in the same language");
	CheckText("en", "S32T_C", "plain", "a comment is not a text");
	CheckText("en", "S32T_NEW", "a^nb^x04 c^td 100%%", "an own key with a new line, a color and a percent sign");
	CheckText("en", "S32T_QUOTES", " quoted ", "quotes around a text are removed");
	CheckText("uk", "S32T_B", "%s має %02d", "an own language, the last line without an end");
	Check(!LogHas(OWN), "dictionary: nothing in the log about a good own file");
}

// The own file is older than the official one
public TestUpdate()
{
	WriteFile(g_szOfficial, "[en]^nS32T_A = official 2^nS32T_B = %s has %d now^nS32T_C = plain^nS32T_D = added^n^n[ru]^nS32T_A = официальный 2^nS32T_B = у %s теперь %d^n");
	Start();
	CheckText("en", "S32T_A", "own", "the own text stays after an update of the official file");
	CheckText("ru", "S32T_A", "свой = текст", "the own text stays after an update in the other language");
	CheckText("en", "S32T_B", "%s has %d now", "the update changes a text that is not own");
	CheckText("en", "S32T_D", "added", "the update adds a key");

	Start();
	CheckText("en", "S32T_A", "own", "the own text stays on the next map");
}

public TestRemovedLine()
{
	WriteFile(g_szOwn, "[ru]^nS32T_A = свой^n");
	Start();
	CheckText("en", "S32T_A", "official 2", "the official text is back when the line is removed");
	CheckText("ru", "S32T_A", "свой", "the other line stays");
}

public TestMistakes()
{
	new szText[1600], szLong[520];
	WriteFile(g_szOwn, "");
	Start();

	for (new i = 0; i < charsmax(szLong); i++)
	{
		szLong[i] = 'x';
	}

	formatex(szText, charsmax(szText), "S32T_A = early^nS32T_C = early^n[en]^nS32T_A = 50%%active^nS32T_B = %%s only^nS32T_C = 100%% done^nS32T_OWN = %%s^n\
		broken^n= broken^nS32T_D = %s^n[english]^nS32T_A = wrong^nS32T_C = wrong^n[ru]^nS32T_B = %%d %%s^nS32T_A = %.150s", szLong, szLong);
	WriteFile(g_szOwn, szText);
	Start();

	CheckText("en", "S32T_A", "official 2", "a text with %%a, which would stop the server, is not used");
	CheckText("en", "S32T_B", "%s has %d now", "a text without %%d is not used");
	CheckText("ru", "S32T_B", "у %s теперь %d", "a text with another order is not used");
	CheckText("en", "S32T_C", "plain", "a text with a single percent sign is not used");
	CheckText("en", "S32T_D", "added", "a text that is too long for AMX Mod X is not used");
	CheckText("en", "S32T_OWN", "", "an own key with %%s is not used");

	CheckLog("line 1 has no language above it");
	Check(!LogHas("line 2 "), "dictionary: the same mistake is named once");
	CheckLog("line 4 is not used, S32T_A has to be without %a. Write a percent sign as %%");
	CheckLog("line 5 is not used, S32T_B needs %s %d in this order");
	CheckLog("line 6 is not used, S32T_C has to be without %. Write");
	CheckLog("line 7 is not used, S32T_OWN is not an official key and has to be without %s");
	CheckLog("line 8 is not used, it has to be: KEY = text");
	CheckLog("line 9 is not used, it has to be: KEY = text");
	CheckLog("line 10 is not used, the text of S32T_D is longer than 510 bytes");
	CheckLog("line 11 is not a language");
	Check(!LogHas("line 12 ") && !LogHas("line 13 "), "dictionary: the lines of a wrong language are not named one by one");
	CheckLog("line 15 is not used, S32T_B needs %s %d in this order");
	CheckLog("line 16 is used, but the text of S32T_A has 150 bytes");
}

public TestEncoding()
{
	// "Привет" from an old Notepad, then the start of a file in UTF-16
	WriteFile(g_szOwn, "[en]^nS32T_A = before^n[ru]^nS32T_A = ^xCF^xF0^xE8^xE2^xE5^xF2^nS32T_B = after");
	Start();
	CheckText("en", "S32T_A", "before", "the lines before a wrong encoding are used");
	CheckText("ru", "S32T_A", "официальный 2", "a text in a wrong encoding is not used");
	CheckLog("line 4 is not in UTF-8");

	WriteFile(g_szOwn, "^xFF^xFE[");
	Start();
	CheckLog("line 1 is not in UTF-8");
	CheckText("en", "S32T_A", "official 2", "nothing of a file in UTF-16 is used");
}

public TestRemovedFile()
{
	WriteFile(g_szOwn, "[en]^nS32T_A = own^n");
	Start();
	CheckText("en", "S32T_A", "own", "the own file works again");
	delete_file(g_szOwn);
	Start();
	CheckText("en", "S32T_A", "official 2", "the official text is back when the own file is deleted");
	Check(!LogHas(OWN), "dictionary: nothing in the log about a deleted own file");
	delete_file(g_szOfficial);
}

Start()
{
	new szDate[16];
	get_time("L%Y%m%d.log", szDate, charsmax(szDate));
	get_localinfo("amxx_logs", g_szLog, charsmax(g_szLog));
	add(g_szLog, charsmax(g_szLog), fmt("/%s", szDate));
	g_iLogSize = max(filesize(g_szLog), 0);
	s32_register_dictionary(OFFICIAL);
}

// Only what the last start has written
bool:LogHas(const szText[])
{
	static szLine[512];
	new bool:bFound;
	new iFile = fopen(g_szLog, "rb");

	if (!iFile)
	{
		return false;
	}

	fseek(iFile, g_iLogSize, SEEK_SET);

	while (!bFound && fgets(iFile, szLine, charsmax(szLine)))
	{
		bFound = contain(szLine, OWN) != -1 && contain(szLine, szText) != -1;
	}

	fclose(iFile);
	return bFound;
}

CheckLog(const szText[])
{
	Check(LogHas(szText), "dictionary: the log says ^"%s^"", szText);
}

CheckText(const szLang[], const szKey[], const szExpected[], const szName[])
{
	new szServer[3], szText[512], szCopy[512];
	new iTarget = LANG_SERVER;
	get_cvar_string("amx_language", szServer, charsmax(szServer));
	set_cvar_string("amx_language", szLang);
	LookupLangKey(szText, charsmax(szText), szKey, iTarget);
	set_cvar_string("amx_language", szServer);
	// equal() compares cells, and the same letter may have another sign in a string of the compiler
	formatex(szCopy, charsmax(szCopy), "%s", szExpected);
	format(szText, charsmax(szText), "%s", szText);
	new bool:bSame = bool:equal(szText, szCopy);
	Check(bSame, "dictionary: %s", szName);

	if (!bSame)
	{
		write_file(RESULTS, szText);
	}
}

WriteFile(const szPath[], const szText[])
{
	new iFile = fopen(szPath, "wb");
	fputs(iFile, szText);
	fclose(iFile);
}

Check(const bool:bPassed, const szName[], any:...)
{
	new szText[192];
	vformat(szText, charsmax(szText), szName, 3);
	write_file(RESULTS, fmt("%s %s", bPassed ? "FAIL" : "PASS", szText));
}
