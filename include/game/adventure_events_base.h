// The record of what happens on the adventure map, so that a player can see the
// turns of the others again.
#ifndef ADVENTURE_EVENTS_BASE_H
#define ADVENTURE_EVENTS_BASE_H

#include <streambuf>

#include "fixed_ints.h"
#include "adventure_object.h"
#include "counted_object.h"

class t_adventure_event_playback_base;
class t_adventure_map;
struct t_saved_game_header;

enum t_adventure_event_type : i32
{
	k_adventure_event_mover = 1,
	k_adventure_event_place,
	k_adventure_event_remove,
	k_adventure_event_teleport,
	k_adventure_event_update,
	k_adventure_event_visiblity,
	k_adventure_event_set_action,
	k_adventure_event_set_owner,
	k_adventure_event_spells_effect,
	k_adventure_event_look_trigger,
	k_adventure_event_create_caravan,
	k_adventure_event_destroy_caravan,
	k_adventure_event_update_caravan
};

class t_adventure_event_base : public t_counted_object, public t_adventure_object_memory_cache_refrence
{
public:
	t_adventure_event_base(i32 type);

	virtual void cancel_event();
	virtual void execute_event(t_adventure_map* map, t_saved_game_header const& header);
	virtual bool finished(); // tells the playback
	virtual bool is_valid();
	virtual void pause();
	virtual bool read(std::streambuf& stream, i32 version);
	virtual bool write(std::streambuf& stream);
	virtual void undo_event(t_adventure_map* map, t_saved_game_header const& header);
	virtual void resume();
	virtual void update();

	bool attach_event_to_cache(t_adventure_map* map);
	i32  get_team_turn_on() // the number of the player whose turn it was
	{
		return m_player_number;
	}
	u32 get_event_tick()
	{
		return m_event_tick;
	}
	i32  get_event_type();
	void set_players_turn_on(i32 player_number)
	{
		m_player_number = player_number;
	}
	void set_playback(t_adventure_event_playback_base* playback);
	void set_event_tick(u32 tick)
	{
		m_event_tick = tick;
	}

protected:
	t_adventure_event_playback_base* m_playback;
	u32                     m_event_tick;
	i32                              m_type; // a t_adventure_event_type
	u32                     m_object_id;
	bool                             m_is_finished;
	bool                             m_is_valid;
	i32                              m_player_number;
	u32                              m_end_time; // when the event has been shown long enough
};

#endif
