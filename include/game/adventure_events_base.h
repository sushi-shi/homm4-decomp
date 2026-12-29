// The record of what happens on the adventure map, so that a player can see the
// turns of the others again.
//
// Evidence: the debug map has the names of the classes and functions, except for pause and resume.
// The members are ours: the map (0x004e3fd0) sets two of them from its event tick and from the
// number of the current player.
#ifndef ADVENTURE_EVENTS_BASE_H
#define ADVENTURE_EVENTS_BASE_H

#include <streambuf>

#include "adventure_object.h"
#include "counted_object.h"

class t_adventure_event_playback_base;
class t_adventure_map;
struct t_saved_game_header;

enum t_adventure_event_type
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
	t_adventure_event_base(int type);

	virtual void cancel_event();
	virtual void execute_event(t_adventure_map* map, t_saved_game_header const& header);
	virtual bool finished(); // tells the playback
	virtual bool is_valid();
	virtual void pause();
	virtual bool read(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream);
	virtual void undo_event(t_adventure_map* map, t_saved_game_header const& header);
	virtual void resume();
	virtual void update();

	bool attach_event_to_cache(t_adventure_map* map);
	int  get_team_turn_on() // the number of the player whose turn it was
	{
		return m_player_number;
	}
	unsigned int get_event_tick()
	{
		return m_event_tick;
	}
	int  get_event_type();
	void set_players_turn_on(int player_number)
	{
		m_player_number = player_number;
	}
	void set_playback(t_adventure_event_playback_base* playback);
	void set_event_tick(unsigned int tick)
	{
		m_event_tick = tick;
	}

protected:
	t_adventure_event_playback_base* m_playback;
	unsigned int                     m_event_tick;
	int                              m_event_type; // a t_adventure_event_type
	unsigned int                     m_global_id;
	bool                             m_is_finished;
	bool                             m_is_valid;
	int                              m_player_number;
	unsigned long                    m_end_time; // when the event has been shown long enough
}; // SIZE(t_adventure_event_base, 0x34)

#endif
