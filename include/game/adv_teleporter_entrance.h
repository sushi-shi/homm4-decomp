// An army that enters it comes out at an exit of the same type, 1 to 6.
//
// Evidence: the debug map has the class.
#ifndef ADV_TELEPORTER_ENTRANCE_H
#define ADV_TELEPORTER_ENTRANCE_H

#include <string>

#include "gateway_base.h"

class t_adv_teleporter_entrance : public t_gateway_base
{
public:
	t_adv_teleporter_entrance(std::string const& model_name);

	int get_teleporter_type() const
	{
		return get_major_subtype();
	}

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                              t_adventure_frame* frame);
	virtual void pathing_destination_query(t_adventure_path_point const& point, t_adventure_path_finder& finder) const;
}; // SIZE(t_adv_teleporter_entrance, 0x68)

#endif
