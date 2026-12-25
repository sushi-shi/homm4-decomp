// Lets a creature walk along a path on the battlefield.
//
// Evidence: 0x007de960 to 0x007defd0. end_move stands alone only in the debug build, Complete has
// it inline.
#ifndef PLAY_COMBAT_WALK_H
#define PLAY_COMBAT_WALK_H

#include "combat_actor_action.h"
#include "combat_path_finder_base.h"
#include "counted_animation.h"
#include "counted_idle_processor.h"
#include "counted_ptr.h"
#include "handler.h"
#include "sound.h"

class t_combat_creature;

class t_play_combat_walk : public t_counted_idle_processor, public t_counted_animation
{
public:
	t_play_combat_walk(t_combat_creature& creature, t_combat_path const& path, t_handler_1<t_combat_creature&> handler);
	virtual ~t_play_combat_walk();

	virtual void on_idle();

protected:
	void         begin_move();
	void         calculate_threshold(t_combat_actor_action_id action);
	void         end_move();
	void         enter_tower();

	t_combat_creature&              m_creature;
	int                             m_animation_distance; // that the pictures show for the whole way
	int                             m_path_distance;      // in parts of a cell
	int                             m_cell_distance;      // that is left to the next cell of the path
	t_handler_1<t_combat_creature&> m_handler;            // is called at the end
	int                             m_step;               // of each picture, times the threshold
	t_combat_path                   m_path;               // from the end to the start
	t_counted_ptr<t_playing_sound>  m_sound;
	int                             m_path_index; // -1 at the end
	int                             m_remainder;  // of the last step
	int                             m_threshold;
	int                             m_walk_count; // how often the pictures of the walk are shown again
}; // SIZE(t_play_combat_walk, 0x8c)

#endif
