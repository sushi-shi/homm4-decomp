// A hero.
//
// Evidence: as for creature_stack.h.
#ifndef HERO_H
#define HERO_H

#include <bitset>
#include <vector>

#include "artifact.h"
#include "creature_stack.h"
#include "script_context.h"
#include "skill.h"

// The scripts of a hero that something other than time starts. The names are ours; what the first is for is not known.
enum t_hero_scriptable_event
{
	k_hero_event_unknown_0,
	k_hero_event_killed,
	k_hero_event_battle_won
};

class t_abstract_town;
class t_external_string;
class t_adventure_frame;

// When a hero has all the experience that a map allows.
extern t_external_string const k_max_level_reached;
extern t_external_string const k_max_level_reached_title;
class t_artifact_effect_visitor;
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
	t_hero();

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

	// With a player and a map the hero may choose skills for the levels that it reaches.
	void add_experience(int experience, t_adventure_map const* map = 0, t_player* player = 0,
	                    t_adventure_frame* frame = 0)
	// The visitor gets the effects of all artifacts that the hero wears. True if it ended the visit.
	bool accept(t_artifact_effect_visitor& visitor) const;

	void add_book_spell(t_spell spell)
	{
		m_book_spells.set(spell);
	}
	void add_experience(int experience)
	{
		m_experience += experience;
		if (frame != 0 && player != 0 && map != 0)
			check_level(*map, frame, player);
	}
	int  add_experience_level(); // returns the experience that the hero got for it
	void add_scroll_spell(t_spell spell)
	{
		m_scroll_spells.set(spell);
	}
	bool can_learn(t_skill const& skill) const;
	void check_level(t_adventure_map const& map, t_adventure_frame* frame, t_player* player);
	static int get_experience(int level); // that a hero of the level has
	int        get_experience() const
	{
		return m_experience;
	}
	bool get_max_experience_flag() const
	{
		return m_max_experience_flag;
	}
	void set_max_experience_flag()
	{
		m_max_experience_flag = true;
	}
	int                  get_skill_power(t_skill_type skill) const;
	std::vector<t_skill> get_skills() const;
	bool                 update_class();
	bool                 update_class(t_player* player); // tells the player about it
	void                 visit_town(t_abstract_town* town, t_creature_array const& army);
	void execute_script(t_hero_scriptable_event event, t_script_context_hero const& context);

	bool in_spellbook(t_spell spell) const
	{
		return m_known_spells.test(spell);
	}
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
	char                       m_unknown_9c[0x10];
	t_artifact                 m_artifacts[k_artifact_slot_count]; // what the hero wears
	char                       m_unknown_5b4[0x14];
	std::bitset<k_spell_count> m_book_spells; // from the spell books among the artifacts
	char                       m_unknown_5e0[0x50];
	int                        m_experience;
	t_gender                   m_gender;
	char                       m_unknown_638[0x68];
	int                        m_level;
	bool                       m_max_experience_flag; // the player knows that the hero has all the experience of the map
	char                       m_unknown_6a5[0xdb];
	char                       m_unknown_6a4[0x34];
	std::bitset<k_spell_count> m_scroll_spells; // from the scrolls among the artifacts
	char                       m_unknown_6f0[0x90];
	std::bitset<k_spell_count> m_known_spells;
	int                        m_spell_points;
	char                       m_unknown_79c[0x38];
	bool                       m_uses_spellcaster_model;
	char                       m_unknown_7d5[0x1b];
};

#endif
