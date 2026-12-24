// What a campaign keeps from one of its maps for the next: heroes, artifacts and scores.
#ifndef CARRYOVER_DATA_H
#define CARRYOVER_DATA_H

#include <vector>

#include "artifact_type.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "player_color.h"

class t_carryover_artifact;
class t_hero_carryover_data;
struct t_scenario_score;

// Evidence: the constructor, a copy of which stands in create_carryover_data (0x005aa580), gives the size 0x1008 and the
// places. The debug map has the names of the class and of its functions.
class t_carryover_data : public t_counted_object
{
private:
	std::vector<t_carryover_artifact>                   m_artifacts[k_artifact_type_count];
	std::vector< t_counted_ptr<t_hero_carryover_data> > m_heroes[k_player_color_count];
	std::vector< t_counted_ptr<t_hero_carryover_data> > m_human_heroes;
	std::vector<t_scenario_score>                       m_scenario_scores;
};

#endif
