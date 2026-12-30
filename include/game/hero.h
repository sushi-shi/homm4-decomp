// A hero.
#ifndef HERO_H
#define HERO_H

#include <bitset>
#include <set>
#include <string>
#include <vector>

#include "fixed_ints.h"
#include "artifact.h"
#include "bool_vector.h"
#include "counted_ptr.h"
#include "creature_stack.h"
#include "hero_class.h"
#include "hero_scriptable_event.h"
#include "script_context.h"
#include "skill.h"
#include "town_type.h"
#include "university_diploma.h"

class t_abstract_town;
class t_adventure_frame;
class t_army;
class t_artifact_effect_visitor;
class t_external_string;
class t_hero_carryover_data;
class t_ownable_built_in_event;
class t_ownable_continuous_event;
class t_ownable_timed_event;
class t_ownable_triggerable_event;
class t_single_use_object;
class t_window;
struct t_default_hero;

enum t_offense_type : i32;

// The message for a hero who has all the experience that a map allows.
extern t_external_string const k_max_level_reached;
extern t_external_string const k_max_level_reached_title;

enum t_gender : i32
{
	k_gender_unknown = -1, // until the map is ready
	k_gender_female,
	k_gender_male
};

class t_hero : public t_stack_with_backpack
{
public:
	t_hero();
	t_hero(t_default_hero const& hero, t_town_type alignment);
	t_hero(t_hero_carryover_data const& data);

	virtual ~t_hero();

	virtual bool                               add(t_artifact const& artifact, bool equip_it);
	virtual float                              ai_value() const;
	virtual float                              ai_value(t_creature_array const* army) const;
	virtual i32                                ai_get_total_defense() const;
	virtual i32                                ai_get_total_offense() const;
	virtual bool                               can_add(t_creature_type type) const;
	virtual bool                               can_add(t_creature_stack const& stack) const;
	virtual bool                               can_cast(t_spell spell) const;
	virtual t_counted_ptr<t_creature_stack>    clone() const;
	virtual i32                                compute_scouting_range() const;
	virtual t_town_type                        get_alignment() const
	{
		return m_alignment;
	}
	virtual t_cached_ptr<t_adv_actor_model>    get_adv_model() const;
	virtual t_skill_mastery                    get_anti_stealth_level() const;
	virtual i32                                get_army_move_bonus(bool at_sea) const;
	virtual i32                                get_army_move_cost(t_terrain_type terrain) const;
	virtual float                              get_army_move_multiplier(bool at_sea) const;
	virtual t_artifact const&                  get_artifact(t_artifact_slot slot) const
	{
		return m_artifacts[slot];
	}
	virtual t_cached_ptr<t_combat_actor_model> get_combat_model(double scale) const;
	virtual i32                                get_combat_movement() const;
	virtual t_hero const*                      get_const_hero() const;
	virtual i32                                get_damage_high() const;
	virtual i32                                get_damage_low() const;
	virtual float                              get_defense_basic(bool ranged) const;
	virtual float                              get_defense_bonus(bool ranged) const;
	virtual float                              get_defense_reduction(bool ranged) const;
	virtual i32                                get_experience_value(i32 count) const;
	virtual i32                                get_hit_points() const;
	virtual void                               get_income(i32 day, t_material_array& result) const;
	virtual i32                                get_leadership_luck_bonus() const;
	virtual i32                                get_leadership_morale_bonus() const;
	virtual i32                                get_luck() const;
	virtual i32                                get_maximum_spell_points() const;
	virtual t_missile_type                     get_missile_type() const;
	virtual i32                                get_morale(t_creature_array const& army) const;
	virtual std::string                        get_name(bool with_article, i32 count = k_whole_stack) const;
	virtual i32                                get_number() const;
	virtual float                              get_offense(bool ranged) const;
	virtual t_cached_ptr<t_bitmap_layer>       get_portrait(i32 size, bool as_living) const;
	virtual std::string                        get_right_click_text() const;
	virtual i32                                get_shots() const;
	virtual t_skill_mastery                    get_skill(t_skill_type skill) const;
	virtual t_cached_ptr<t_sound>              get_sound(t_adv_actor_action_id action);
	virtual i32                                get_speed() const;
	virtual i32                                get_spell_cost(t_spell spell) const;
	virtual i32                                get_spell_points() const;
	virtual i32                                get_spell_power(t_spell spell, t_abstract_grail_data_source const& grail_data,
                                                            i32 number) const;
	virtual t_skill_mastery                    get_stealth_level() const;
	virtual i32                                get_stoning_chance() const;
	virtual i32                                get_tactics_defense_bonus(bool at_sea) const;
	virtual i32                                get_tactics_move_bonus(bool at_sea) const;
	virtual i32                                get_tactics_offense_bonus(bool at_sea) const;
	virtual i32                                get_tactics_speed_bonus(bool at_sea) const;
	virtual i32                                get_wounds() const;
	virtual bool                               has_ability(t_creature_ability ability) const;
	virtual bool                               is_active() const;
	virtual bool                               is_dead() const;
	virtual bool                               is_native_terrain(t_terrain_type terrain) const;
	virtual bool                               knows_spell(t_spell spell) const;
	virtual void                               learn_spells(t_town const* town);
	virtual bool                               preplacement(t_adventure_map& map, i32 pass, t_player* player);
	virtual void                               process_new_day(t_player* player, bool creatures_grow, t_creature_array* army,
                                                            i32 day);
	virtual bool                               read(std::streambuf& stream);
	virtual bool                               read_from_map(std::streambuf& stream);
	virtual void                               read_postplacement(t_adventure_map& map);
	virtual void                               redistribute_artifacts(t_creature_array& army, t_artifact_list& artifacts);
	virtual bool                               write(std::streambuf& stream) const;

	virtual float ai_value_including_dead() const;
	virtual bool  is_imprisoned() const
	{
		return m_is_imprisoned;
	}
	virtual bool  learn_spell(t_spell spell);
	virtual bool  process_continuous_events(t_adventure_map& map, t_creature_array* army, t_player* player,
                                         t_adv_map_point const* location);
	virtual bool  process_timed_events(t_adventure_map& map, t_creature_array* army, t_player* player,
                                    t_adv_map_point const* location, bool new_day);
	virtual bool  process_triggerable_events(t_adventure_map& map, std::string const& name, t_creature_array* army,
                                          t_player* player, t_adv_map_point const* location);

	bool        accept(t_artifact_effect_visitor& visitor) const;
	void        add_book_spell(t_spell spell) // the hero can cast it with the skill for it
	{
		m_book_spells.set(spell);
	}
	void add_diploma(i32 university, i32 index, t_skill const& skill)
	{
		m_university_diplomas[university].skills[index] = skill;
	}
	// With a player and a map the hero may choose skills for the levels that it reaches.
	void add_experience(i32 experience, t_adventure_map const* map = NULL, t_player* player = NULL,
                     t_adventure_frame* frame = NULL)
	{
		m_experience += experience;
		if (frame != NULL && player != NULL && map != NULL)
			check_level(*map, frame, player);
	}
	i32         add_experience_level(); // returns the experience that the hero got for it
	void        add_primary_skill(std::vector<t_skill>& choices, t_adventure_map const& map, bool* chosen) const;
	void        add_scroll_spell(t_spell spell) // the hero can cast it without a skill
	{
		m_scroll_spells.set(spell);
	}
	i32         ai_get_total_offense(t_offense_type type) const;
	void        ai_start_turn(t_creature_array const* army);
	bool        can_add_experience(t_player* player) const; // not above the highest level of the map
	bool        can_learn(t_skill const& skill) const;
	bool        can_learn(t_spell spell) const;
	void        check_level(t_adventure_map const& map, t_adventure_frame* frame, t_player* player);
	void        check_level(t_adventure_map const& map, t_window* window, t_adventure_frame* frame, t_player* player);
	void        clear_nobility_town();
	void        derandomize(t_adventure_map& map, t_player* player);
	bool        equip(t_artifact const& artifact);
	bool        equip(t_artifact const& artifact, t_artifact_slot slot);
	void        execute_script(t_hero_scriptable_event event_type, t_script_context_hero const& context);
	std::string get_accusative_pronoun() const;
	std::string get_biography() const
	{
		return m_biography;
	}
	i32 get_portrait_id() const
	{
		return m_portrait_id;
	}
	t_hero_class get_class() const
	{
		return m_hero_class;
	}
	std::string get_class_description() const;
	std::string get_class_name() const;
	i32         get_damage_high(i32 level) const;
	i32         get_damage_low(i32 level) const;
	static i32  get_experience(i32 level); // that a hero of the level has
	static i32  get_level(i32 experience); // that belongs to the experience
	i32         get_experience() const
	{
		return m_experience;
	}
	i32  get_experience_needed_for_next_level() const;
	i32  get_hit_points(i32 level) const;
	bool in_spellbook(t_spell spell) const
	{
		return m_spellbook[spell];
	}
	i32 get_level() const
	{
		return m_level;
	}
	virtual i32 get_magic_resistance(i32 percentage, t_spell spell) const;
	bool        get_max_experience_flag() const
	{
		return m_max_experience_flag;
	}
	i32 get_nobility_priority() const
	{
		return m_nobility_priority;
	}
	t_university_diploma const* get_diploma(i32 university) const // NULL if the hero has learned nothing there
	{
		t_university_diploma_array::const_iterator diploma;

		diploma = m_university_diplomas.find(university);
		if (diploma == m_university_diplomas.end())
			return NULL;
		return &diploma->second;
	}
	t_counted_ptr<t_abstract_town> get_nobility_town() const // that the hero governs
	{
		return m_nobility_town;
	}
	i32 get_biography_id() const
	{
		return m_biography_id;
	}
	std::string          get_possessive_pronoun() const;
	i32                  get_primary_skill_count() const;
	std::vector<t_skill> get_primary_skills() const;
	std::string          get_pronoun() const;
	std::string          get_reflexive_pronoun() const;
	i32                  get_resurrection_cost() const;
	std::vector<t_skill> get_skill_choices(t_adventure_map const& map);
	i32                  get_skill_power(t_skill const& skill) const;
	i32                  get_skill_power(t_skill_type skill) const;
	std::vector<t_skill> get_skills() const;
	i32                  get_sphinx_count() const
	{
		return m_sphinx_count;
	}
	void visit_sphinx()
	{
		m_sphinx_count++;
	}
	std::vector<t_skill> get_upgradable_skills() const;
	i32                  get_well_recharge_level() const
	{
		return m_well_recharge_level;
	}
	bool has_visited(i32 number) const;
	bool has_visited(t_single_use_object const& object) const;
	bool is_male() const
	{
		assert(m_gender != k_gender_unknown);
		return m_gender == k_gender_male;
	}
	void       learn_all_spells_cheat();
	void       learn_skill(t_skill const& skill);
	void       learn_skill(t_skill const& skill, t_player* player); // tells the player about a new class
	void       learn_skill(t_skill const& skill, t_player* player, bool update);
	bool       mark_eluded(t_army const& army); // false if the hero has eluded the army before
	bool       was_eluded(t_army const& army) const;
	void       lower_nobility_priority();
	void       raise_nobility_priority();
	t_artifact remove(t_artifact_slot slot)
	{
		t_artifact result = m_artifacts[slot];

		m_artifacts[slot] = t_artifact();
		update_artifact_spells();
		return result;
	}
	void set_built_in_events(t_counted_ptr<t_ownable_built_in_event> const (&events)[k_hero_scriptable_event_count]);
	void set_class(t_hero_class new_class);
	void set_dead(bool is_dead);
	void set_imprisoned(bool is_imprisoned)
	{
		m_is_imprisoned = is_imprisoned;
	}
	void set_max_experience_flag()
	{
		m_max_experience_flag = true;
	}
	void set_nobility_town(t_abstract_town* town);
	void set_spell_points(i32 spell_points)
	{
		m_spell_points = spell_points;
	}
	void set_visited(i32 number, bool visited);
	void set_visited(t_single_use_object const& object, bool visited);
	void set_well_recharge_level(i32 level)
	{
		m_well_recharge_level = level;
	}
	void set_wounds(i32 wounds)
	{
		m_wounds = wounds;
	}
	void store(t_hero_carryover_data& data) const;
	void take_continuous_events(std::vector<t_counted_ptr<t_ownable_continuous_event> >& events); // swaps them
	void take_timed_events(std::vector<t_counted_ptr<t_ownable_timed_event> >& events);
	void take_triggerable_events(std::vector<t_counted_ptr<t_ownable_triggerable_event> >& events);
	bool update_class();
	bool update_class(t_player* player); // tells the player about it
	bool uses_spellcaster_model() const
	{
		return m_uses_spellcaster_model;
	}
	void visit_town(t_abstract_town* town, t_creature_array const& army);
	bool was_named_by_map() const
	{
		return m_named_by_map;
	}

protected:
	static t_level_map_point_2d const k_nobility_town_position_none;
	static t_level_map_point_2d const k_nobility_town_position_not_in_use;

	t_skill choose_skill(std::vector<t_skill> const& choices) const;
	void    do_summoning(t_creature_array& army);
	void    initialize();
	void    initialize(t_adventure_map& map, t_default_hero const& hero);
	void    update_artifact_spells();

private:
	bool read_ai_importance_from_map(std::streambuf& stream, i32 version);
	bool read_artifacts_from_map(std::streambuf& stream, i32 version);
	bool read_bonuses_from_map(std::streambuf& stream, i32 version);
	bool read_built_in_events_from_map(std::streambuf& stream, i32 version);
	bool read_continuous_events_from_map(std::streambuf& stream, i32 version);
	bool read_events(std::streambuf& stream, i32 version);
	bool read_gender_from_map(std::streambuf& stream);
	bool read_hero_class_from_map(std::streambuf& stream);
	bool read_level_from_map(std::streambuf& stream, i32 version);
	bool read_name_from_map(std::streambuf& stream, i32 version);
	bool read_portrait_id_from_map(std::streambuf& stream);
	bool read_spellbook_from_map(std::streambuf& stream, i32 version);
	bool read_timed_events_from_map(std::streambuf& stream, i32 version);
	bool read_triggerable_events_from_map(std::streambuf& stream, i32 version);
	bool write_events(std::streambuf& stream) const;

	// Never read: always -1. Only ai_start_turn() sets it, which nobody calls.
	i32                                                     m_ai_player_number;
	i32                                                     m_ai_spell_offense; // always 0 or -1, nothing computes it
	i32                                                     m_ai_importance;
	t_town_type                                             m_alignment;
	t_artifact                                              m_artifacts[k_artifact_slot_hero_count]; // what the hero wears
	std::string                                             m_biography;
	i32                                                     m_biography_id;
	std::bitset<k_spell_count>                              m_book_spells; // of the books that the hero wears
	t_counted_ptr<t_ownable_built_in_event>                 m_built_in_events[k_hero_scriptable_event_count];
	std::vector<t_counted_ptr<t_ownable_continuous_event> > m_continuous_events;
	std::string                                             m_custom_model_name; // without a file of this name: like others of the town
	std::string                                             m_custom_ranged_model_name;
	bool                                                    m_dead;
	std::set<i32>                                           m_eluded_armies;
	i32                                                     m_experience;
	t_gender                                                m_gender;
	t_hero_class                                            m_hero_class;
	t_artifact                                              m_hero_class_ability;
	bool                                                    m_is_imprisoned;
	i32                                                     m_last_toughness_offer; // the level at which the hero could last choose that skill
	i32                                                     m_level;
	bool                                                    m_max_experience_flag; // the player knows about it
	std::string                                             m_name;
	bool                                                    m_named_by_map;
	i32                                                     m_nobility_priority;
	t_counted_ptr<t_abstract_town>                          m_nobility_town;
	u32                                            m_nobility_town_id;                // while a saved game is read
	t_level_map_point_2d                                    m_nobility_town_location; // the same in older games
	i32                                                     m_portrait_id;
	std::bitset<k_spell_count>                              m_scroll_spells; // of the scrolls that the hero wears
	t_skill_mastery                                         m_skills[k_skill_type_count];
	std::bitset<k_spell_count>                              m_spellbook;
	i32                                                     m_spell_points;
	i32                                                     m_summoning_points;
	i32                                                     m_sphinx_count;
	std::vector<t_counted_ptr<t_ownable_timed_event> >      m_timed_events;
	std::vector<t_counted_ptr<t_ownable_triggerable_event> > m_triggerable_events;
	t_university_diploma_array                               m_university_diplomas;
	bool                                                     m_uses_spellcaster_model;
	t_bool_vector                                            m_visited; // by the numbers of the single use objects
	// The spell points that wells have given today, in percent of the maximum.
	i32                                                      m_well_recharge_level;
	i32                                                      m_wounds;
};

#endif
