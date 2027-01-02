// What version 1.5 has added. Never edit this file: if it does not compile without warnings
// or does not work with a newer slot32.inc, the new version breaks the plugins. New functions get a file of their own
#include <amxmodx>
#include <slot32>

#pragma semicolon 1

public plugin_init()
{
	register_plugin("Slot32 API 1.5", "1.0.0", "belomaxorka");
	s32_register_dictionary("common.txt");
}
