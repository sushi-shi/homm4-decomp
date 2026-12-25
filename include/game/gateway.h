// A gateway leads to all others of its color.
//
// Evidence: the debug map has the class.
#ifndef GATEWAY_H
#define GATEWAY_H

#include <string>

#include "gateway_base.h"

class t_gateway : public t_gateway_base
{
public:
	t_gateway(std::string const& model_name);

	int get_gateway_type() const
	{
		return get_major_subtype();
	}

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                              t_adventure_frame* frame);
	virtual void destroy();
	virtual void pathing_destination_query(t_adventure_path_point const& point, t_adventure_path_finder& finder) const;
	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
}; // SIZE(t_gateway, 0x68)

#endif
