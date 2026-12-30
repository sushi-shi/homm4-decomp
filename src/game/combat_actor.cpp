#include "precompiled.h"

#include "combat_actor.h"

#include "actor_sequence.h"
#include "battlefield_size.h"
#include "bitmap_layer.h"
#include "combat_actor_model.h"
#include "combat_reader.h"
#include "counted_idle_processor.h"
#include "map_point_2d.h"
#include "streambuf_operators.h"

#include <assert.h>

namespace
{
	i32 const k_combat_actor_version = 0;
}

t_combat_actor::t_combat_actor(t_battlefield* battlefield)
	: t_abstract_combat_object(battlefield)
{
	initialize();
}

t_combat_actor::t_combat_actor(t_battlefield* battlefield, t_cached_ptr<t_combat_actor_model> model,
                               t_combat_actor_action_id action, t_direction direction)
	: t_abstract_combat_object(battlefield), m_model(model)
{
	assert(m_model.get() != NULL);
	m_current_action = action;
	m_current_direction = direction;
	initialize();
}

void t_combat_actor::initialize()
{
	m_brightness = k_normal_brightness;
	m_hue = 0;
	m_hue_delta = 0;
	m_saturation = k_normal_saturation;
	m_shadow_enabled = true;
	m_current_frame_num = 0;
}

void t_combat_actor::set_model(t_cached_ptr<t_combat_actor_model> model)
{
	m_model = model;
}

t_combat_actor::~t_combat_actor()
{
}

void t_combat_actor::draw_to(u32 time, t_screen_rect const& source, t_abstract_bitmap<u16>& bitmap,
                             t_screen_point const& position) const
{
	if (m_adjusted_frame.get() != NULL)
		m_model->draw_to(m_adjusted_frame.get(), source, bitmap, position + m_adjusted_frame_offset, get_alpha());
	else
		m_model->draw_to(m_current_action, m_current_direction, m_current_frame_num, source, bitmap, position, get_alpha());
}

void t_combat_actor::draw_to(u32 time, t_abstract_bitmap<u16>& bitmap,
                             t_screen_point const& position) const
{
	if (m_adjusted_frame.get() != NULL)
		m_model->draw_to(m_adjusted_frame.get(), bitmap, position + m_adjusted_frame_offset, get_alpha());
	else
		m_model->draw_to(m_current_action, m_current_direction, m_current_frame_num, bitmap, position, get_alpha());
}

void t_combat_actor::draw_shadow_to(u32 time, t_screen_rect const& source, t_abstract_bitmap<u16>& bitmap,
                                    t_screen_point const& position) const
{
	if (!m_shadow_enabled)
		return;
	m_model->draw_shadow_to(m_current_action, m_current_direction, m_current_frame_num, source, bitmap, position, get_alpha());
}

void t_combat_actor::draw_shadow_to(u32 time, t_abstract_bitmap<u16>& bitmap,
                                    t_screen_point const& position) const
{
	if (!m_shadow_enabled)
		return;
	m_model->draw_shadow_to(m_current_action, m_current_direction, m_current_frame_num, bitmap, position, get_alpha());
}

i32 t_combat_actor::get_footprint_size() const
{
	return m_model->get_footprint_size();
}

i32 t_combat_actor::get_prewalk_distance() const
{
	return m_model->get_prewalk_distance();
}

i32 t_combat_actor::get_postwalk_distance() const
{
	return m_model->get_postwalk_distance();
}

i32 t_combat_actor::get_walk_distance() const
{
	return m_model->get_walk_distance();
}

i32 t_combat_actor::get_frame_count() const
{
	return m_model->get_frame_count(m_current_action, m_current_direction);
}

i32 t_combat_actor::get_key_frame(t_combat_actor_action_id action) const
{
	return m_model->get_key_frame(action);
}

i32 t_combat_actor::get_frame_count(t_combat_actor_action_id action) const
{
	return m_model->get_frame_count(action, m_current_direction);
}

i32 t_combat_actor::get_frames_per_second() const
{
	return m_model->get_frames_per_second(m_current_action);
}

i32 t_combat_actor::get_frames_per_second(t_combat_actor_action_id action) const
{
	return m_model->get_frames_per_second(action);
}

i32 t_combat_actor::get_height() const
{
	return m_model->get_height();
}

t_combat_actor_model const& t_combat_actor::get_model() const
{
	return *m_model;
}

t_screen_rect t_combat_actor::get_rect() const
{
	return m_model->get_rect(m_current_action, m_current_direction, m_current_frame_num);
}

t_screen_rect t_combat_actor::get_rect(u32 time) const
{
	return m_model->get_rect(m_current_action, m_current_direction, m_current_frame_num);
}

// Retail bug: this is the rectangle of the actor itself, not that of the shadow.
t_screen_rect t_combat_actor::get_shadow_rect() const
{
	return m_model->get_rect(m_current_action, m_current_direction, m_current_frame_num);
}

t_screen_rect t_combat_actor::get_shadow_rect(u32 time) const
{
	return m_model->get_shadow_rect(m_current_action, m_current_direction, m_current_frame_num);
}

bool t_combat_actor::has_action(t_combat_actor_action_id action, t_direction direction) const
{
	return m_model->has_action(action, direction);
}

bool t_combat_actor::hit_test(u32 time, t_screen_point const& point) const
{
	return m_model->hit_test(m_current_action, m_current_direction, m_current_frame_num, point);
}

bool t_combat_actor::is_animated() const
{
	return true;
}

bool t_combat_actor::is_underlay() const
{
	return false;
}

bool t_combat_actor::needs_redrawing(u32 old_time, u32 new_time) const
{
	return false;
}

void t_combat_actor::set_current_action(t_combat_actor_action_id action, i32 frame)
{
	assert(action >= 0 && action < k_combat_actor_action_count);
	m_current_action = action;
	m_current_frame_num = frame;
}

void t_combat_actor::set_current_direction(t_direction direction)
{
	assert(direction >= 0 && direction < k_direction_count);
	m_current_direction = direction;

	i32 frame_count = get_frame_count();

	if (m_current_frame_num >= frame_count)
		m_current_frame_num = frame_count - 1;
}

void t_combat_actor::set_current_frame_num(i32 frame)
{
	assert(frame >= 0 && frame < get_frame_count());
	m_current_frame_num = frame;
}

void t_combat_actor::set_animation(t_counted_idle_processor* animation)
{
	m_animation = animation;
}

bool t_combat_actor::blocks_movement() const
{
	return false;
}

t_abstract_cache<t_actor_sequence> t_combat_actor::get_cache(t_combat_actor_action_id action, t_direction direction) const
{
	return m_model->get_sequence_cache(action, direction);
}

void t_combat_actor::set_color(i32 hue, i32 hue_amount, i32 saturation, i32 brightness)
{
	if (hue == m_hue && hue_amount == m_hue_delta && saturation == m_saturation && brightness == m_brightness)
		return;
	m_hue = hue;
	m_hue_delta = hue_amount;
	m_brightness = brightness;
	if (hue_amount == 0 && brightness == k_normal_brightness && saturation == k_normal_saturation)
	{
		m_saturation = saturation;
		m_adjusted_frame.reset();
		return;
	}
	if (hue_amount == 0 && brightness == k_normal_brightness)
	{
		set_saturation(saturation);
		return;
	}
	m_saturation = saturation;

	t_cached_ptr<t_actor_sequence> sequence = m_model->get_sequence_ptr(m_current_action, m_current_direction);
	t_bitmap_layer const*          frame = sequence->get_frame_ptr(m_current_frame_num);

	m_adjusted_frame.reset(frame->adjust_color(hue, hue_amount, saturation, brightness));
	m_adjusted_frame_offset = sequence->get_offset();
}

void t_combat_actor::set_saturation(i32 saturation)
{
	if (saturation == m_saturation)
		return;
	if (m_hue_delta != 0 || m_brightness != k_normal_brightness)
	{
		set_color(m_hue, m_hue_delta, saturation, m_brightness);
		return;
	}
	m_saturation = saturation;
	if (m_saturation == k_normal_saturation)
	{
		m_adjusted_frame.reset();
		return;
	}

	t_cached_ptr<t_actor_sequence> sequence = m_model->get_sequence_ptr(m_current_action, m_current_direction);
	t_bitmap_layer const*          frame = sequence->get_frame_ptr(m_current_frame_num);

	m_adjusted_frame.reset(frame->adjust_saturation(saturation));
	m_adjusted_frame_offset = sequence->get_offset();
}

t_map_point_3d t_combat_actor::get_missile_offset() const
{
	return m_model->get_missile_offset(m_current_direction) + get_position();
}

t_map_point_3d t_combat_actor::get_body_center() const
{
	t_map_point_3d result = get_footprint_center();

	result.height += get_height() / 2;
	return result;
}

// Beside the middle of the body, on the side where the actor looks.
t_map_point_3d t_combat_actor::get_spell_origin() const
{
	t_map_point_3d center = get_body_center();
	i32            half_size = get_footprint_size() << 3;

	return center + get_direction_offset(m_current_direction) * half_size;
}

bool t_combat_actor::is_permanent() const
{
	return false;
}

bool t_combat_actor::read(t_combat_reader& reader)
{
	std::streambuf& stream = reader.get_stream();
	i32             version = get<u16>(stream);

	if (version < 0 || version > k_combat_actor_version)
		return false;
	if (!read_data(stream, reader.get_version()))
		return false;
	m_brightness = get<u16>(stream);
	m_current_action = t_combat_actor_action_id(get<i8>(stream));
	m_current_direction = t_direction(get<i8>(stream));
	m_current_frame_num = get<i8>(stream);
	m_adjusted_frame.reset();
	m_hue_delta = get<i16>(stream);
	m_hue = get<i16>(stream);
	m_saturation = get<i16>(stream);
	m_shadow_enabled = get<u8>(stream) != 0;
	return true;
}

bool t_combat_actor::write(t_combat_writer& writer) const
{
	std::streambuf& stream = writer.get_stream();

	put<u16>(stream, k_combat_actor_version);
	if (!write_data(stream))
		return false;
	put<u16>(stream, m_brightness);
	put<i8>(stream, m_current_action);
	put<i8>(stream, m_current_direction);
	put<i8>(stream, m_current_frame_num);
	put<i16>(stream, m_hue_delta);
	put<i16>(stream, m_hue);
	put<i16>(stream, m_saturation);
	put<u8>(stream, m_shadow_enabled);
	return true;
}

t_combat_object_type t_unsaved_combat_actor::get_object_type() const
{
	return k_combat_object_unsaved;
}

bool t_unsaved_combat_actor::read(t_combat_reader& reader)
{
	assert(false);
	return false;
}

bool t_unsaved_combat_actor::write(t_combat_writer& writer) const
{
	assert(false);
	return false;
}
