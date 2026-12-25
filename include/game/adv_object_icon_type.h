// The small pictures that stand for the objects on the map of the kingdom and of
// the spells of sight.
//
// Evidence: the table in adv_object_icon_type.cpp gives the numbers their meaning; the names are
// ours and in the order of the alphabet, as the numbers are.
#ifndef ADV_OBJECT_ICON_TYPE_H
#define ADV_OBJECT_ICON_TYPE_H

enum t_adv_object_icon_type
{
	k_adv_object_icon_none = -1,
	k_adv_object_icon_alchemist_lab,
	k_adv_object_icon_army,
	k_adv_object_icon_artifact,
	k_adv_object_icon_creature_dwelling,
	k_adv_object_icon_crystal,
	k_adv_object_icon_crystal_cavern,
	k_adv_object_icon_gem_pond,
	k_adv_object_icon_gems,
	k_adv_object_icon_gold,
	k_adv_object_icon_gold_mine,
	k_adv_object_icon_mercury,
	k_adv_object_icon_ore,
	k_adv_object_icon_ore_pit,
	k_adv_object_icon_sawmill,
	k_adv_object_icon_subterranean_gate,
	k_adv_object_icon_sulfur,
	k_adv_object_icon_sulfur_dune,
	k_adv_object_icon_teleporter,
	k_adv_object_icon_town,
	k_adv_object_icon_wood
};

class t_qualified_adv_object_type;

t_adv_object_icon_type get_icon_type(t_qualified_adv_object_type const& type);

#endif
