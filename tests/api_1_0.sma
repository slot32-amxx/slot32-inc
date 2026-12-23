// Everything a plugin could use in version 1.0. Never edit this file: if it does not compile without warnings
// or does not work with a newer slot32.inc, the new version breaks the plugins. New functions get a file of their own
#include <amxmodx>
#include <slot32>

#pragma semicolon 1

#if S32_VERSION < 10000
	#error This plugin needs slot32.inc 1.0.0 or newer
#endif

public plugin_init()
{
	register_plugin("Slot32 API 1.0", "1.0.0", "belomaxorka");
	s32_init("api10_tag", "API 1.0");
	AutoExecConfig(true, "api_1_0");

	s32_print(0, "To everyone");
	s32_print(1, "%l %d %s %.1f", "YES", 1, "text", 1.0);
}
