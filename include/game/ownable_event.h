// The events of what a player can own. They happen only for some of the players.
#ifndef OWNABLE_EVENT_H
#define OWNABLE_EVENT_H

#include <bitset>

#include "continuous_event.h"
#include "discrete_event.h"
#include "player_color.h"
#include "timed_event.h"
#include "triggerable_event.h"

class t_player;

class t_ownable_event
{
public:
	// Whether the event happens for this owner; 0 is no owner.
	bool ownership_test(t_player const* owner) const;

protected:
	t_ownable_event()
	{
		m_human_players = true;
		m_computer_players = true;
		m_players.set();
	}
	~t_ownable_event()
	{
	}

	bool read(std::streambuf& stream, int version);
	bool read_from_map(std::streambuf& stream, int map_format_version);
	bool write(std::streambuf& stream) const;

private:
	std::bitset<k_player_color_count> m_players; // by color, and the neutral one
	bool                              m_human_players;
	bool                              m_computer_players;
}; // SIZE(t_ownable_event, 0x8)

// What the game itself calls, such as a siege or the capture of a mine.
class t_ownable_built_in_event : public t_discrete_event, public t_ownable_event
{
public:
	bool read(std::streambuf& stream, int version)
	{
		return t_discrete_event::read(stream, version) && t_ownable_event::read(stream, version);
	}
	bool read_from_map(std::streambuf& stream);
	bool write(std::streambuf& stream) const
	{
		return t_discrete_event::write(stream) && t_ownable_event::write(stream);
	}
}; // SIZE(t_ownable_built_in_event, 0x40)

class t_ownable_timed_event : public t_timed_event, public t_ownable_event
{
public:
	t_ownable_timed_event()
		: m_has_executed(false)
	{
	}

	void clear_execution_flag()
	{
		m_has_executed = false;
	}
	bool has_executed() const
	{
		return m_has_executed;
	}
	bool read(std::streambuf& stream, int version);
	bool read_from_map(std::streambuf& stream);
	void set_execution_flag()
	{
		m_has_executed = true;
	}
	bool write(std::streambuf& stream) const;

private:
	bool m_has_executed; // on this day
}; // SIZE(t_ownable_timed_event, 0x4c)

class t_ownable_triggerable_event : public t_triggerable_event, public t_ownable_event
{
public:
	bool read(std::streambuf& stream, int version)
	{
		return t_triggerable_event::read(stream, version) && t_ownable_event::read(stream, version);
	}
	bool read_from_map(std::streambuf& stream);
	bool write(std::streambuf& stream) const
	{
		return t_triggerable_event::write(stream) && t_ownable_event::write(stream);
	}
}; // SIZE(t_ownable_triggerable_event, 0x50)

class t_ownable_continuous_event : public t_continuous_event, public t_ownable_event
{
public:
	t_ownable_continuous_event()
		: m_run_only_during_owners_turn(true)
	{
	}

	bool get_run_only_during_owners_turn() const
	{
		return m_run_only_during_owners_turn;
	}
	bool read(std::streambuf& stream, int version);
	bool read_from_map(std::streambuf& stream);
	void set_run_only_during_owners_turn(bool only_during_owners_turn)
	{
		m_run_only_during_owners_turn = only_during_owners_turn;
	}
	bool write(std::streambuf& stream) const;

private:
	bool m_run_only_during_owners_turn;
}; // SIZE(t_ownable_continuous_event, 0x28)

#endif
