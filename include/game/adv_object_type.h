// The kinds of objects on the adventure map, and an object's kind with its subtypes.
//
// Evidence: adv_object_type.cpp gives each number a keyword. The names of the constants are
// ours, after the keywords.
#ifndef ADV_OBJECT_TYPE_H
#define ADV_OBJECT_TYPE_H

#include <streambuf>

enum t_adv_object_type
{
	k_adv_object_abandoned_mine,
	k_adv_object_abbey,
	k_adv_object_academy,
	k_adv_object_arena,
	k_adv_object_artifact,
	k_adv_object_artifact_pile,
	k_adv_object_blacksmith,
	k_adv_object_blattner_stone,
	k_adv_object_border_gate,
	k_adv_object_border_guard,
	k_adv_object_bridge,
	k_adv_object_buoy,
	k_adv_object_campfire,
	k_adv_object_carryover_hero,
	k_adv_object_cartographer,
	k_adv_object_chain,
	k_adv_object_clover_field,
	k_adv_object_coliseum,
	k_adv_object_conservatory,
	k_adv_object_corpse,
	k_adv_object_creature_bank,
	k_adv_object_creature_dwelling,
	k_adv_object_decorative,
	k_adv_object_deletion_marker,
	k_adv_object_dolphin_school,
	k_adv_object_event_trigger,
	k_adv_object_exhausted_mine,
	k_adv_object_eye_of_the_magi,
	k_adv_object_faerie_ring,
	k_adv_object_ferry,
	k_adv_object_flotsam,
	k_adv_object_fountain,
	k_adv_object_garrison,
	k_adv_object_gateway,
	k_adv_object_hut_of_the_magi,
	k_adv_object_idol_of_fortune,
	k_adv_object_kelp_beds,
	k_adv_object_keymaster_tent,
	k_adv_object_lighthouse,
	k_adv_object_magic_gem,
	k_adv_object_mana_recharger,
	k_adv_object_material_pile,
	k_adv_object_medicine_wagon,
	k_adv_object_mercenary_camp,
	k_adv_object_mine,
	k_adv_object_movement_booster,
	k_adv_object_nothing,
	k_adv_object_obelisk,
	k_adv_object_obelisk_marker,
	k_adv_object_ocean_bottle,
	k_adv_object_outpost,
	k_adv_object_oyster,
	k_adv_object_pandoras_box,
	k_adv_object_path_arrow,
	k_adv_object_pathfinder,
	k_adv_object_port,
	k_adv_object_prison,
	k_adv_object_quest_gate,
	k_adv_object_quest_guard,
	k_adv_object_rainbow,
	k_adv_object_random_artifact,
	k_adv_object_random_creature_dwelling,
	k_adv_object_random_conservatory,
	k_adv_object_random_material_pile,
	k_adv_object_random_monster,
	k_adv_object_random_potion,
	k_adv_object_random_random_monster,
	k_adv_object_random_shrine,
	k_adv_object_random_staff,
	k_adv_object_random_teacher,
	k_adv_object_random_temple,
	k_adv_object_random_tome,
	k_adv_object_random_town,
	k_adv_object_random_weekly_material_generator,
	k_adv_object_sacred_grove,
	k_adv_object_sanctuary,
	k_adv_object_school,
	k_adv_object_seers_hut,
	k_adv_object_selection_ring,
	k_adv_object_ship,
	k_adv_object_shipwreck_survivor,
	k_adv_object_shipyard,
	k_adv_object_shrine,
	k_adv_object_sign,
	k_adv_object_sphinx,
	k_adv_object_stagecoach,
	k_adv_object_subterranean_gate,
	k_adv_object_system_adv_object,
	k_adv_object_tavern,
	k_adv_object_teacher,
	k_adv_object_teleporter_entrance,
	k_adv_object_teleporter_exit,
	k_adv_object_temple,
	k_adv_object_toll_gate,
	k_adv_object_tower,
	k_adv_object_town,
	k_adv_object_trading_post,
	k_adv_object_training_grounds,
	k_adv_object_treasure,
	k_adv_object_tree_of_knowledge,
	k_adv_object_vein,
	k_adv_object_victory_flag,
	k_adv_object_weekly_material_generator,
	k_adv_object_windmill,
	k_adv_object_whirlpool,
	k_adv_object_type_count
};

class t_qualified_adv_object_type
{
public:
	t_qualified_adv_object_type(); // k_adv_object_nothing
	t_qualified_adv_object_type(t_adv_object_type type, int major_subtype = 0, int minor_subtype = 0);

	t_adv_object_type get() const
	{
		return m_type;
	}
	int major_subtype() const
	{
		return m_major_subtype;
	}
	int minor_subtype() const
	{
		return m_minor_subtype;
	}
	operator t_adv_object_type() const
	{
		return m_type;
	}

private:
	t_adv_object_type m_type;
	int               m_major_subtype;
	int               m_minor_subtype;
}; // SIZE(t_qualified_adv_object_type, 0xc)

inline bool operator==(t_qualified_adv_object_type const& left, t_qualified_adv_object_type const& right)
{
	return left.get() == right.get() && left.major_subtype() == right.major_subtype()
	    && left.minor_subtype() == right.minor_subtype();
}

inline bool operator!=(t_qualified_adv_object_type const& left, t_qualified_adv_object_type const& right)
{
	return !(left == right);
}

// The source has the operators <, <= and >= as well, and they are not declared here. Evidence for
// the first: the campaign editor keeps pairs of these types in a set, and that compares the numbers
// of the types alone (0x00540460 of the editor), as it does when it knows nothing but the
// conversion to a t_adv_object_type. Chosen for the match, not proven: that the others are not here
// either, but that > is. How many declarations stand here decides about the order of two
// instructions in 0x0044caf0 of the editor (99.97 without < alone) and in 0x004d8ef0 of the game
// (99.98 without all four).
bool operator>(t_qualified_adv_object_type const& left, t_qualified_adv_object_type const& right);

bool read(std::streambuf& stream, t_qualified_adv_object_type& type);
bool write(std::streambuf& stream, t_qualified_adv_object_type const& type);

#endif
