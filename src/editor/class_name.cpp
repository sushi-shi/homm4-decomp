#include "precompiled.h"

#include "class_name.h"

#include <stdexcept>

#include "editor_adv_object.h"
#include "editor_adv_object_visitor.h"

namespace
{
	class t_class_name : public t_editor_adv_object_visitor
	{
	public:
		using t_editor_adv_object_visitor::visit;
		char const* name = nullptr;

		bool visit(t_editor_adv_actor const&) override { name = "class t_editor_adv_actor"; return true; }
		bool visit(t_editor_adv_artifact const&) override { name = "class t_editor_adv_artifact"; return true; }
		bool visit(t_editor_adv_object const&) override { name = "class t_editor_adv_object"; return true; }
		bool visit(t_editor_adv_spell_artifact const&) override { name = "class t_editor_adv_spell_artifact"; return true; }
		bool visit(t_editor_army const&) override { name = "class t_editor_army"; return true; }
		bool visit(t_editor_beastmasters_hut const&) override { name = "class t_editor_beastmasters_hut"; return true; }
		bool visit(t_editor_carryover_hero const&) override { name = "class t_editor_carryover_hero"; return true; }
		bool visit(t_editor_coliseum const&) override { name = "class t_editor_coliseum"; return true; }
		bool visit(t_editor_conservatory const&) override { name = "class t_editor_conservatory"; return true; }
		bool visit(t_editor_creature_dwelling const&) override { name = "class t_editor_creature_dwelling"; return true; }
		bool visit(t_editor_deletion_marker const&) override { name = "class t_editor_deletion_marker"; return true; }
		bool visit(t_editor_garrisoned_adv_object const&) override { name = "class t_editor_garrisoned_adv_object"; return true; }
		bool visit(t_editor_gateway const&) override { name = "class t_editor_gateway"; return true; }
		bool visit(t_editor_library const&) override { name = "class t_editor_library"; return true; }
		bool visit(t_editor_lighthouse const&) override { name = "class t_editor_lighthouse"; return true; }
		bool visit(t_editor_magic_university const&) override { name = "class t_editor_magic_university"; return true; }
		bool visit(t_editor_obelisk const&) override { name = "class t_editor_obelisk"; return true; }
		bool visit(t_editor_obelisk_marker const&) override { name = "class t_editor_obelisk_marker"; return true; }
		bool visit(t_editor_outpost const&) override { name = "class t_editor_outpost"; return true; }
		bool visit(t_editor_ownable_garrisoned_adv_object const&) override { name = "class t_editor_ownable_garrisoned_adv_object"; return true; }
		bool visit(t_editor_placed_event_trigger const&) override { name = "class t_editor_placed_event_trigger"; return true; }
		bool visit(t_editor_prison const&) override { name = "class t_editor_prison"; return true; }
		bool visit(t_editor_quest_gate const&) override { name = "class t_editor_quest_gate"; return true; }
		bool visit(t_editor_quest_guard const&) override { name = "class t_editor_quest_guard"; return true; }
		bool visit(t_editor_quest_origin_site const&) override { name = "class t_editor_quest_origin_site"; return true; }
		bool visit(t_editor_quest_site const&) override { name = "class t_editor_quest_site"; return true; }
		bool visit(t_editor_random_altar const&) override { name = "class t_editor_random_altar"; return true; }
		bool visit(t_editor_random_conservatory const&) override { name = "class t_editor_random_conservatory"; return true; }
		bool visit(t_editor_random_creature_dwelling const&) override { name = "class t_editor_random_creature_dwelling"; return true; }
		bool visit(t_editor_random_monster const&) override { name = "class t_editor_random_monster"; return true; }
		bool visit(t_editor_random_random_monster const&) override { name = "class t_editor_random_random_monster"; return true; }
		bool visit(t_editor_random_shrine const&) override { name = "class t_editor_random_shrine"; return true; }
		bool visit(t_editor_random_temple const&) override { name = "class t_editor_random_temple"; return true; }
		bool visit(t_editor_random_town const&) override { name = "class t_editor_random_town"; return true; }
		bool visit(t_editor_random_weekly_material_generator const&) override { name = "class t_editor_random_weekly_material_generator"; return true; }
		bool visit(t_editor_rock_terrain_wall const&) override { name = "class t_editor_rock_terrain_wall"; return true; }
		bool visit(t_editor_school_of_magic const&) override { name = "class t_editor_school_of_magic"; return true; }
		bool visit(t_editor_school_of_war const&) override { name = "class t_editor_school_of_war"; return true; }
		bool visit(t_editor_seers_hut const&) override { name = "class t_editor_seers_hut"; return true; }
		bool visit(t_editor_shipyard const&) override { name = "class t_editor_shipyard"; return true; }
		bool visit(t_editor_shrine const&) override { name = "class t_editor_shrine"; return true; }
		bool visit(t_editor_sign const&) override { name = "class t_editor_sign"; return true; }
		bool visit(t_editor_stationary_adv_object const&) override { name = "class t_editor_stationary_adv_object"; return true; }
		bool visit(t_editor_system_adv_object const&) override { name = "class t_editor_system_adv_object"; return true; }
		bool visit(t_editor_town const&) override { name = "class t_editor_town"; return true; }
		bool visit(t_editor_war_college const&) override { name = "class t_editor_war_college"; return true; }
		bool visit(t_editor_war_institute const&) override { name = "class t_editor_war_institute"; return true; }
		bool visit(t_editor_weekly_material_generator const&) override { name = "class t_editor_weekly_material_generator"; return true; }
		bool visit(t_editor_windmill const&) override { name = "class t_editor_windmill"; return true; }
		bool visit(t_editor_witchs_hut const&) override { name = "class t_editor_witchs_hut"; return true; }
	};
}

char const* editor::class_name(t_editor_adv_object const& object)
{
	t_class_name visitor;

	object.accept(visitor);
	if (visitor.name == nullptr)
		throw std::logic_error("No class name for a map object.");
	return visitor.name;
}
