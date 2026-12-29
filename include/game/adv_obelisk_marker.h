// The object of the map editor for a cell that obelisks lead to. The game keeps only
// its cell and its radius.
//
// Evidence: the debug build has get_color in front of t_adventure_map::add_obelisk_marker. So this
// class was read before adventure_map.h, which only a header of its own explains. The
// name of the header is ours.
#ifndef ADV_OBELISK_MARKER_H
#define ADV_OBELISK_MARKER_H

#include <streambuf>
#include <string>

#include "adv_map_point.h"
#include "obelisk_color.h"
#include "owned_adv_object.h"

class t_adventure_map;
class t_progress_handler;

class t_adv_obelisk_marker : public t_stationary_adventure_object
{
public:
	t_adv_obelisk_marker(std::string const& model_name)
		: t_stationary_adventure_object(model_name), m_radius(0)
	{
	}

	t_obelisk_color get_color() const
	{
		return static_cast<t_obelisk_color>(get_major_subtype());
	}

	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);

private:
	unsigned short m_radius;
}; // SIZE(t_adv_obelisk_marker, 0x5c)

#endif
