#include "precompiled.h"

#include "missile_type.h"

#include <string.h>

#include "elements_of.h"
#include "enum_map.h"

namespace
{
	DATA_AT(0x00a73cb8)
	static t_char_ptr_pair k_missile_keywords[] = {
		{ k_missile_armageddon, "armageddon" },
		{ k_missile_arrow, "arrow" },
		{ k_missile_axe, "axe" },
		{ k_missile_beam, "beam" },
		{ k_missile_boulder, "boulder" },
		{ k_missile_chain_lightning, "chain_lightning" },
		{ k_missile_fireball, "fireball" },
		{ k_missile_fire_bolt, "fire_bolt" },
		{ k_missile_heavy_bolt, "heavy_bolt" },
		{ k_missile_ice_bolt, "ice_bolt" },
		{ k_missile_lightning, "lightning" },
		{ k_missile_life_force, "life_force" },
		{ k_missile_magic, "magic" },
		{ k_missile_magic_arrow, "magic_arrow" },
		{ k_missile_magic_fist, "magic_fist" },
		{ k_missile_mana, "mana" },
		{ k_missile_pebble, "pebble" },
		{ k_missile_potion, "potion" },
		{ k_missile_spear, "spear" },
		{ k_missile_spittle, "spittle" },
		{ k_missile_thorn, "thorn" },
		{ k_missile_catapult_fireball, "fireball" },
	};
	int const              k_missile_keyword_count = ELEMENTS_OF(k_missile_keywords);
}

// Evidence: in .bss of eight campaign editors the variables of the unit take 0x41 to 0x48 bytes, so
// the guard of the map stands first and `parabolic` in front of the map. The debug build of 2002
// has other maps of this kind as k_keyword_map and k_creature_keyword_map.
VA(0x007a26e0, 0x64)
std::string get_keyword(t_missile_type type)
{
	DATA_AT(0x00abff80)
	static t_enum_map<t_missile_type> const k_keyword_map(
		k_missile_keywords, k_missile_keywords + k_missile_keyword_count, k_missile_type_count, k_missile_none);

	return k_keyword_map[type];
}

VA(0x007a2760, 0xbd)
bool is_parabolic(t_missile_type type)
{
	DATA_AT(0x00abff68)
	static bool parabolic[k_missile_type_count];
	DATA_AT(0x00abffa5)
	static bool initialized = false;

	if (!initialized)
	{
		t_missile_type const k_parabolic[] = {
			k_missile_arrow,  k_missile_axe,   k_missile_boulder, k_missile_heavy_bolt, k_missile_pebble,
			k_missile_potion, k_missile_spear, k_missile_spittle, k_missile_thorn,      k_missile_catapult_fireball,
		};
		int const            k_parabolic_count = ELEMENTS_OF(k_parabolic);

		memset(parabolic, 0, sizeof(parabolic));
		for (int i = 0; i < k_parabolic_count; i++)
			parabolic[k_parabolic[i]] = true;
		initialized = true;
	}
	return parabolic[type];
}
