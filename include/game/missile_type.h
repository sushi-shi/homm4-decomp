// What flies through the air of a battlefield.
#ifndef MISSILE_TYPE_H
#define MISSILE_TYPE_H

#include <string>

// Evidence: the names and the order are those of the keywords (0x00a73cb8). The last one has the
// keyword of k_missile_fireball a second time.
enum t_missile_type
{
	k_missile_none = -1,
	k_missile_armageddon,
	k_missile_arrow,
	k_missile_axe,
	k_missile_beam,
	k_missile_boulder,
	k_missile_chain_lightning,
	k_missile_fireball,
	k_missile_fire_bolt,
	k_missile_heavy_bolt,
	k_missile_ice_bolt,
	k_missile_life_force,
	k_missile_lightning,
	k_missile_magic,
	k_missile_magic_arrow,
	k_missile_magic_fist,
	k_missile_mana,
	k_missile_pebble,
	k_missile_potion,
	k_missile_spear,
	k_missile_spittle,
	k_missile_thorn,
	k_missile_catapult_fireball,
	k_missile_type_count
};

std::string get_keyword(t_missile_type type);
bool        is_parabolic(t_missile_type type); // does it fly in an arc

#endif
