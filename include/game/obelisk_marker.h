// A cell of the map that one color of obelisks leads to, and how far from it the
// artifact lies at most.
//
// Evidence: t_adventure_map has a list of them for each color of obelisks; read
// and write have the members.
#ifndef OBELISK_MARKER_H
#define OBELISK_MARKER_H

#include <streambuf>

#include "adv_map_point.h"

class t_obelisk_marker
{
public:
	t_obelisk_marker()
		: m_radius(0)
	{
	}
	t_obelisk_marker(t_level_map_point_2d const& position, unsigned short radius)
		: m_position(position), m_radius(radius)
	{
	}

	t_level_map_point_2d get_location() const
	{
		return m_position;
	}
	unsigned short get_radius() const
	{
		return m_radius;
	}
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;

private:
	t_level_map_point_2d m_position;
	unsigned short       m_radius;
};

#endif
