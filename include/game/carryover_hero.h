// The place on a map where a hero of the map before comes in.
//
// Evidence: the constructor, read_from_map and place() have all members.
#ifndef CARRYOVER_HERO_H
#define CARRYOVER_HERO_H

#include <string>
#include <vector>

#include "counted_ptr.h"
#include "creature_array.h"
#include "hero_carryover_data.h"
#include "hero_scriptable_event.h"
#include "ownable_event.h"
#include "owned_adv_object.h"
#include "player_color.h"

class t_hero;

class t_carryover_hero : public t_stationary_adventure_object
{
public:
	t_carryover_hero(std::string const& model_name);

	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool preplacement(t_adventure_map& map, int pass);
	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);

private:
	t_counted_ptr<t_ownable_built_in_event>                  m_built_in_events[k_hero_scriptable_event_count];
	t_counted_ptr<t_hero_carryover_data>                     m_data; // the hero of that name, once it has been found
	std::vector<t_counted_ptr<t_ownable_continuous_event> >  m_continuous_events;
	std::string                                              m_name; // empty for the most powerful hero that is left
	t_player_color                                           m_owner_color;
	int                                                      m_patrol_radius; // -1 without a limit
	t_patrol_type                                            m_patrol_type;
	std::vector<t_counted_ptr<t_ownable_timed_event> >       m_timed_events;
	std::vector<t_counted_ptr<t_ownable_triggerable_event> > m_triggerable_events;
}; // SIZE(t_carryover_hero, 0xb4)

#endif
