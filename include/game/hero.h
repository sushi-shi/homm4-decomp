// A hero.
//
// Evidence: as for creature_stack.h.
#ifndef HERO_H
#define HERO_H

#include <bitset>

#include "artifact.h"
#include "creature_stack.h"
#include "script_context.h"

// The scripts of a hero that something other than time starts. The names are ours; what the first is for is not known.
enum t_hero_scriptable_event
{
	k_hero_event_unknown_0,
	k_hero_event_killed,
	k_hero_event_battle_won
};

class t_adventure_frame;
struct t_skill;

// The names are ours.
enum t_gender
{
	k_gender_female,
	k_gender_male
};

class t_hero : public t_stack_with_backpack
{
public:
	virtual ~t_hero();

	virtual float ai_value_including_dead() const;
	virtual bool  is_imprisoned() const;
	virtual bool  learn_spell(t_spell spell);
	virtual bool  process_continuous_events(t_adventure_map& map, t_creature_array* army, t_player* player,
	                                        t_adv_map_point const* location);
	virtual bool  process_timed_events(t_adventure_map& map, t_creature_array* army, t_player* player,
	                                   t_adv_map_point const* location, bool unknown);
	virtual bool  process_triggerable_events(t_adventure_map& map, std::string const& name, t_creature_array* army,
	                                         t_player* player, t_adv_map_point const* location);

	void add_experience(int experience)
	{
		m_experience += experience;
	}
	int  add_experience_level(); // returns the experience that the hero got for it
	bool can_learn(t_skill const& skill) const;
	void check_level(t_adventure_map const& map, t_adventure_frame* frame, t_player* player);
	void execute_script(t_hero_scriptable_event event, t_script_context_hero const& context);

	std::bitset<k_spell_count> const& get_known_spells() const
	{
		return m_known_spells;
	}
	int get_primary_skill_count() const;
	int get_level() const
	{
		return m_level;
	}
	void       learn_skill(t_skill const& skill);
	t_artifact remove(t_artifact_slot slot)
	{
		t_artifact result = m_artifacts[slot];

		m_artifacts[slot] = t_artifact();
		update_artifact_spells();
		return result;
	}
	bool is_male() const
	{
		return m_gender == k_gender_male;
	}
	void set_spell_points(int spell_points)
	{
		m_spell_points = spell_points;
	}
	bool uses_spellcaster_model() const
	{
		return m_uses_spellcaster_model;
	}

protected:
	void update_artifact_spells();

private:
	char                       m_unknown_74[0x38];
	t_artifact                 m_artifacts[k_artifact_slot_count]; // what the hero wears
	char                       m_unknown_5b4[0x7c];
	int                        m_experience;
	t_gender                   m_gender;
	char                       m_unknown_638[0x68];
	int                        m_level;
	char                       m_unknown_6a4[0xdc];
	std::bitset<k_spell_count> m_known_spells;
	int                        m_spell_points;
	char                       m_unknown_79c[0x38];
	bool                       m_uses_spellcaster_model;
	char                       m_unknown_7d5[0x17];
};

#endif
