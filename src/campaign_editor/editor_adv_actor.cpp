#include "editor_adv_actor.h"

#include "adv_actor_model.h"
#include "editor_adv_object_visitor.h"

namespace
{
	int const k_milliseconds_per_second = 1000;
}

void t_editor_adv_actor::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_adv_object::accept(visitor);
}

void t_editor_adv_actor::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_adv_object::accept(visitor);
}

inline int t_editor_adv_actor::get_frame(unsigned long time) const
{
	int frame_count = get_model().get_frame_count(k_adv_actor_action_wait, k_direction_east);

	return time * get_model().get_frames_per_second(k_adv_actor_action_wait) / k_milliseconds_per_second % frame_count;
}

void t_editor_adv_actor::draw_shadow_to(unsigned long time, t_screen_rect const& clip, t_abstract_bitmap<unsigned short>& destination,
                                        t_screen_point const& point) const
{
	get_model().draw_shadow_to(k_adv_actor_action_wait, k_direction_east, get_frame(time), clip, destination, point, k_opaque_alpha);
}

void t_editor_adv_actor::draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination,
                                        t_screen_point const& point) const
{
	get_model().draw_shadow_to(k_adv_actor_action_wait, k_direction_east, get_frame(time), destination, point, k_opaque_alpha);
}

t_screen_rect t_editor_adv_actor::get_shadow_rect() const
{
	return get_model().get_shadow_rect(k_adv_actor_action_wait, k_direction_east);
}

t_screen_rect t_editor_adv_actor::get_shadow_rect(unsigned long time) const
{
	return get_model().get_shadow_rect(k_adv_actor_action_wait, k_direction_east, get_frame(time));
}

bool t_editor_adv_actor::do_animates() const
{
	return get_model().get_frame_count(k_adv_actor_action_wait, k_direction_east) > 1;
}

void t_editor_adv_actor::do_draw_to(unsigned long time, t_screen_rect const& clip, t_abstract_bitmap<unsigned short>& destination,
                                    t_screen_point const& point, int opacity) const
{
	get_model().draw_to(k_adv_actor_action_wait, k_direction_east, get_frame(time), clip, destination, point, opacity);
}

void t_editor_adv_actor::do_draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination,
                                    t_screen_point const& point) const
{
	get_model().draw_to(k_adv_actor_action_wait, k_direction_east, get_frame(time), destination, point, k_opaque_alpha);
}

t_screen_rect t_editor_adv_actor::do_get_rect() const
{
	return get_model().get_rect(k_adv_actor_action_wait, k_direction_east);
}

t_screen_rect t_editor_adv_actor::do_get_rect(unsigned long time) const
{
	return get_model().get_rect(k_adv_actor_action_wait, k_direction_east, get_frame(time));
}

bool t_editor_adv_actor::do_hit_test(unsigned long time, t_screen_point const& point) const
{
	return get_model().hit_test(k_adv_actor_action_wait, k_direction_east, get_frame(time), point);
}

bool t_editor_adv_actor::do_needs_redrawing(unsigned long old_time, unsigned long new_time) const
{
	return get_frame(old_time) != get_frame(new_time);
}
