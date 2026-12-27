// The score at the end of a map, and the creature that stands for a score among the best games.
#ifndef SCORE_COMPUTER_H
#define SCORE_COMPUTER_H

#include <string>

#include "fixed_ints.h"
#include "creature_type.h"

class t_adventure_map;
class t_hero;
class t_player;

// What a player reached on a map, and the points for it.
struct t_final_scores
{
	i32             army_score;
	i32             artifact_score;
	i32             artifact_count;
	i32             battle_score;
	i32             battles_won;
	t_creature_type rank_creature;
	i32             days;
	i32             exploration_score;
	i32             total_score;
	std::string     hero_name; // of the strongest hero
	t_player*       human_player;
	i32             hero_score;
	i32             map_difficulty_percent;
	float           explored_fraction; // 1 for all of the map
	i32             player_difficulty_percent;
	i32             quest_score;
	i32             quests_completed;
	std::string     rank_name;
	i32             resource_value; // in gold: what is left beyond the first budget, materials at half their value
	t_hero const*   strongest_hero;
	i32             time_score;
	i32             total_army_value; // in gold, without the heroes
	i32             town_count;
	i32             town_score;
	i32             wealth_score;
};

// For all players of the team together. A cheater gets no points.
void calculate_scores(t_adventure_map const& map, i32 team, t_final_scores& scores);

// The creature that stands for this score, by its value among all creatures.
// max_score gives the best one.
t_creature_type get_rank_creature(i32 score, i32 max_score);

// The scores that give the best creature.
i32 const k_max_scenario_score = 1000;
i32 const k_max_campaign_score = 5000;

#endif
