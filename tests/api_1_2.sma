// Everything a plugin could use in version 1.2. Never edit this file: if it does not compile without warnings
// or does not work with a newer slot32.inc, the new version breaks the plugins. New functions get a file of their own
#include <amxmodx>
#include <slot32>

#pragma semicolon 1

new g_szAccess[32];

public plugin_init()
{
	register_plugin("Slot32 API 1.2", "1.0.0", "belomaxorka");
	s32_init("api12_tag", "API 1.2");
	bind_pcvar_string(create_cvar("api12_access", "t"), g_szAccess, charsmax(g_szAccess));
	AutoExecConfig(true, "api_1_2");
}

public client_putinserver(id)
{
	new bool:bAccess = s32_has_access(id, g_szAccess);

	if (bAccess || s32_has_access(id, ""))
	{
		s32_print(id, "%d", bAccess);
	}
}
