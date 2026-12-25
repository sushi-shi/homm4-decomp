#include "precompiled.h"

#include "abstract_adv_object.h"
#include "bitmap_layer.h"
#include "va.h"

VA(0x00404ba0, 0x7)
t_abstract_adv_object::~t_abstract_adv_object()
{
}

VA(0x00404bb0, 0x33)
void t_abstract_adv_object::draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination,
                                           t_screen_point const& point) const
{
	draw_shadow_to(time, get_shadow_rect(time), destination, point);
}

VA(0x00404bf0, 0x3d)
void t_abstract_adv_object::draw_subimage_to(int subimage, unsigned long time, t_abstract_bitmap<unsigned short>& destination,
                                             t_screen_point const& point) const
{
	draw_subimage_to(subimage, time, get_subimage_rect(subimage, time), destination, point, k_opaque_alpha);
}

VA(0x00404c30, 0x33)
void t_abstract_adv_object::draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination,
                                    t_screen_point const& point) const
{
	draw_to(time, get_rect(time), destination, point);
}

t_player_color t_abstract_adv_object::get_player_color() const
{
	return k_player_none;
}

bool t_abstract_adv_object::is_decorative() const
{
	return false;
}

bool t_abstract_adv_object::uses_bridge_heights() const
{
	return false;
}

bool t_abstract_adv_object::visible_through_obstacles(int subimage) const
{
	return false;
}

bool t_abstract_adv_object::is_visible_to(int team) const
{
	return true;
}

bool t_abstract_adv_object::can_be_hidden() const
{
	return false;
}
