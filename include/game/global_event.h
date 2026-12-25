// The events of the map as a whole.
#ifndef GLOBAL_EVENT_H
#define GLOBAL_EVENT_H

#include <bitset>
#include <string>

#include "continuous_event.h"
#include "discrete_event.h"
#include "player_color.h"
#include "timed_event.h"
#include "triggerable_event.h"

class t_player;

// The part of an event that says for which players it happens.
class t_global_player_filtered_event
{
public:
	bool ownership_test(t_player const* player) const;

protected:
	t_global_player_filtered_event()
	{
		m_human_players = true;
		m_computer_players = true;
		m_players.set();
	}
	~t_global_player_filtered_event()
	{
	}

	bool read(std::streambuf& stream, int version);
	bool read_from_map(std::streambuf& stream, int map_format_version);
	bool write(std::streambuf& stream) const;

private:
	std::bitset<k_max_players> m_players; // by color
	bool                       m_human_players;
	bool                       m_computer_players;
}; // SIZE(t_global_player_filtered_event, 0x8)

class t_global_timed_event : public t_timed_event, public t_global_player_filtered_event
{
public:
	bool read(std::streambuf& stream, int version);
	bool read_from_map(std::streambuf& stream);
	bool write(std::streambuf& stream) const;
}; // SIZE(t_global_timed_event, 0x48)

class t_global_triggerable_event : public t_triggerable_event
{
public:
	bool read(std::streambuf& stream, int version)
	{
		return t_triggerable_event::read(stream, version);
	}
	bool read_from_map(std::streambuf& stream);
	bool write(std::streambuf& stream) const
	{
		return t_triggerable_event::write(stream);
	}
}; // SIZE(t_global_triggerable_event, 0x48)

class t_global_continuous_event : public t_continuous_event
{
public:
	bool read(std::streambuf& stream, int version)
	{
		return t_continuous_event::read(stream, version);
	}
	bool read_from_map(std::streambuf& stream);
	bool write(std::streambuf& stream) const
	{
		return t_continuous_event::write(stream);
	}
}; // SIZE(t_global_continuous_event, 0x1c)

// Happens when an army comes to the object on the map that names it.
class t_global_placed_event : public t_discrete_event, public t_global_player_filtered_event
{
public:
	std::string const& get_name() const
	{
		return m_name;
	}
	bool read(std::streambuf& stream, int version);
	bool read_from_map(std::streambuf& stream);
	bool write(std::streambuf& stream) const;

private:
	std::string m_name;
}; // SIZE(t_global_placed_event, 0x50)

#endif
