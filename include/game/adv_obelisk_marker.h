// The object of the map editor for a cell that obelisks lead to. The game keeps only
// its cell and its radius.
#ifndef ADV_OBELISK_MARKER_H
#define ADV_OBELISK_MARKER_H

#include <streambuf>
#include <string>

#include "fixed_ints.h"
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
	u16 m_radius;
};

#endif
