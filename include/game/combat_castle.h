// The walls, towers and gates of a town's castle on the battlefield.
#ifndef COMBAT_CASTLE_H
#define COMBAT_CASTLE_H

#include <streambuf>
#include <string>
#include <vector>

#include "map_point_2d.h"

struct t_combat_castle_item
{
	std::string    model_name;
	t_map_point_2d position;
};

class t_combat_castle
{
public:
	std::vector<t_combat_castle_item> const& get_objects() const
	{
		return m_items;
	}

	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;

private:
	std::vector<t_combat_castle_item> m_items;
};

inline bool read(std::streambuf& stream, t_combat_castle& castle)
{
	return castle.read(stream);
}

#endif
