// Lets a creature fly to another place of the battlefield, over the objects that stand in its way.
//
// Evidence: 0x007dd400 to 0x007de770.
#ifndef PLAY_COMBAT_FLIGHT_H
#define PLAY_COMBAT_FLIGHT_H

#include "combat_object_list.h"
#include "counted_animation.h"
#include "counted_idle_processor.h"
#include "counted_ptr.h"
#include "handler.h"
#include "map_point_3d.h"
#include "sound.h"

class t_combat_creature;
class t_stationary_combat_object;

class t_play_combat_flight : public t_counted_idle_processor, public t_counted_animation
{
public:
	t_play_combat_flight(t_combat_creature& creature, t_map_point_3d const& end, t_handler_1<t_combat_creature&> handler);
	virtual ~t_play_combat_flight();

	virtual void on_idle();

protected:
	t_map_point_3d            advance(); // returns the next step
	void                      compute_distances(int frame);
	void                      compute_next_waypoint();
	t_abstract_combat_object* get_tallest_object(t_map_point_2d const& position) const;

	t_combat_creature&                                  m_creature;
	t_handler_1<t_combat_creature&>                     m_handler;     // is called at the end
	t_map_point_3d                                      m_distance;    // to the waypoint, without the signs
	t_map_point_3d                                      m_sign;
	t_map_point_3d                                      m_end;
	int                                                 m_frames_left; // until the waypoint
	t_counted_ptr<t_abstract_combat_object>             m_obstacle;    // at the waypoint
	std::list<t_counted_ptr<t_abstract_combat_object> > m_passed_obstacles;
	t_counted_ptr<t_playing_sound>                      m_sound;
	t_counted_ptr<t_stationary_combat_object>           m_shadow;      // of a creature that flies only by a spell
	t_map_point_3d                                      m_remainder;   // of the last step, times the number of steps
	int                                                 m_steps;
	t_map_point_3d                                      m_waypoint;
}; // SIZE(t_play_combat_flight, 0xb4)

#endif
