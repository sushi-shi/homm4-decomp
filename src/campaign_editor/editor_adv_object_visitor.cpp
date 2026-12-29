#include "precompiled.h"

#include "editor_adv_object_visitor.h"

// A visitor that does not tell the two apart takes an object that it may change as one that it
// may not.

bool t_editor_adv_object_visitor::visit(t_editor_adv_actor& object)
{
	return visit(static_cast<t_editor_adv_actor const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_adv_artifact& object)
{
	return visit(static_cast<t_editor_adv_artifact const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_adv_object& object)
{
	return visit(static_cast<t_editor_adv_object const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_adv_spell_artifact& object)
{
	return visit(static_cast<t_editor_adv_spell_artifact const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_army& object)
{
	return visit(static_cast<t_editor_army const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_beastmasters_hut& object)
{
	return visit(static_cast<t_editor_beastmasters_hut const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_carryover_hero& object)
{
	return visit(static_cast<t_editor_carryover_hero const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_coliseum& object)
{
	return visit(static_cast<t_editor_coliseum const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_conservatory& object)
{
	return visit(static_cast<t_editor_conservatory const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_creature_dwelling& object)
{
	return visit(static_cast<t_editor_creature_dwelling const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_deletion_marker& object)
{
	return visit(static_cast<t_editor_deletion_marker const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_garrisoned_adv_object& object)
{
	return visit(static_cast<t_editor_garrisoned_adv_object const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_gateway& object)
{
	return visit(static_cast<t_editor_gateway const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_library& object)
{
	return visit(static_cast<t_editor_library const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_lighthouse& object)
{
	return visit(static_cast<t_editor_lighthouse const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_magic_university& object)
{
	return visit(static_cast<t_editor_magic_university const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_obelisk& object)
{
	return visit(static_cast<t_editor_obelisk const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_obelisk_marker& object)
{
	return visit(static_cast<t_editor_obelisk_marker const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_outpost& object)
{
	return visit(static_cast<t_editor_outpost const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_ownable_garrisoned_adv_object& object)
{
	return visit(static_cast<t_editor_ownable_garrisoned_adv_object const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_prison& object)
{
	return visit(static_cast<t_editor_prison const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_placed_event_trigger& object)
{
	return visit(static_cast<t_editor_placed_event_trigger const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_quest_gate& object)
{
	return visit(static_cast<t_editor_quest_gate const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_quest_guard& object)
{
	return visit(static_cast<t_editor_quest_guard const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_quest_origin_site& object)
{
	return visit(static_cast<t_editor_quest_origin_site const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_quest_site& object)
{
	return visit(static_cast<t_editor_quest_site const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_random_altar& object)
{
	return visit(static_cast<t_editor_random_altar const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_random_conservatory& object)
{
	return visit(static_cast<t_editor_random_conservatory const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_random_creature_dwelling& object)
{
	return visit(static_cast<t_editor_random_creature_dwelling const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_random_monster& object)
{
	return visit(static_cast<t_editor_random_monster const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_random_random_monster& object)
{
	return visit(static_cast<t_editor_random_random_monster const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_random_shrine& object)
{
	return visit(static_cast<t_editor_random_shrine const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_random_temple& object)
{
	return visit(static_cast<t_editor_random_temple const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_random_town& object)
{
	return visit(static_cast<t_editor_random_town const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_random_weekly_material_generator& object)
{
	return visit(static_cast<t_editor_random_weekly_material_generator const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_rock_terrain_wall& object)
{
	return visit(static_cast<t_editor_rock_terrain_wall const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_school_of_magic& object)
{
	return visit(static_cast<t_editor_school_of_magic const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_school_of_war& object)
{
	return visit(static_cast<t_editor_school_of_war const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_seers_hut& object)
{
	return visit(static_cast<t_editor_seers_hut const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_shipyard& object)
{
	return visit(static_cast<t_editor_shipyard const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_shrine& object)
{
	return visit(static_cast<t_editor_shrine const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_sign& object)
{
	return visit(static_cast<t_editor_sign const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_stationary_adv_object& object)
{
	return visit(static_cast<t_editor_stationary_adv_object const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_system_adv_object& object)
{
	return visit(static_cast<t_editor_system_adv_object const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_town& object)
{
	return visit(static_cast<t_editor_town const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_war_college& object)
{
	return visit(static_cast<t_editor_war_college const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_war_institute& object)
{
	return visit(static_cast<t_editor_war_institute const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_weekly_material_generator& object)
{
	return visit(static_cast<t_editor_weekly_material_generator const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_windmill& object)
{
	return visit(static_cast<t_editor_windmill const&>(object));
}

bool t_editor_adv_object_visitor::visit(t_editor_witchs_hut& object)
{
	return visit(static_cast<t_editor_witchs_hut const&>(object));
}

// An object that the visitor leaves alone goes on to offer its base class.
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

bool t_editor_adv_object_visitor::visit(t_editor_witchs_hut const&)
{
	return false;
}
