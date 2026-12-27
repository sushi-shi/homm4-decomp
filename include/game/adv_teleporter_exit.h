// The place where an army arrives that has gone through a teleporter of the same type, 1 to 6.
#ifndef ADV_TELEPORTER_EXIT_H
#define ADV_TELEPORTER_EXIT_H

#include <string>

#include "fixed_ints.h"
#include "gateway_base.h"

class t_adv_teleporter_exit : public t_gateway_base
{
public:
	t_adv_teleporter_exit(std::string const& model_name);

	i32 get_teleporter_type() const
	{
		return get_major_subtype();
	}

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                               t_adventure_frame* frame);
	virtual void destroy();
	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
};

#endif
