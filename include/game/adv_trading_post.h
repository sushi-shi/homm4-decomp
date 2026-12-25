// Materials can be exchanged there as in a marketplace.
//
// Evidence: the debug map has the class.
#ifndef ADV_TRADING_POST_H
#define ADV_TRADING_POST_H

#include <string>

#include "stationary_adventure_object.h"

class t_adv_trading_post : public t_stationary_adventure_object
{
public:
	t_adv_trading_post(std::string const& model_name);

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                              t_adventure_frame* frame);
}; // SIZE(t_adv_trading_post, 0x58)

#endif
