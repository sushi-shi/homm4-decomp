// Moves an army once more along the path that it went in a turn that a player sees again.
#ifndef REPLAY_MOVER_H
#define REPLAY_MOVER_H

#include "army_mover.h"

class t_replay_mover : public t_army_mover
{
public:
	t_replay_mover(t_adventure_map_window* window, t_army* army, t_adventure_path const& path, bool only_today);
	virtual ~t_replay_mover();

protected:
	virtual void activate_trigger();
	virtual void expend_movement(t_adv_map_point const& point, t_direction direction);
	virtual void mark_eluded_armies();
	virtual void on_end();
	virtual void trigger_event();
}; // SIZE(t_replay_mover, 0x104)

#endif
