#include "precompiled.h"

#include "adv_ocean_bottle.h"

#include "object_registration.h"
#include "va.h"

namespace
{
	DATA(0x00a97e74)
	t_object_registration<t_adv_ocean_bottle> const k_registration(k_adv_object_ocean_bottle);
}

VA(0x00467650, 0xc0)
t_adv_ocean_bottle::t_adv_ocean_bottle(std::string const& model_name)
	: t_adv_sign(model_name)
{
}

VA(0x004677e0, 0x29)
void t_adv_ocean_bottle::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                          t_adventure_frame* frame)
{
	t_adv_sign::activate_trigger(army, point, direction, frame);
	destroy();
}
