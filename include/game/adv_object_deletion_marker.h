// A bomb that the map maker lays under objects. A script names it, and what
// stands on its cell goes.
#ifndef ADV_OBJECT_DELETION_MARKER_H
#define ADV_OBJECT_DELETION_MARKER_H

#include <string>

#include "owned_adv_object.h"

class t_adv_object_deletion_marker : public t_stationary_adventure_object
{
public:
	t_adv_object_deletion_marker(std::string const& model_name)
		: t_stationary_adventure_object(model_name)
	{
	}

	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool read_from_map(std::streambuf& stream, t_progress_handler* handler);

private:
	std::string m_name;
}; // SIZE(t_adv_object_deletion_marker, 0x68)

#endif
