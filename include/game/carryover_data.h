// What a campaign keeps from one of its maps for the next: heroes, artifacts and scores.
#ifndef CARRYOVER_DATA_H
#define CARRYOVER_DATA_H

#include <assert.h>
#include <streambuf>
#include <vector>

#include "artifact.h"
#include "artifact_set.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "player_color.h"

class t_hero_carryover_data;

// Evidence: operator= (0x005bc550) copies a t_artifact and get_player_color (0x005bb990) returns what follows it.
class t_carryover_artifact : public t_artifact
{
public:
	t_carryover_artifact()
		: m_player_color(k_player_gray)
	{
	}
	t_carryover_artifact(t_artifact const& artifact, t_player_color player_color = k_player_gray)
		: t_artifact(artifact), m_player_color(player_color)
	{
	}

	t_player_color get_player_color() const;
	bool           read(std::streambuf& stream);
	bool           write(std::streambuf& stream) const;

private:
	t_player_color m_player_color;
};

struct t_scenario_score
{
	int score;
	int days;
};

// Evidence: the constructor, a copy of which stands in create_carryover_data (0x005aa580), gives the size 0x1008 and the
// places. The debug map has the names of the class and of its functions.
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
	bool append(std::streambuf& stream); // adds what another campaign has kept
	void distribute_human_heroes();
	t_scenario_score get_scenario_score(int scenario_num) const
	{
		assert(scenario_num >= 0 && scenario_num < m_scenario_scores.size());
		return m_scenario_scores[scenario_num];
	}
	int get_scenario_score_count() const
	{
		return m_scenario_scores.size();
	}
	std::vector<t_carryover_artifact> retrieve_artifacts(t_artifact_set const& artifacts);
	// The hero is no longer there afterwards; 0 if there is none.
	t_counted_ptr<t_hero_carryover_data> retrieve_most_powerful_hero(t_player_color color);
	t_counted_ptr<t_hero_carryover_data> retrieve_most_powerful_hero_for_human();
	t_counted_ptr<t_hero_carryover_data> retrieve_named_hero(std::string const& name);
	bool                              read(std::streambuf& stream);
	void                              take_artifacts_from_heroes(t_artifact_set const& artifacts);
	bool                              write(std::streambuf& stream) const;
	bool                              write_without_scores(std::streambuf& stream) const;

private:
	void add(t_carryover_artifact const& artifact)
	{
		m_artifacts[artifact.get_icon()].push_back(artifact);
	}
	void clear()
	{
		int i;

		for (i = 0; i < k_artifact_type_count; i++)
			m_artifacts[i].clear();
		m_scenario_scores.clear();
		for (i = 0; i < k_max_players; i++)
			m_heroes[i].clear();
		m_human_heroes.clear();
	}
	bool write(std::streambuf& stream, bool with_scores) const;

	std::vector<t_carryover_artifact>                   m_artifacts[k_artifact_type_count];
	std::vector< t_counted_ptr<t_hero_carryover_data> > m_heroes[k_max_players];
	std::vector< t_counted_ptr<t_hero_carryover_data> > m_human_heroes;
	std::vector<t_scenario_score>                       m_scenario_scores;
};

#endif
