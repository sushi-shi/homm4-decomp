// Visits an object of the editor's map by its class. The answer says whether the visitor took the
// object: an object that nobody took offers itself as its base class next.
//
// Evidence: the table of the class has 100 slots, two for each of fifty classes in the reverse
// order of their names; the functions that the editor keeps stand in the order of the names. The
// names of the members are ours. The destructor is not virtual and stands here: a function that
// has a visitor as a local sets the table of this class when it unwinds.
#ifndef EDITOR_ADV_OBJECT_VISITOR_H
#define EDITOR_ADV_OBJECT_VISITOR_H

class t_editor_adv_actor;
class t_editor_adv_artifact;
class t_editor_adv_object;
class t_editor_adv_spell_artifact;
class t_editor_army;
class t_editor_beastmasters_hut;
class t_editor_carryover_hero;
class t_editor_coliseum;
class t_editor_conservatory;
class t_editor_creature_dwelling;
class t_editor_deletion_marker;
class t_editor_garrisoned_adv_object;
class t_editor_gateway;
class t_editor_library;
class t_editor_lighthouse;
class t_editor_magic_university;
class t_editor_obelisk;
class t_editor_obelisk_marker;
class t_editor_outpost;
class t_editor_ownable_garrisoned_adv_object;
class t_editor_placed_event_trigger;
class t_editor_prison;
class t_editor_quest_gate;
class t_editor_quest_guard;
class t_editor_quest_origin_site;
class t_editor_quest_site;
class t_editor_random_altar;
class t_editor_random_conservatory;
class t_editor_random_creature_dwelling;
class t_editor_random_monster;
class t_editor_random_random_monster;
class t_editor_random_shrine;
class t_editor_random_temple;
class t_editor_random_town;
class t_editor_random_weekly_material_generator;
class t_editor_rock_terrain_wall;
class t_editor_school_of_magic;
class t_editor_school_of_war;
class t_editor_seers_hut;
class t_editor_shipyard;
class t_editor_shrine;
class t_editor_sign;
class t_editor_stationary_adv_object;
class t_editor_system_adv_object;
class t_editor_town;
class t_editor_war_college;
class t_editor_war_institute;
class t_editor_weekly_material_generator;
class t_editor_windmill;
class t_editor_witchs_hut;

class t_editor_adv_object_visitor
{
public:
	~t_editor_adv_object_visitor()
	{
	}

	virtual bool visit(t_editor_adv_actor& object);
	virtual bool visit(t_editor_adv_actor const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_adv_artifact& object);
	virtual bool visit(t_editor_adv_artifact const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_adv_object& object);
	virtual bool visit(t_editor_adv_object const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_adv_spell_artifact& object);
	virtual bool visit(t_editor_adv_spell_artifact const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_army& object);
	virtual bool visit(t_editor_army const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_beastmasters_hut& object);
	virtual bool visit(t_editor_beastmasters_hut const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_carryover_hero& object);
	virtual bool visit(t_editor_carryover_hero const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_coliseum& object);
	virtual bool visit(t_editor_coliseum const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_conservatory& object);
	virtual bool visit(t_editor_conservatory const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_creature_dwelling& object);
	virtual bool visit(t_editor_creature_dwelling const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_deletion_marker& object);
	virtual bool visit(t_editor_deletion_marker const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_garrisoned_adv_object& object);
	virtual bool visit(t_editor_garrisoned_adv_object const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_gateway& object);
	virtual bool visit(t_editor_gateway const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_library& object);
	virtual bool visit(t_editor_library const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_lighthouse& object);
	virtual bool visit(t_editor_lighthouse const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_magic_university& object);
	virtual bool visit(t_editor_magic_university const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_obelisk& object);
	virtual bool visit(t_editor_obelisk const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_obelisk_marker& object);
	virtual bool visit(t_editor_obelisk_marker const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_outpost& object);
	virtual bool visit(t_editor_outpost const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_ownable_garrisoned_adv_object& object);
	virtual bool visit(t_editor_ownable_garrisoned_adv_object const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_placed_event_trigger& object);
	virtual bool visit(t_editor_placed_event_trigger const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_prison& object);
	virtual bool visit(t_editor_prison const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_quest_gate& object);
	virtual bool visit(t_editor_quest_gate const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_quest_guard& object);
	virtual bool visit(t_editor_quest_guard const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_quest_origin_site& object);
	virtual bool visit(t_editor_quest_origin_site const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_quest_site& object);
	virtual bool visit(t_editor_quest_site const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_random_altar& object);
	virtual bool visit(t_editor_random_altar const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_random_conservatory& object);
	virtual bool visit(t_editor_random_conservatory const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_random_creature_dwelling& object);
	virtual bool visit(t_editor_random_creature_dwelling const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_random_monster& object);
	virtual bool visit(t_editor_random_monster const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_random_random_monster& object);
	virtual bool visit(t_editor_random_random_monster const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_random_shrine& object);
	virtual bool visit(t_editor_random_shrine const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_random_temple& object);
	virtual bool visit(t_editor_random_temple const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_random_town& object);
	virtual bool visit(t_editor_random_town const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_random_weekly_material_generator& object);
	virtual bool visit(t_editor_random_weekly_material_generator const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_rock_terrain_wall& object);
	virtual bool visit(t_editor_rock_terrain_wall const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_school_of_magic& object);
	virtual bool visit(t_editor_school_of_magic const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_school_of_war& object);
	virtual bool visit(t_editor_school_of_war const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_seers_hut& object);
	virtual bool visit(t_editor_seers_hut const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_shipyard& object);
	virtual bool visit(t_editor_shipyard const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_shrine& object);
	virtual bool visit(t_editor_shrine const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_sign& object);
	virtual bool visit(t_editor_sign const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_stationary_adv_object& object);
	virtual bool visit(t_editor_stationary_adv_object const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_system_adv_object& object);
	virtual bool visit(t_editor_system_adv_object const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_town& object);
	virtual bool visit(t_editor_town const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_war_college& object);
	virtual bool visit(t_editor_war_college const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_war_institute& object);
	virtual bool visit(t_editor_war_institute const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_weekly_material_generator& object);
	virtual bool visit(t_editor_weekly_material_generator const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_windmill& object);
	virtual bool visit(t_editor_windmill const& object)
	{
		return false;
	}
	virtual bool visit(t_editor_witchs_hut& object);
	virtual bool visit(t_editor_witchs_hut const& object)
	{
		return false;
	}
};

#endif
