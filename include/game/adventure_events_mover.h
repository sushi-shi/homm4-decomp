// An army went along a path.
#ifndef ADVENTURE_EVENTS_MOVER_H
#define ADVENTURE_EVENTS_MOVER_H

#include "adv_map_point.h"
#include "adventure_events_base.h"
#include "adventure_path.h"
#include "counted_ptr.h"
#include "direction.h"

class t_army;
class t_replay_mover;

class t_adventure_event_mover : public t_adventure_event_base
{
public:
	t_adventure_event_mover();
	t_adventure_event_mover(t_army* army, t_adventure_path const& path, bool only_today, t_adv_map_point start);

	virtual void cancel_event();
	virtual void execute_event(t_adventure_map* map, t_saved_game_header const& header);
	virtual void pause();
	virtual bool read(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream);
	virtual void undo_event(t_adventure_map* map, t_saved_game_header const& header);
	virtual void resume();
	virtual void update();

protected:
	void mover_finish();
	void preprocess_path(t_adventure_path const& path, t_level_map_point_2d position);

	bool                          m_only_today; // not in the files of the events; a t_replay_mover makes nothing of it
	t_adventure_path              m_path; // from the destination back to the first step
	t_adv_map_point               m_start;
	// Dead in retail (never read): these three stand in the files of the events only.
	t_adv_map_point               m_destination;
	t_direction                   m_first_direction; // of the path
	t_direction                   m_direction;       // of the army
	t_counted_ptr<t_replay_mover> m_mover;
}; // SIZE(t_adventure_event_mover, 0x78)

#endif
