#include "precompiled.h"

#include "adv_teleporter_exit.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "object_registration.h"
#include "simple_dialog.h"
#include "va.h"

namespace
{
	DATA(0x00a97f34)
	t_object_registration<t_adv_teleporter_exit> const k_registration(k_adv_object_teleporter_exit);
}

VA(0x00471e40, 0x15e)
t_adv_teleporter_exit::t_adv_teleporter_exit(std::string const& model_name)
	: t_gateway_base(model_name)
{
}

VA(0x00472060, 0x1cc)
void t_adv_teleporter_exit::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                             t_adventure_frame* frame)
{
	ok_dialog(get_text("initial"), true, get_text("name"));
}

VA(0x00472230, 0x75)
void t_adv_teleporter_exit::destroy()
{
	t_gateway_base::destroy();
	m_map->remove_teleporter_exit(this);
}

VA(0x004722b0, 0x81)
void t_adv_teleporter_exit::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_gateway_base::place(map, point);
	map.add_teleporter_exit(this);
}
