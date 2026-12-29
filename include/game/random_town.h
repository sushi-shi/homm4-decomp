// A town of the map whose alignment is chosen when the game begins. It makes the town
// that then takes its place.
//
// Evidence: the names of the functions are those of the debug map; the names of
// the members are ours.
#ifndef RANDOM_TOWN_H
#define RANDOM_TOWN_H

#include "abstract_town.h"
#include "counted_ptr.h"
#include "linkage_data.h"
#include "skill_set.h"

class t_town;

class t_random_town : public t_abstract_town
{
public:
	t_random_town(std::string const& model_name);

	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool preplacement(t_adventure_map& map, int pass);
	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);

private:
	bool                  m_has_custom_buildings;
	bool                  m_has_custom_garrison;
	bool                  m_has_custom_school_skills;
	t_linkage_data        m_linkage_data; // whose alignment the town gets
	t_skill_set           m_potential_skills;
	t_skill_set           m_required_skills;
	t_counted_ptr<t_town> m_town;
}; // SIZE(t_random_town, 0x160)

#endif
