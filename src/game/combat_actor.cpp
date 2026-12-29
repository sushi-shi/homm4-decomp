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
	int const k_combat_actor_version = 0;
}

VA(0x005d5060, 0x81)
t_combat_actor::t_combat_actor(t_battlefield* battlefield)
	: t_abstract_combat_object(battlefield)
{
	initialize();
}

VA(0x005d5110, 0x125)
t_combat_actor::t_combat_actor(t_battlefield* battlefield, t_cached_ptr<t_combat_actor_model> model,
                               t_combat_actor_action_id action, t_direction direction)
	: t_abstract_combat_object(battlefield), m_model(model)
{
	assert(m_model.get() != NULL);
	m_current_action = action;
	m_current_direction = direction;
	initialize();
}

// The game has only the copies in both constructors.
void t_combat_actor::initialize()
{
	m_brightness = k_normal_brightness;
	m_hue = 0;
	m_hue_delta = 0;
	m_saturation = k_normal_saturation;
	m_shadow_enabled = true;
	m_current_frame_num = 0;
}

VA(0x005d5240, 0xeb)
void t_combat_actor::set_model(t_cached_ptr<t_combat_actor_model> model)
{
	m_model = model;
}

VA(0x005d5330, 0x102)
t_combat_actor::~t_combat_actor()
{
}

VA(0x005d5440, 0x7f)
void t_combat_actor::draw_to(unsigned long time, t_screen_rect const& source, t_abstract_bitmap<unsigned short>& bitmap,
                             t_screen_point const& position) const
{
	if (m_adjusted_frame.get() != NULL)
		m_model->draw_to(m_adjusted_frame.get(), source, bitmap, position + m_adjusted_frame_offset, get_alpha());
	else
		m_model->draw_to(m_current_action, m_current_direction, m_current_frame_num, source, bitmap, position, get_alpha());
}

VA(0x005d54c0, 0x75)
void t_combat_actor::draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap,
                             t_screen_point const& position) const
{
	if (m_adjusted_frame.get() != NULL)
		m_model->draw_to(m_adjusted_frame.get(), bitmap, position + m_adjusted_frame_offset, get_alpha());
	else
		m_model->draw_to(m_current_action, m_current_direction, m_current_frame_num, bitmap, position, get_alpha());
}

VA(0x005d5540, 0x37)
void t_combat_actor::draw_shadow_to(unsigned long time, t_screen_rect const& source, t_abstract_bitmap<unsigned short>& bitmap,
                                    t_screen_point const& position) const
{
	if (!m_shadow_enabled)
		return;
	m_model->draw_shadow_to(m_current_action, m_current_direction, m_current_frame_num, source, bitmap, position, get_alpha());
}

VA(0x005d5580, 0x32)
void t_combat_actor::draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap,
                                    t_screen_point const& position) const
{
	if (!m_shadow_enabled)
		return;
	m_model->draw_shadow_to(m_current_action, m_current_direction, m_current_frame_num, bitmap, position, get_alpha());
}

VA(0x005d55c0, 0xb)
int t_combat_actor::get_footprint_size() const
{
	return m_model->get_footprint_size();
}

VA(0x005d55d0, 0xf)
int t_combat_actor::get_prewalk_distance() const
{
	return m_model->get_prewalk_distance();
}

VA(0x005d55e0, 0xf)
int t_combat_actor::get_postwalk_distance() const
{
	return m_model->get_postwalk_distance();
}

VA(0x005d55f0, 0xf)
int t_combat_actor::get_walk_distance() const
{
	return m_model->get_walk_distance();
}

VA(0x005d5600, 0x16)
int t_combat_actor::get_frame_count() const
{
	return m_model->get_frame_count(m_current_action, m_current_direction);
}

VA(0x005d5620, 0x19)
int t_combat_actor::get_key_frame(t_combat_actor_action_id action) const
{
	return m_model->get_key_frame(action);
}

VA(0x005d5640, 0x19)
int t_combat_actor::get_frame_count(t_combat_actor_action_id action) const
{
	return m_model->get_frame_count(action, m_current_direction);
}

VA(0x005d5660, 0x12)
int t_combat_actor::get_frames_per_second() const
{
	return m_model->get_frames_per_second(m_current_action);
}

VA(0x005d5680, 0x13)
int t_combat_actor::get_frames_per_second(t_combat_actor_action_id action) const
{
	return m_model->get_frames_per_second(action);
}

VA(0x005d56a0, 0x12)
int t_combat_actor::get_height() const
{
	return m_model->get_height();
}

t_combat_actor_model const& t_combat_actor::get_model() const
{
	return *m_model;
}

VA(0x005d56c0, 0x23)
t_screen_rect t_combat_actor::get_rect() const
{
	return m_model->get_rect(m_current_action, m_current_direction, m_current_frame_num);
}

VA(0x005d56f0, 0x23)
t_screen_rect t_combat_actor::get_rect(unsigned long time) const
{
	return m_model->get_rect(m_current_action, m_current_direction, m_current_frame_num);
}

// Retail bug: this is the rectangle of the actor itself, not that of the shadow.
t_screen_rect t_combat_actor::get_shadow_rect() const
{
	return m_model->get_rect(m_current_action, m_current_direction, m_current_frame_num);
}

VA(0x005d5720, 0x23)
t_screen_rect t_combat_actor::get_shadow_rect(unsigned long time) const
{
	return m_model->get_shadow_rect(m_current_action, m_current_direction, m_current_frame_num);
}

VA(0x005d5750, 0x18)
bool t_combat_actor::has_action(t_combat_actor_action_id action, t_direction direction) const
{
	return m_model->has_action(action, direction);
}

VA(0x005d5770, 0x21)
bool t_combat_actor::hit_test(unsigned long time, t_screen_point const& point) const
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

bool t_combat_actor::needs_redrawing(unsigned long old_time, unsigned long new_time) const
{
	return false;
}

VA(0x005d57a0, 0x11)
void t_combat_actor::set_current_action(t_combat_actor_action_id action, int frame)
{
	assert(action >= 0 && action < k_combat_actor_action_count);
	m_current_action = action;
	m_current_frame_num = frame;
}

VA(0x005d57c0, 0x27)
void t_combat_actor::set_current_direction(t_direction direction)
{
	assert(direction >= 0 && direction < k_direction_count);
	m_current_direction = direction;

	int frame_count = get_frame_count();

	if (m_current_frame_num >= frame_count)
		m_current_frame_num = frame_count - 1;
}

VA(0x005d57f0, 0xa)
void t_combat_actor::set_current_frame_num(int frame)
{
	assert(frame >= 0 && frame < get_frame_count());
	m_current_frame_num = frame;
}

VA(0x005d5800, 0x2d)
void t_combat_actor::set_animation(t_counted_idle_processor* animation)
{
	m_animation = animation;
}

bool t_combat_actor::blocks_movement() const
{
	return false;
}

VA(0x005d5830, 0x2b)
t_abstract_cache<t_actor_sequence> t_combat_actor::get_cache(t_combat_actor_action_id action, t_direction direction) const
{
	return m_model->get_sequence_cache(action, direction);
}

VA(0x005d5860, 0x173)
void t_combat_actor::set_color(int hue, int hue_amount, int saturation, int brightness)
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

VA(0x005d59e0, 0x16d)
void t_combat_actor::set_saturation(int saturation)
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

VA(0x005d5b50, 0x49)
t_map_point_3d t_combat_actor::get_missile_offset() const
{
	return m_model->get_missile_offset(m_current_direction) + get_position();
}

VA(0x005d5ba0, 0x56)
t_map_point_3d t_combat_actor::get_body_center() const
{
	t_map_point_3d result = get_footprint_center();

	result.height += get_height() / 2;
	return result;
}

// Beside the middle of the body, on the side where the actor looks.
VA(0x005d5c00, 0x8f)
t_map_point_3d t_combat_actor::get_spell_origin() const
{
	t_map_point_3d center = get_body_center();
	int            half_size = get_footprint_size() << 3;

	return center + get_direction_offset(m_current_direction) * half_size;
}

bool t_combat_actor::is_permanent() const
{
	return false;
}

VA(0x005d5c90, 0x23b)
bool t_combat_actor::read(t_combat_reader& reader)
{
	std::streambuf& stream = reader.get_stream();
	int             version = get<unsigned short>(stream);

	if (version < 0 || version > k_combat_actor_version)
		return false;
	if (!read_data(stream, reader.get_version()))
		return false;
	m_brightness = get<unsigned short>(stream);
	m_current_action = t_combat_actor_action_id(get<signed char>(stream));
	m_current_direction = t_direction(get<signed char>(stream));
	m_current_frame_num = get<signed char>(stream);
	m_adjusted_frame.reset();
	m_hue_delta = get<short>(stream);
	m_hue = get<short>(stream);
	m_saturation = get<short>(stream);
	m_shadow_enabled = get<unsigned char>(stream) != 0;
	return true;
}

VA(0x005d5ed0, 0x1ff)
bool t_combat_actor::write(t_combat_writer& writer) const
{
	std::streambuf& stream = writer.get_stream();

	put<unsigned short>(stream, k_combat_actor_version);
	if (!write_data(stream))
		return false;
	put<unsigned short>(stream, m_brightness);
	put<signed char>(stream, m_current_action);
	put<signed char>(stream, m_current_direction);
	put<signed char>(stream, m_current_frame_num);
	put<short>(stream, m_hue_delta);
	put<short>(stream, m_hue);
	put<short>(stream, m_saturation);
	put<unsigned char>(stream, m_shadow_enabled);
	return true;
}

VA(0x005d60d0, 0x6)
t_combat_object_type t_unsaved_combat_actor::get_object_type() const
{
	return k_combat_object_unsaved;
}

// Evidence: folded with other functions that return false.
bool t_unsaved_combat_actor::read(t_combat_reader& reader)
{
	assert(false);
	return false;
}

// Evidence: folded with other functions that return false.
bool t_unsaved_combat_actor::write(t_combat_writer& writer) const
{
	assert(false);
	return false;
}
