#include "fixed_ints.h"
#include "editor_adv_actor.h"

#include "adv_actor_model.h"
#include "editor_adv_object_visitor.h"

namespace
{
	i32 const k_milliseconds_per_second = 1000;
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

inline i32 t_editor_adv_actor::get_frame(u32 time) const
{
	i32 frame_count = get_model().get_frame_count(k_adv_actor_action_wait, k_direction_east);

	return time * get_model().get_frames_per_second(k_adv_actor_action_wait) / k_milliseconds_per_second % frame_count;
}

void t_editor_adv_actor::draw_shadow_to(u32 time, t_screen_rect const& clip, t_abstract_bitmap<u16>& destination,
                                        t_screen_point const& point) const
{
	get_model().draw_shadow_to(k_adv_actor_action_wait, k_direction_east, get_frame(time), clip, destination, point, k_opaque_alpha);
}

void t_editor_adv_actor::draw_shadow_to(u32 time, t_abstract_bitmap<u16>& destination,
                                        t_screen_point const& point) const
{
	get_model().draw_shadow_to(k_adv_actor_action_wait, k_direction_east, get_frame(time), destination, point, k_opaque_alpha);
}

t_screen_rect t_editor_adv_actor::get_shadow_rect() const
{
	return get_model().get_shadow_rect(k_adv_actor_action_wait, k_direction_east);
}

t_screen_rect t_editor_adv_actor::get_shadow_rect(u32 time) const
{
	return get_model().get_shadow_rect(k_adv_actor_action_wait, k_direction_east, get_frame(time));
}

bool t_editor_adv_actor::do_animates() const
{
	return get_model().get_frame_count(k_adv_actor_action_wait, k_direction_east) > 1;
}

void t_editor_adv_actor::do_draw_to(u32 time, t_screen_rect const& clip, t_abstract_bitmap<u16>& destination,
                                    t_screen_point const& point, i32 opacity) const
{
	get_model().draw_to(k_adv_actor_action_wait, k_direction_east, get_frame(time), clip, destination, point, opacity);
}

void t_editor_adv_actor::do_draw_to(u32 time, t_abstract_bitmap<u16>& destination,
                                    t_screen_point const& point) const
{
	get_model().draw_to(k_adv_actor_action_wait, k_direction_east, get_frame(time), destination, point, k_opaque_alpha);
}

t_screen_rect t_editor_adv_actor::do_get_rect() const
{
	return get_model().get_rect(k_adv_actor_action_wait, k_direction_east);
}

t_screen_rect t_editor_adv_actor::do_get_rect(u32 time) const
{
	return get_model().get_rect(k_adv_actor_action_wait, k_direction_east, get_frame(time));
}

bool t_editor_adv_actor::do_hit_test(u32 time, t_screen_point const& point) const
{
	return get_model().hit_test(k_adv_actor_action_wait, k_direction_east, get_frame(time), point);
}

bool t_editor_adv_actor::do_needs_redrawing(u32 old_time, u32 new_time) const
{
	return get_frame(old_time) != get_frame(new_time);
}
