#include "precompiled.h"

#include "actor.h"

#include <assert.h>

#include "actor_sequence.h"
#include "adv_actor_model.h"
#include "adventure_map.h"
#include "game_time.h"
#include "streambuf_operators.h"
#include "va.h"

VA(0x0041a880, 0x10a)
t_actor::t_actor()
	: m_action(k_adv_actor_action_wait), m_frame(0), m_frame_delay(100), m_frame_count(1), m_frame_offset(0, 0),
	  m_direction(k_direction_east), m_frame_time(get_time())
{
}

VA(0x0041aa80, 0x1f)
bool t_actor::do_animates() const
{
	return get_model().get_frame_count(m_action, m_direction) > 1;
}

VA(0x0041aaa0, 0x1c)
bool t_actor::has_action(t_adv_actor_action_id action) const
{
	t_adv_actor_model const& model = get_model();

	return model.has_action(action, m_direction);
}

VA(0x0041aac0, 0x19a)
void t_actor::set_action(t_adv_actor_action_id action)
{
	if (m_map != 0)
		m_map->record_set_action_event(this, action);

	t_adv_actor_model const& model = get_model();

	m_sequence = model.get_sequence_cache(action, m_direction).get();
	on_move_begin();
	m_action = action;
	m_frame_count = model.get_frame_count(action, m_direction);
	m_frame_delay = 1000 / model.get_frames_per_second(action);
	m_frame_time = get_time();
	m_frame = 0;
	on_move_end();
}

VA(0x0041ac60, 0x1c)
void t_actor::on_model_changed()
{
	// Evidence: the call is in both builds, and nothing uses its result.
	t_adv_actor_model const& model = get_model(); // Dead in retail (never read)

	t_abstract_adv_actor::on_model_changed();
	set_action(m_action);
}

VA(0x0041ac80, 0x176)
void t_actor::set_direction(t_direction direction)
{
	t_adv_actor_model const& model = get_model();

	on_move_begin();
	m_direction = direction;
	m_sequence = model.get_sequence_cache(m_action, m_direction).get();
	m_frame_count = model.get_frame_count(m_action, m_direction);
	if (m_frame_count <= m_frame)
		m_frame = m_frame_count - 1;
	m_frame_time = get_time();
	on_move_end();
}

bool t_actor::do_visible_through_obstacles() const
{
	return true;
}

VA(0x0041ae00, 0xac)
void t_actor::draw_shadow_to(unsigned long time, t_screen_rect const& clip, t_abstract_bitmap<unsigned short>& destination,
                             t_screen_point const& point) const
{
	t_adv_actor_model const& model = get_model();

	model.draw_shadow_to(m_action, m_direction, get_frame(time), clip - m_frame_offset, destination,
	                     point + m_frame_offset, k_opaque_alpha);
}

VA(0x0041aeb0, 0x72)
void t_actor::draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point) const
{
	t_adv_actor_model const& model = get_model();

	model.draw_shadow_to(m_action, m_direction, get_frame(time), destination, point + m_frame_offset, k_opaque_alpha);
}

VA(0x0041af30, 0xa0)
void t_actor::do_draw_to(unsigned long time, t_screen_rect const& clip, t_abstract_bitmap<unsigned short>& destination,
                         t_screen_point const& point, int opacity) const
{
	t_adv_actor_model const& model = get_model();

	model.draw_to(m_action, m_direction, get_frame(time), clip - m_frame_offset, destination, point + m_frame_offset,
	              opacity);
}

VA(0x0041afd0, 0x67)
void t_actor::do_draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point) const
{
	t_adv_actor_model const& model = get_model();

	model.draw_to(m_action, m_direction, get_frame(time), destination, point + m_frame_offset, k_opaque_alpha);
}

VA(0x0041b040, 0x5d)
t_screen_rect t_actor::do_get_rect() const
{
	t_adv_actor_model const& model = get_model();
	t_screen_rect            rect = model.get_rect(m_action, m_direction);

	return rect + m_frame_offset;
}

VA(0x0041b0a0, 0x7a)
t_screen_rect t_actor::do_get_rect(unsigned long time) const
{
	t_adv_actor_model const& model = get_model();
	t_screen_rect            rect = model.get_rect(m_action, m_direction, get_frame(time));

	return rect + m_frame_offset;
}

VA(0x0041b120, 0x61)
t_screen_rect t_actor::get_shadow_rect() const
{
	t_adv_actor_model const& model = get_model();
	t_screen_rect            rect = model.get_shadow_rect(m_action, m_direction);

	return rect + m_frame_offset;
}

VA(0x0041b190, 0x83)
t_screen_rect t_actor::get_shadow_rect(unsigned long time) const
{
	t_adv_actor_model const& model = get_model();
	t_screen_rect            rect = model.get_shadow_rect(m_action, m_direction, get_frame(time));

	return rect + m_frame_offset;
}

VA(0x0041b220, 0x60)
bool t_actor::do_hit_test(unsigned long time, t_screen_point const& point) const
{
	t_adv_actor_model const& model = get_model();

	t_screen_point position = point - m_frame_offset;

	return model.hit_test(m_action, m_direction, get_frame(time), position);
}

VA(0x0041b280, 0x57)
bool t_actor::do_needs_redrawing(unsigned long old_time, unsigned long new_time) const
{
	return get_frame(old_time) != get_frame(new_time);
}

// Only who waits moves by itself. The frames of the other actions come from set_frame.
int t_actor::get_frame(unsigned long time) const
{
	if (m_action == k_adv_actor_action_wait)
		return (time - m_frame_time) / m_frame_delay % m_frame_count;
	return m_frame;
}

VA(0x0041b2e0, 0x2e)
void t_actor::turn_to(t_direction direction)
{
	on_move_begin();
	m_frame_offset.x = 0;
	m_frame_offset.y = 0;
	set_direction(direction);
	on_move_end();
}

VA(0x0041b310, 0x17d)
bool t_actor::write_object(std::streambuf& stream) const
{
	put<bool>(stream, true); // an army
	put(stream, m_frame_time);
	put(stream, m_frame_delay);
	put<unsigned short>(stream, m_frame_count);
	put<unsigned short>(stream, m_frame);
	put(stream, m_frame_offset);
	put(stream, m_direction);
	put(stream, m_action);
	return true;
}

VA(0x0041b490, 0x1fd)
bool t_actor::read(std::streambuf& stream, int version)
{
	if (version == 0)
		get<int>(stream);
	m_frame_time = get<unsigned long>(stream);
	m_frame_delay = get<int>(stream);
	m_frame_count = get<unsigned short>(stream);
	m_frame = get<unsigned short>(stream);
	m_frame_offset = get<t_screen_point>(stream);
	if (version == 0)
		get<t_screen_point>(stream);
	m_direction = get<t_direction>(stream);
	m_action = get<t_adv_actor_action_id>(stream);
	return true;
}

VA(0x0041b690, 0x29)
void t_actor::set_frame_offset(t_screen_point const& offset)
{
	on_move_begin();
	m_frame_offset = offset;
	on_move_end();
}

VA(0x0041b6c0, 0x21)
void t_actor::set_frame(int frame)
{
	on_move_begin();
	m_frame = frame;
	on_move_end();
}

VA(0x0041b6f0, 0x12)
t_screen_point t_actor::get_frame_offset() const
{
	return m_frame_offset;
}

bool t_actor::is_actor() const
{
	return true;
}
