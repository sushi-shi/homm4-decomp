// What a campaign keeps from one of its maps for the next: heroes, artifacts and scores.
#ifndef CARRYOVER_DATA_H
#define CARRYOVER_DATA_H

#include <algorithm>
#include <assert.h>
#include <bitset>
#include <streambuf>
#include <string>
#include <vector>

#include "artifact.h"
#include "artifact_set.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "hero_class.h"
#include "player_color.h"
#include "skill.h"
#include "spell.h"
#include "stat_type.h"
#include "town_type.h"

// Evidence: operator= (0x005bc550) copies a t_artifact and get_player_color (0x005bb990)
// returns what follows it.
class t_carryover_artifact : public t_artifact
{
public:
	t_carryover_artifact();
	t_carryover_artifact(t_artifact const& artifact, t_player_color player_color = k_player_gray);

	t_player_color get_player_color() const;
	bool           read(std::streambuf& stream);
	bool           write(std::streambuf& stream) const;

private:
	t_player_color m_player_color;
}; // SIZE(t_carryover_artifact, 0x60)

struct t_scenario_score
{
	int score;
	int days;
}; // SIZE(t_scenario_score, 0x8)

// A hero between two maps of a campaign.
//
// Evidence: t_hero::store() and the constructor of t_hero that takes it fix the members; the debug
// map has the names of the functions, and the path of this file for their assertions.
class t_hero_carryover_data : public t_counted_object
{
public:
	t_hero_carryover_data();

	bool read(std::streambuf& stream, int forced_version); // the file's own version counts if it is negative
	bool write(std::streambuf& stream) const;

	t_town_type get_alignment() const
	{
		return m_alignment;
	}
	t_artifact const& get_artifact(t_artifact_slot slot) const
	{
		assert(slot >= 0 && slot < k_artifact_slot_hero_count);
		return m_artifacts[slot];
	}
	std::vector<t_artifact> const& get_backpack() const
	{
		return m_backpack;
	}
	std::string const& get_biography() const
	{
		return m_biography;
	}
	int get_biography_id() const
	{
		return m_biography_id;
	}
	int get_bonus(t_stat_type stat_type) const
	{
		assert(stat_type >= 0 && stat_type < k_stat_type_count);
		return m_bonuses[stat_type];
	}
	int get_experience() const
	{
		return m_experience;
	}
	t_hero_class get_class() const
	{
		return m_hero_class;
	}
	t_skill_mastery get_mastery(t_skill_type skill) const
	{
		assert(skill >= 0 && skill < k_skill_type_count);
		return m_skills[skill];
	}
	std::string const& get_name() const
	{
		return m_name;
	}
	t_player_color get_player_color() const
	{
		return m_player_color;
	}
	int get_portrait_id() const
	{
		return m_portrait_id;
	}
	std::bitset<k_spell_count> const& get_spellbook() const
	{
		return m_spellbook;
	}
	bool is_male() const
	{
		return m_is_male;
	}
	bool is_named_by_map() const
	{
		return m_named_by_map;
	}
	void set_alignment(t_town_type new_alignment)
	{
		assert(new_alignment >= 0 && new_alignment < k_town_type_count);
		m_alignment = new_alignment;
	}
	void set_artifact(t_artifact_slot slot, t_artifact const& artifact)
	{
		assert(slot >= 0 && slot < k_artifact_slot_hero_count);
		m_artifacts[slot] = artifact;
	}
	void set_backpack(std::vector<t_artifact> const& backpack)
	{
		m_backpack = backpack;
	}
	void set_biography(std::string const& biography)
	{
		m_biography = biography;
	}
	void set_biography_id(int biography_id)
	{
		m_biography_id = biography_id;
	}
	void set_bonuses(int const (&bonuses)[k_stat_type_count])
	{
		std::copy(bonuses, bonuses + k_stat_type_count, m_bonuses);
	}
	void set_experience(int experience)
	{
		m_experience = experience;
	}
	void set_class(t_hero_class new_class)
	{
		assert(new_class >= 0 && new_class < k_hero_class_count);
		m_hero_class = new_class;
	}
	void set_is_male(bool is_male)
	{
		m_is_male = is_male;
	}
	void set_name(std::string const& name)
	{
		m_name = name;
	}
	void set_is_named_by_map(bool is_named_by_map)
	{
		m_named_by_map = is_named_by_map;
	}
	void set_portrait_id(int portrait_id)
	{
		m_portrait_id = portrait_id;
	}
	void set_player_color(t_player_color player_color)
	{
		m_player_color = player_color;
	}
	void set_mastery(t_skill_type skill, t_skill_mastery new_mastery)
	{
		assert(skill >= 0 && skill < k_skill_type_count);
		assert(new_mastery >= k_mastery_none && new_mastery < k_skill_mastery_count);
		m_skills[skill] = new_mastery;
	}
	void set_spellbook(std::bitset<k_spell_count> const& spellbook)
	{
		m_spellbook = spellbook;
	}
	void set_use_spellcaster_model(bool use_spellcaster_model)
	{
		m_use_spellcaster_model = use_spellcaster_model;
	}
	bool use_spellcaster_model() const
	{
		return m_use_spellcaster_model;
	}

private:
	t_town_type                m_alignment;
	t_artifact                 m_artifacts[k_artifact_slot_hero_count];
	std::vector<t_artifact>    m_backpack;
	std::string                m_biography;
	int                        m_biography_id;
	int                        m_bonuses[k_stat_type_count];
	int                        m_experience;
	t_hero_class               m_hero_class;
	bool                       m_is_male;
	std::string                m_name;
	bool                       m_named_by_map;
	t_player_color             m_player_color; // of the player that had the hero
	int                        m_portrait_id;
	t_skill_mastery            m_skills[k_skill_type_count];
	std::bitset<k_spell_count> m_spellbook;
	bool                       m_use_spellcaster_model;
}; // SIZE(t_hero_carryover_data, 0x64c)

// Evidence: the constructor, a copy of which stands in create_carryover_data (0x005aa580), gives
// the size 0x1008 and the places. The debug map has the names of the class and of its functions.
class t_carryover_data : public t_counted_object
{
public:
	t_carryover_data()
	{
	}
	t_carryover_data(t_carryover_data const& other);

	void add(t_artifact const& artifact, t_player_color color);
	void add(t_counted_ptr<t_hero_carryover_data> hero, t_player_color color);
	void add_for_human(t_counted_ptr<t_hero_carryover_data> hero);
	void add_scenario_score(int score, int days)
	{
		t_scenario_score scenario_score;

		scenario_score.score = score;
		scenario_score.days = days;
		m_scenario_scores.push_back(scenario_score);
	}
	bool             append(std::streambuf& stream); // adds what another campaign has kept
	void             distribute_human_heroes();
	t_scenario_score get_scenario_score(int scenario_num) const
	{
		assert(scenario_num >= 0 && scenario_num < m_scenario_scores.size());
		return m_scenario_scores[scenario_num];
	}
	// Dead in retail (never called): only asserts ask.
	int get_scenario_score_count() const
	{
		return m_scenario_scores.size();
	}
	std::vector<t_carryover_artifact> retrieve_artifacts(t_artifact_set const& artifacts);
	// The hero is no longer there afterwards; NULL if there is none.
	t_counted_ptr<t_hero_carryover_data> retrieve_most_powerful_hero(t_player_color color);
	t_counted_ptr<t_hero_carryover_data> retrieve_most_powerful_hero_for_human();
	t_counted_ptr<t_hero_carryover_data> retrieve_named_hero(std::string const& name);
	bool                                 read(std::streambuf& stream);
	void                                 take_artifacts_from_heroes(t_artifact_set const& artifacts);
	bool                                 write(std::streambuf& stream) const;
	bool                                 write_without_scores(std::streambuf& stream) const;

private:
	void add(t_carryover_artifact const& artifact);
	bool write(std::streambuf& stream, bool with_scores) const;

	std::vector<t_carryover_artifact>                   m_artifacts[k_artifact_type_count];
	std::vector< t_counted_ptr<t_hero_carryover_data> > m_heroes[k_max_players]; // heaps, the most powerful hero first
	std::vector< t_counted_ptr<t_hero_carryover_data> > m_human_heroes;          // the same
	std::vector<t_scenario_score>                       m_scenario_scores;
}; // SIZE(t_carryover_data, 0x1008)

#endif
