// The walls, towers and gates of a town's castle on the battlefield.
#ifndef COMBAT_CASTLE_H
#define COMBAT_CASTLE_H

#include <streambuf>
#include <string>
#include <vector>

#include "map_point_2d.h"
#include "resource_traits.h"

struct t_combat_castle_item
{
	std::string    model_name;
	t_map_point_2d position;
}; // SIZE(t_combat_castle_item, 0x18)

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

template <>
class t_resource_traits<t_combat_castle>
{
public:
	static char const prefix[];
	static char const extension[];
};

inline bool read(std::streambuf& stream, t_combat_castle& castle)
{
	return castle.read(stream);
}

#endif
