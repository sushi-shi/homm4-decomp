#include "precompiled.h"

#include "replay_mover.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "adventure_path.h"
#include "army.h"
#include "tile_size.h"

#include "va.h"

VA(0x007fb160, 0x2a1)
t_replay_mover::t_replay_mover(t_adventure_map_window* window, t_army* army, t_adventure_path const& path, bool only_today)
{
	for (int i = path.size() - 1; i >= 0; i--)
		m_path.push_back(path[i]);
	initialize(window, army, only_today, 0, false);
}

VA(0x007fb430, 0x12)
t_replay_mover::~t_replay_mover()
{
}

void t_replay_mover::activate_trigger()
{
}

// Dead in retail (never called): it does not replace
// t_army_mover::expend_movement, which takes a number.
void t_replay_mover::expend_movement(t_adv_map_point const& point, t_direction direction)
{
}

void t_replay_mover::mark_eluded_armies()
{
}

void t_replay_mover::on_end()
{
}

void t_replay_mover::trigger_event()
{
}
