// A bottle in the ocean holds a message and goes away when it is read.
#ifndef ADV_OCEAN_BOTTLE_H
#define ADV_OCEAN_BOTTLE_H

#include "adv_sign.h"

class t_adv_ocean_bottle : public t_adv_sign
{
public:
	t_adv_ocean_bottle(std::string const& model_name);

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                              t_adventure_frame* frame);
}; // SIZE(t_adv_ocean_bottle, 0x78)

#endif
