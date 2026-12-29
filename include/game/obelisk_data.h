// What the obelisks of one color lead to, and how many of them a player has to visit.
//
// Evidence: read_from_map (0x007c6340) and write of the class have the two members; the debug map
// has the names of the functions, the names of the members are ours.
#ifndef OBELISK_DATA_H
#define OBELISK_DATA_H

#include <streambuf>
#include <vector>

#include "counted_ptr.h"
#include "obelisk_color.h"

class t_obelisk_reward;

class t_obelisk_data
{
public:
	t_obelisk_data();

	unsigned short get_needed_count() const
	{
		return m_needed_count;
	}
	std::vector<t_counted_ptr<t_obelisk_reward> > const& get_reward_list() const
	{
		return m_reward_list;
	}
	bool read(t_obelisk_color color, std::streambuf& stream, int saved_game_version);
	bool read_from_map(t_obelisk_color color, std::streambuf& stream, int map_format_version);
	bool write(std::streambuf& stream) const;

private:
	void clear_needed_count();
	void set_reward_list_to_defaults(t_obelisk_color color);

	unsigned short                                m_needed_count; // 65535 for all
	std::vector<t_counted_ptr<t_obelisk_reward> > m_reward_list;
}; // SIZE(t_obelisk_data, 0x14)

#endif
