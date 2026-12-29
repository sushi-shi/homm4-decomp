#include "precompiled.h"

#include "adv_object_flag.h"

#include <assert.h>
#include <stdlib.h>

#include "animation_cache.h"
#include "enum_operators.h"

namespace
{

t_cached_ptr<t_animation> get_flag_animation(t_player_color color)
{
	assert(color >= 0 && color < k_player_color_count);
	DATA_AT(0x00a8f108)
	static t_animation_cache animations[] = { t_animation_cache("flags.red"),    t_animation_cache("flags.blue"),
		                                      t_animation_cache("flags.green"),  t_animation_cache("flags.orange"),
		                                      t_animation_cache("flags.purple"), t_animation_cache("flags.teal"),
		                                      t_animation_cache("flags.gray") };

	return animations[color].get();
}

t_screen_point get_base_point(t_animation const& animation)
{
	t_screen_rect  rect = animation.get_rect();
	t_screen_point result = animation.get_base_point();

	if (!animation.x_is_valid())
		result.x = rect.left + (rect.right - rect.left) / 2;
	if (!animation.y_is_valid())
		result.y = rect.top + (rect.bottom - rect.top) / 2;
	return result;
}

DATA_AT(0x00a8f15d)
static bool g_flag_extent_is_known = false;

} // namespace

VA(0x0044adb0, 0x26e)
t_screen_rect const& t_adv_object_flag::get_flag_extent()
{
	static t_screen_rect result;

	if (!g_flag_extent_is_known)
	{
		t_player_color            color = k_player_red;
		t_cached_ptr<t_animation> animation = get_flag_animation(color);

		result = animation->get_rect() - get_base_point(*animation);
		for (enum_incr(color); color < k_player_color_count; enum_incr(color))
		{
			animation = get_flag_animation(color);

			t_screen_rect rect = animation->get_rect() - get_base_point(*animation);

			result = ::get_extent(result, rect);
		}
		g_flag_extent_is_known = true;
	}
	return result;
}

VA(0x0044b030, 0xf2)
t_adv_object_flag::t_adv_object_flag(t_player_color color, t_screen_point const& position, int depth_offset)
	: m_animation(get_flag_animation(color)), m_color(color), m_base_point(get_base_point(*m_animation)),
	  m_position(position), m_depth_offset(depth_offset), m_time_offset(pick_time_offset())
{
}

VA(0x0044b130, 0x8f)
t_adv_object_flag::~t_adv_object_flag()
{
}

VA(0x0044b1c0, 0x33)
int t_adv_object_flag::compute_frame(unsigned long time) const
{
	t_animation const& animation = *m_animation;

	return (time + m_time_offset) / animation.get_frame_delay() % animation.get_frame_count();
}

VA(0x0044b200, 0x157)
void t_adv_object_flag::draw_to(int frame_num, t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& bitmap,
                                t_screen_point const& point, int opacity) const
{
	assert(frame_num >= 0 && frame_num < m_animation->get_frame_count());
	assert(m_animation->get_frame(frame_num) != NULL);

	t_screen_point        offset = m_position - m_base_point;
	t_screen_rect         clip_rect = rect - offset;
	t_bitmap_layer const& layer = *m_animation->get_frame(frame_num);
	t_screen_rect         layer_rect = layer.get_rect();

	if (!intersect(clip_rect, layer_rect))
		return;
	clip_rect = intersection(clip_rect, layer_rect);
	layer.draw_to(clip_rect, bitmap, point + offset + clip_rect.top_left(), opacity);
}

VA(0x0044b360, 0x7a)
void t_adv_object_flag::draw_to(int frame_num, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point) const
{
	assert(frame_num >= 0 && frame_num < m_animation->get_frame_count());
	assert(m_animation->get_frame(frame_num) != NULL);

	m_animation->get_frame(frame_num)->draw_to(bitmap, point + m_position - m_base_point);
}

VA(0x0044b3e0, 0x4)
int t_adv_object_flag::get_depth_offset() const
{
	return m_depth_offset;
}

VA(0x0044b3f0, 0x19)
int t_adv_object_flag::get_frame_count() const
{
	return m_animation->get_frame_count();
}

VA(0x0044b410, 0x5c)
t_screen_rect t_adv_object_flag::get_rect() const
{
	static t_screen_rect const& extent = get_flag_extent();

	return extent + m_position;
}

VA(0x0044b470, 0x69)
t_screen_rect t_adv_object_flag::get_rect(int frame_num) const
{
	assert(frame_num >= 0 && frame_num < m_animation->get_frame_count());
	assert(m_animation->get_frame(frame_num) != NULL);

	return m_animation->get_frame(frame_num)->get_rect() + m_position - m_base_point;
}

VA(0x0044b4e0, 0x4c)
bool t_adv_object_flag::hit_test(int frame_num, t_screen_point const& point) const
{
	assert(frame_num >= 0 && frame_num < m_animation->get_frame_count());
	assert(m_animation->get_frame(frame_num) != NULL);

	return m_animation->get_frame(frame_num)->contains(point - m_position + m_base_point);
}

bool t_adv_object_flag::is_underlay() const
{
	return false;
}

VA(0x0044b530, 0x157)
void t_adv_object_flag::set_color(t_player_color color)
{
	assert(color >= 0 && color < k_player_color_count);
	if (color != m_color)
	{
		m_animation = get_flag_animation(color);
		m_color = color;
		m_base_point = get_base_point(*m_animation);
	}
}

unsigned long t_adv_object_flag::pick_time_offset() const
{
	t_animation const& animation = *m_animation;

	return rand() % (animation.get_frame_count() * animation.get_frame_delay());
}
