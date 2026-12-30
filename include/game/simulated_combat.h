// A combat that is not shown: quick combat, the combats between computer players, and the forecasts
// by which the computer chooses its fights. The creatures stand on a line and have one coordinate.
//
// Evidence: the debug map has the names of the classes and functions. The two constructors
// (0x008462f0, 0x00846850) and the destructor have all members of the combat, the constructor
// 0x00845410 those of the creature.
#ifndef SIMULATED_COMBAT_H
#define SIMULATED_COMBAT_H

#include <list>

#include "adv_map_point.h"
#include "artifact.h"
#include "combat_result.h"
#include "combat_side.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "creature_array.h"
#include "owned_ptr.h"
#include "spell.h"

class t_abstract_grail_data_source;
class t_adventure_frame;
class t_adventure_map;
class t_army;
struct t_combat_escape_data;
class t_creature_stack;
class t_player;
class t_simulated_combat_creature;
class t_town;

class t_simulated_combat_creature_list : public std::list< t_counted_ptr<t_simulated_combat_creature> >
{
}; // SIZE(t_simulated_combat_creature_list, 0xc)

class t_simulated_combat
{
public:
	t_simulated_combat(t_creature_array& attacker, t_player* attacking_player, int attacker_magic_dampener,
	                   t_creature_array& defender, t_player* defending_player, int defender_magic_dampener, t_adventure_map& map,
	                   t_adv_map_point const& location, t_town* town, t_combat_escape_data const& escape_data);
	t_simulated_combat(t_creature_array** armies, t_player** players, t_town* town, t_adv_map_point const& location, bool at_sea,
	                   t_abstract_grail_data_source const& attacker_grail_data, int attacker_magic_dampener,
	                   t_abstract_grail_data_source const& defender_grail_data, int defender_magic_dampener,
	                   t_combat_escape_data const& escape_data);
	~t_simulated_combat();

	void add(t_simulated_combat_creature* creature);
	void enable_spellcasting(bool defender, bool enable)
	{
		m_spellcasting_enabled[defender] = enable;
	}
	void finalize_combat(t_adventure_frame* frame, bool const* are_real_armies, t_counted_ptr<t_army>& new_army);
	t_creature_array const* get_losses() const;
	t_combat_result         get_result() const
	{
		return m_result;
	}
	int get_turns() const
	{
		return m_turns;
	}
	float query_combat_value() const;
	float query_value_drop() const; // the part of its value that the attacker loses
	void  record_results(t_adventure_frame* frame);
	void  report_results(t_adventure_frame* frame);
	void  run();
	void  set_effectiveness(bool defender, double effectiveness);
	void  set_keeps_artifacts(bool keeps_artifacts); // of those who lose; else the winner gets them
	void  update_attacking_force();

protected:
	void cast_damage(t_simulated_combat_creature& caster, t_spell spell, t_simulated_combat_creature& target);
	void cast_spell(t_simulated_combat_creature& caster, t_spell spell, t_simulated_combat_creature* target,
	                t_simulated_combat_creature* second_target);
	void cast_summoning(t_simulated_combat_creature& caster, t_spell spell);
	bool choose_action(t_simulated_combat_creature& creature);
	int  choose_damage_target(t_simulated_combat_creature const& caster, t_spell spell, t_simulated_combat_creature*& target);
	int  choose_sacrifice_target(t_simulated_combat_creature const& caster, t_simulated_combat_creature*& target,
	                             t_simulated_combat_creature*& second_target);
	int  choose_spell(t_simulated_combat_creature const& caster, t_spell& spell, t_simulated_combat_creature*& target,
	                  t_simulated_combat_creature*& second_target);
	int  choose_spell_target(t_simulated_combat_creature const& caster, t_spell spell, t_simulated_combat_creature*& target);
	int  choose_spell_target(t_simulated_combat_creature const& caster, t_spell spell, t_simulated_combat_creature*& target,
	                         t_simulated_combat_creature*& second_target);
	int  get_mass_spell_value(t_simulated_combat_creature const& caster, t_spell spell) const;
	int  get_spell_target_value(t_simulated_combat_creature const& caster, t_spell spell,
	                            t_simulated_combat_creature const& target) const;
	void initialize();
	t_simulated_combat_creature* select_next_creature(bool last_defender);

	// Pairs are for the attacker and for the defender.
	t_creature_array*                         m_armies[k_combat_side_count];
	t_artifact_list                           m_artifacts;
	t_simulated_combat_creature_list          m_creatures;
	t_owned_ptr<t_abstract_grail_data_source> m_grail_data[k_combat_side_count];
	bool                                      m_has_casters[k_combat_side_count];
	t_counted_ptr<t_creature_stack>           m_leaders[k_combat_side_count];
	bool                                      m_keeps_artifacts; // those who lose do
	t_adv_map_point                           m_location;
	t_creature_array                          m_losses[k_combat_side_count];
	int                                       m_magic_dampener[k_combat_side_count];
	t_player*                                 m_players[k_combat_side_count];
	t_combat_escape_data const&               m_escape_data;
	t_combat_result                           m_result;
	bool                                      m_at_sea;
	bool                                      m_spellcasting_enabled[k_combat_side_count];
	double                                    m_defense[k_combat_side_count]; // factors for each side
	double                                    m_offense[k_combat_side_count];
	t_town*                                   m_town;
	int                                       m_turns;
};

#endif
