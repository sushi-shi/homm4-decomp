// Moves a missile from the creature to its target.
#ifndef MOVE_MISSILE_H
#define MOVE_MISSILE_H

#include "fixed_ints.h"
#include "counted_animation.h"
#include "counted_idle_processor.h"
#include "counted_ptr.h"
#include "handler.h"
#include "map_point_3d.h"

class t_combat_actor;
class t_combat_creature;

class t_move_missile : public t_counted_idle_processor, public t_counted_animation
{
public:
	t_move_missile(t_combat_actor& missile, t_combat_creature& creature, t_map_point_3d const& end, bool is_arcing,
                t_handler_2<t_counted_ptr<t_combat_creature>, t_map_point_2d> handler);

	virtual void on_idle();

protected:
	t_counted_ptr<t_combat_creature>                              m_creature; // that shoots
	u32                                                 m_frame_delay;
	t_map_point_3d                                                m_offset; // of the end from the start
	i32                                                           m_distance;
	i32                                                           m_distance_left;
	t_handler_2<t_counted_ptr<t_combat_creature>, t_map_point_2d> m_handler; // is called at the end
	bool                                                          m_is_arcing;
	u32                                                 m_last_frame_time;
	t_combat_actor&                                               m_missile;
	i32                                                           m_speed;
	t_map_point_3d                                                m_remainder; // of the last step, times the distance
	// Of an arcing missile: after k of its n steps it is 2 * k * (n - k) above the straight way,
	// and each step adds 4 less than the one before. With four steps:
	//
	//     above      0     6     8     6     0
	//                            o
	//                      o           o
	//                o                       o
	//     step           +6    +2    -2    -6
	i32                                                           m_rise;      // of an arcing missile with the next step
	t_map_point_3d                                                m_end;
};

#endif
