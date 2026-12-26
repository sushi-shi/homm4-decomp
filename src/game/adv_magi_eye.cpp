#include "precompiled.h"

#include "adv_magi_eye.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "object_registration.h"
#include "va.h"

namespace
{
	DATA(0x00a8f05c)
	t_object_registration<t_adv_magi_eye> g_adv_magi_eye_registration(k_adv_object_eye_of_the_magi);
}

VA(0x00444e40, 0x20)
void t_adv_magi_eye::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_stationary_adventure_object::place(map, point);
	map.add_magi_eye(*this);
}
