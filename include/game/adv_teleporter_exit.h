// The place where an army arrives that has gone through a teleporter of the same type, 1 to 6.
//
// Evidence: the debug map has the class.
#ifndef ADV_TELEPORTER_EXIT_H
#define ADV_TELEPORTER_EXIT_H

#include <string>

#include "gateway_base.h"

class t_adv_teleporter_exit : public t_gateway_base
{
public:
	t_adv_teleporter_exit(std::string const& model_name);

	int get_teleporter_type() const
	{
		return get_major_subtype();
	}

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                              t_adventure_frame* frame);
	virtual void destroy();
	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
}; // SIZE(t_adv_teleporter_exit, 0x68)

#endif
