// A ferry takes an army to another place at the same water.
//
// Evidence: the debug map has the class.
#ifndef ADV_FERRY_H
#define ADV_FERRY_H

#include "gateway_base.h"

class t_adventure_path_finder;
struct t_adventure_path_point;

class t_adv_ferry : public t_gateway_base
{
public:
	t_adv_ferry(std::string const& model_name);

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                              t_adventure_frame* frame);
	virtual void destroy();
	virtual void pathing_destination_query(t_adventure_path_point const& point, t_adventure_path_finder& finder) const;
	virtual void place(t_adventure_map& map, t_adv_map_point const& point);
}; // SIZE(t_adv_ferry, 0x68)

#endif
