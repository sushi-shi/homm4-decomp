#include "stdafx.h"

#include "editor_adv_object_visitor.h"

// A visitor that does not tell the two apart takes an object that it may change as one that it
// may not.

VA(0x00544210, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_adv_actor& object)
{
	return visit(static_cast<t_editor_adv_actor const&>(object));
}

VA(0x00544220, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_adv_artifact& object)
{
	return visit(static_cast<t_editor_adv_artifact const&>(object));
}

VA(0x00544230, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_adv_object& object)
{
	return visit(static_cast<t_editor_adv_object const&>(object));
}

VA(0x00544240, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_adv_spell_artifact& object)
{
	return visit(static_cast<t_editor_adv_spell_artifact const&>(object));
}

VA(0x00544250, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_army& object)
{
	return visit(static_cast<t_editor_army const&>(object));
}

VA(0x00544260, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_beastmasters_hut& object)
{
	return visit(static_cast<t_editor_beastmasters_hut const&>(object));
}

VA(0x00544270, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_carryover_hero& object)
{
	return visit(static_cast<t_editor_carryover_hero const&>(object));
}

VA(0x00544280, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_coliseum& object)
{
	return visit(static_cast<t_editor_coliseum const&>(object));
}

VA(0x00544290, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_conservatory& object)
{
	return visit(static_cast<t_editor_conservatory const&>(object));
}

VA(0x005442a0, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_creature_dwelling& object)
{
	return visit(static_cast<t_editor_creature_dwelling const&>(object));
}

VA(0x005442b0, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_deletion_marker& object)
{
	return visit(static_cast<t_editor_deletion_marker const&>(object));
}

VA(0x005442c0, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_garrisoned_adv_object& object)
{
	return visit(static_cast<t_editor_garrisoned_adv_object const&>(object));
}

VA(0x005442d0, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_gateway& object)
{
	return visit(static_cast<t_editor_gateway const&>(object));
}

VA(0x005442e0, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_library& object)
{
	return visit(static_cast<t_editor_library const&>(object));
}

VA(0x005442f0, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_lighthouse& object)
{
	return visit(static_cast<t_editor_lighthouse const&>(object));
}

VA(0x00544300, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_magic_university& object)
{
	return visit(static_cast<t_editor_magic_university const&>(object));
}

VA(0x00544310, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_obelisk& object)
{
	return visit(static_cast<t_editor_obelisk const&>(object));
}

VA(0x00544320, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_obelisk_marker& object)
{
	return visit(static_cast<t_editor_obelisk_marker const&>(object));
}

VA(0x00544330, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_outpost& object)
{
	return visit(static_cast<t_editor_outpost const&>(object));
}

VA(0x00544340, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_ownable_garrisoned_adv_object& object)
{
	return visit(static_cast<t_editor_ownable_garrisoned_adv_object const&>(object));
}

VA(0x00544350, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_prison& object)
{
	return visit(static_cast<t_editor_prison const&>(object));
}

VA(0x00544360, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_placed_event_trigger& object)
{
	return visit(static_cast<t_editor_placed_event_trigger const&>(object));
}

VA(0x00544370, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_quest_gate& object)
{
	return visit(static_cast<t_editor_quest_gate const&>(object));
}

VA(0x00544380, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_quest_guard& object)
{
	return visit(static_cast<t_editor_quest_guard const&>(object));
}

VA(0x00544390, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_quest_origin_site& object)
{
	return visit(static_cast<t_editor_quest_origin_site const&>(object));
}

VA(0x005443a0, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_quest_site& object)
{
	return visit(static_cast<t_editor_quest_site const&>(object));
}

VA(0x005443b0, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_random_altar& object)
{
	return visit(static_cast<t_editor_random_altar const&>(object));
}

VA(0x005443c0, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_random_conservatory& object)
{
	return visit(static_cast<t_editor_random_conservatory const&>(object));
}

VA(0x005443d0, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_random_creature_dwelling& object)
{
	return visit(static_cast<t_editor_random_creature_dwelling const&>(object));
}

VA(0x005443e0, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_random_monster& object)
{
	return visit(static_cast<t_editor_random_monster const&>(object));
}

VA(0x005443f0, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_random_random_monster& object)
{
	return visit(static_cast<t_editor_random_random_monster const&>(object));
}

VA(0x00544400, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_random_shrine& object)
{
	return visit(static_cast<t_editor_random_shrine const&>(object));
}

VA(0x00544410, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_random_temple& object)
{
	return visit(static_cast<t_editor_random_temple const&>(object));
}

VA(0x00544420, 0x10)
bool t_editor_adv_object_visitor::visit(t_editor_random_town& object)
{
	return visit(static_cast<t_editor_random_town const&>(object));
}

VA(0x00544430, 0xd)
bool t_editor_adv_object_visitor::visit(t_editor_random_weekly_material_generator& object)
{
	return visit(static_cast<t_editor_random_weekly_material_generator const&>(object));
}

VA(0x00544440, 0xd)
bool t_editor_adv_object_visitor::visit(t_editor_rock_terrain_wall& object)
{
	return visit(static_cast<t_editor_rock_terrain_wall const&>(object));
}

VA(0x00544450, 0xd)
bool t_editor_adv_object_visitor::visit(t_editor_school_of_magic& object)
{
	return visit(static_cast<t_editor_school_of_magic const&>(object));
}

VA(0x00544460, 0xd)
bool t_editor_adv_object_visitor::visit(t_editor_school_of_war& object)
{
	return visit(static_cast<t_editor_school_of_war const&>(object));
}

VA(0x00544470, 0xd)
bool t_editor_adv_object_visitor::visit(t_editor_seers_hut& object)
{
	return visit(static_cast<t_editor_seers_hut const&>(object));
}

// Evidence: folded with the equal function at 0x004063a0.
bool t_editor_adv_object_visitor::visit(t_editor_shipyard& object)
{
	return visit(static_cast<t_editor_shipyard const&>(object));
}

VA(0x00544480, 0xd)
bool t_editor_adv_object_visitor::visit(t_editor_shrine& object)
{
	return visit(static_cast<t_editor_shrine const&>(object));
}

VA(0x00544490, 0xd)
bool t_editor_adv_object_visitor::visit(t_editor_sign& object)
{
	return visit(static_cast<t_editor_sign const&>(object));
}

VA(0x005444a0, 0xd)
bool t_editor_adv_object_visitor::visit(t_editor_stationary_adv_object& object)
{
	return visit(static_cast<t_editor_stationary_adv_object const&>(object));
}

VA(0x005444b0, 0xd)
bool t_editor_adv_object_visitor::visit(t_editor_system_adv_object& object)
{
	return visit(static_cast<t_editor_system_adv_object const&>(object));
}

VA(0x005444c0, 0xd)
bool t_editor_adv_object_visitor::visit(t_editor_town& object)
{
	return visit(static_cast<t_editor_town const&>(object));
}

VA(0x005444d0, 0xd)
bool t_editor_adv_object_visitor::visit(t_editor_war_college& object)
{
	return visit(static_cast<t_editor_war_college const&>(object));
}

VA(0x005444e0, 0xd)
bool t_editor_adv_object_visitor::visit(t_editor_war_institute& object)
{
	return visit(static_cast<t_editor_war_institute const&>(object));
}

VA(0x005444f0, 0xd)
bool t_editor_adv_object_visitor::visit(t_editor_weekly_material_generator& object)
{
	return visit(static_cast<t_editor_weekly_material_generator const&>(object));
}

// Evidence: folded with the equal function at 0x00563d20.
bool t_editor_adv_object_visitor::visit(t_editor_windmill& object)
{
	return visit(static_cast<t_editor_windmill const&>(object));
}

// Evidence: folded with the equal function at 0x00563d30.
bool t_editor_adv_object_visitor::visit(t_editor_witchs_hut& object)
{
	return visit(static_cast<t_editor_witchs_hut const&>(object));
}

// An object that the visitor leaves alone goes on to offer its base class.
//
// Evidence: all fifty const slots point to one body, just after the mutable overloads.
// The two sets stand together here as in the game's t_combat_object_visitor. The label
// uses the first slot of the table.
bool t_editor_adv_object_visitor::visit(t_editor_adv_actor const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_adv_artifact const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_adv_object const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_adv_spell_artifact const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_army const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_beastmasters_hut const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_carryover_hero const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_coliseum const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_conservatory const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_creature_dwelling const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_deletion_marker const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_garrisoned_adv_object const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_gateway const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_library const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_lighthouse const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_magic_university const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_obelisk const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_obelisk_marker const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_outpost const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_ownable_garrisoned_adv_object const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_placed_event_trigger const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_prison const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_quest_gate const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_quest_guard const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_quest_origin_site const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_quest_site const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_random_altar const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_random_conservatory const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_random_creature_dwelling const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_random_monster const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_random_random_monster const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_random_shrine const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_random_temple const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_random_town const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_random_weekly_material_generator const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_rock_terrain_wall const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_school_of_magic const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_school_of_war const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_seers_hut const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_shipyard const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_shrine const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_sign const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_stationary_adv_object const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_system_adv_object const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_town const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_war_college const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_war_institute const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_weekly_material_generator const&)
{
	return false;
}

bool t_editor_adv_object_visitor::visit(t_editor_windmill const&)
{
	return false;
}

VA(0x00544500, 0x5)
bool t_editor_adv_object_visitor::visit(t_editor_witchs_hut const&)
{
	return false;
}
