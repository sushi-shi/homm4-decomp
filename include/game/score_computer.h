// The score at the end of a map, and the creature that stands for a score among the best games.
#ifndef SCORE_COMPUTER_H
#define SCORE_COMPUTER_H

#include <string>

#include "creature_type.h"

class t_adventure_map;
class t_hero;
class t_player;

// What a player reached on a map, and the points for it.
struct t_final_scores
{
	int             army_score;
	int             artifact_score;
	int             artifact_count;
	int             battle_score;
	int             battles_won;
	t_creature_type rank_creature;
	int             days;
	int             exploration_score;
	int             total_score;
	std::string     hero_name; // of the strongest hero
	t_player*       human_player;
	int             hero_score;
	int             map_difficulty_percent;
	float           explored_fraction; // 1 for all of the map
	int             player_difficulty_percent;
	int             quest_score;
	int             quests_completed;
	std::string     rank_name;
	int             resource_value; // in gold: what is left beyond the first budget, materials at half their value
	t_hero const*   strongest_hero;
	int             time_score;
	int             total_army_value; // in gold, without the heroes
	int             town_count;
	int             town_score;
	int             wealth_score;
}; // SIZE(t_final_scores, 0x7c)

// For all players of the team together. A cheater gets no points.
void calculate_scores(t_adventure_map const& map, int team, t_final_scores& scores);

// The creature that stands for this score, by its value among all creatures.
// max_score gives the best one.
t_creature_type get_rank_creature(int score, int max_score);

// The scores that give the best creature.
int const k_max_scenario_score = 1000;
int const k_max_campaign_score = 5000;

#endif
