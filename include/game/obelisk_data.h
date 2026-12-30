// What the obelisks of one color lead to, and how many of them a player has to visit.
#ifndef OBELISK_DATA_H
#define OBELISK_DATA_H

#include <streambuf>
#include <vector>

#include "fixed_ints.h"
#include "counted_ptr.h"
#include "obelisk_color.h"

class t_obelisk_reward;

class t_obelisk_data
{
public:
	t_obelisk_data();

	u16 get_needed_count() const
	{
		return m_needed_count;
	}
	std::vector<t_counted_ptr<t_obelisk_reward> > const& get_reward_list() const
	{
		return m_reward_list;
	}
	bool read(t_obelisk_color color, std::streambuf& stream, i32 saved_game_version);
	bool read_from_map(t_obelisk_color color, std::streambuf& stream, i32 map_format_version);
	bool write(std::streambuf& stream) const;

private:
	void clear_needed_count();
	void set_reward_list_to_defaults(t_obelisk_color color);

	u16                                m_needed_count; // 65535 for all
	std::vector<t_counted_ptr<t_obelisk_reward> > m_reward_list;
};

#endif
