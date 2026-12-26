#include "precompiled.h"

// FLAGGED FOR CLEANUP (accepted for 100%): the class is named once more here. With it the
// adjustors of the four classes of this file stand in the original's order. One is left: that of
// get_subimage_rect(int), whose body is equal to that of get_rect(unsigned long); which of two
// equal adjustors the linker keeps is not a matter of this file.
class t_adventure_spell_effect;

#include "adventure_spell_effect.h"

#include <assert.h>

#include "adventure_map.h"
#include "animation_cache.h"
#include "army.h"
#include "float_object.h"
#include "main_window.h"
#include "override_input_handler.h"
#include "tile_size.h"
#include "uncopyable.h"

namespace
{

// The object stands on the map as long as this exists.
class t_object_placer : private t_uncopyable
{
public:
	t_object_placer(t_adventure_map& map, t_adventure_object& object, t_adv_map_point const& point);
	~t_object_placer();

private:
	t_adventure_map&    m_map;
	t_adventure_object& m_object;
};

t_object_placer::t_object_placer(t_adventure_map& map, t_adventure_object& object, t_adv_map_point const& point)
	: m_map(map), m_object(object)
{
	m_object.place(m_map, point);
}

VA(0x005092f0, 0xc)
t_object_placer::~t_object_placer()
{
	m_map.remove_object(&m_object);
}

class t_idle_processing_resumer : private t_uncopyable
{
public:
	t_idle_processing_resumer(t_idle_processor& processor);
	~t_idle_processing_resumer();

private:
	t_idle_processor& m_processor;
};

t_idle_processing_resumer::t_idle_processing_resumer(t_idle_processor& processor) : m_processor(processor)
{
	m_processor.resume_idle_processing();
}

VA(0x00509300, 0x7)
t_idle_processing_resumer::~t_idle_processing_resumer()
{
	m_processor.suspend_idle_processing();
}

// The middle of the picture where the animation says nothing of its own.
t_screen_point get_base_point(t_animation const& animation)
{
	t_screen_point result = animation.get_base_point();

	if (!animation.x_is_valid() || !animation.y_is_valid())
	{
		t_screen_rect rect = animation.get_rect();

		if (!animation.x_is_valid())
			result.x = (rect.left + rect.right) / 2;
		if (!animation.y_is_valid())
			result.y = (rect.top + rect.bottom) / 2;
	}
	return result;
}

}

VA(0x00509310, 0xea)
t_adventure_spell_effect::t_adventure_spell_effect(t_adventure_object const& object, bool is_underlay)
	: m_done(true), m_object(object), m_is_underlay(is_underlay)
{
	set_event_recordable(false);
}

void t_adventure_spell_effect::accept(t_abstract_adv_object_visitor& visitor)
{
	assert(false);
}

void t_adventure_spell_effect::accept(t_abstract_adv_object_visitor& visitor) const
{
	assert(false);
}

bool t_adventure_spell_effect::animates() const
{
	return false;
}

std::auto_ptr<t_abstract_adv_object> t_adventure_spell_effect::clone() const
{
	assert(false);
	return std::auto_ptr<t_abstract_adv_object>(0);
}

VA(0x00509480, 0x3)
void t_adventure_spell_effect::draw_shadow_to(unsigned long time, t_screen_rect const& clip,
                                              t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point) const
{
}

VA(0x00509490, 0x28)
void t_adventure_spell_effect::draw_subimage_to(int subimage, unsigned long time, t_screen_rect const& clip,
                                                t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point,
                                                int opacity) const
{
	assert(subimage == 0);
	draw_to(time, clip, destination, point);
}

VA(0x005094c0, 0xe)
t_footprint const& t_adventure_spell_effect::get_footprint() const
{
	return *this;
}

VA(0x005094d0, 0x1e)
std::string t_adventure_spell_effect::get_name() const
{
	return std::string();
}

VA(0x005094f0, 0x1d)
t_screen_rect t_adventure_spell_effect::get_rect(unsigned long time) const
{
	return get_rect();
}

t_screen_rect t_adventure_spell_effect::get_shadow_rect() const
{
	return t_screen_rect(0, 0, 0, 0);
}

VA(0x00509510, 0x1d)
t_screen_rect t_adventure_spell_effect::get_shadow_rect(unsigned long time) const
{
	return get_shadow_rect();
}

int t_adventure_spell_effect::get_subimage_count() const
{
	return 1;
}

VA(0x00509530, 0x6)
int t_adventure_spell_effect::get_subimage_depth_offset(int subimage) const
{
	assert(subimage == 0);
	return -1;
}

t_screen_rect t_adventure_spell_effect::get_subimage_rect(int subimage) const
{
	assert(subimage == 0);
	return get_rect();
}

VA(0x00509540, 0x22)
t_screen_rect t_adventure_spell_effect::get_subimage_rect(int subimage, unsigned long time) const
{
	assert(subimage == 0);
	return get_rect(time);
}

bool t_adventure_spell_effect::hit_test(unsigned long time, t_screen_point const& point) const
{
	return false;
}

bool t_adventure_spell_effect::needs_redrawing(unsigned long old_time, unsigned long new_time) const
{
	return false;
}

VA(0x00509570, 0xb3)
void t_adventure_spell_effect::run_modal()
{
	assert(m_object.is_on_map());

	t_adventure_map* map = m_object.get_map();
	t_adv_map_point  point = m_object.get_position();
	t_object_placer  placer(*map, *this, point);
	t_override_input input;

	m_done = false;
	while (!m_done)
		process_message();
}

VA(0x00509630, 0x14)
bool t_adventure_spell_effect::subimage_animates(int subimage) const
{
	assert(subimage == 0);
	return animates();
}

VA(0x00509650, 0x6)
bool t_adventure_spell_effect::subimage_is_underlay(int subimage) const
{
	assert(subimage == 0);
	return m_is_underlay;
}

VA(0x00509660, 0x1e)
bool t_adventure_spell_effect::subimage_needs_redrawing(int subimage, unsigned long old_time, unsigned long new_time) const
{
	assert(subimage == 0);
	return needs_redrawing(old_time, new_time);
}

bool t_adventure_spell_effect::write_object(std::streambuf& stream) const
{
	assert(false);
	return true;
}

t_map_point_2d t_adventure_spell_effect::get_size() const
{
	return t_map_point_2d(1, 1);
}

bool t_adventure_spell_effect::is_cell_flat(t_map_point_2d const& cell) const
{
	return false;
}

bool t_adventure_spell_effect::is_cell_impassable(t_map_point_2d const& cell) const
{
	return false;
}

bool t_adventure_spell_effect::is_left_edge_trigger(t_map_point_2d const& cell) const
{
	return false;
}

bool t_adventure_spell_effect::is_right_edge_trigger(t_map_point_2d const& cell) const
{
	return false;
}

bool t_adventure_spell_effect::is_trigger_cell(t_map_point_2d const& cell) const
{
	return false;
}

VA(0x00509680, 0x187)
t_adventure_animation_spell_effect::t_adventure_animation_spell_effect(t_adventure_object const& object, bool is_underlay,
                                                                       t_cached_ptr<t_animation> animation)
	: t_adventure_spell_effect(object, is_underlay), t_idle_processor(1, 20), m_animation(animation), m_frame(0)
{
	assert(m_animation.get() != 0);
}

VA(0x00509910, 0x100)
void t_adventure_animation_spell_effect::draw_to(unsigned long time, t_screen_rect const& clip,
                                                 t_abstract_bitmap<unsigned short>& destination,
                                                 t_screen_point const& point) const
{
	if (m_frame < 0 || m_frame >= m_animation->get_frame_count())
		return;

	t_bitmap_layer const* layer = m_animation->get_frame(m_frame);

	if (layer == 0)
		return;

	t_screen_point offset = get_base_point(*m_animation);

	offset.y -= k_adventure_tile_height / 2;
	layer->draw_to(clip + offset, destination, point + clip.top_left());
}

VA(0x00509a10, 0xa1)
t_screen_rect t_adventure_animation_spell_effect::get_rect() const
{
	t_screen_point offset = get_base_point(*m_animation);

	offset.y -= k_adventure_tile_height / 2;
	return m_animation->get_rect() - offset;
}

VA(0x00509ac0, 0xe3)
void t_adventure_animation_spell_effect::run_modal()
{
	m_frame = 0;
	m_start_time = get_time();

	t_idle_processing_resumer resumer(*this);

	t_adventure_spell_effect::run_modal();
}

VA(0x00509bb0, 0x77)
void t_adventure_animation_spell_effect::on_idle()
{
	if (m_frame >= m_animation->get_frame_count())
		return;

	unsigned long time = get_time() - m_start_time;
	int           frame = time / m_animation->get_frame_delay();

	if (frame != m_frame)
	{
		t_float_object float_object(this);

		m_frame = frame;
		if (m_frame >= m_animation->get_frame_count())
			finish();
	}
}

VA(0x00509c30, 0xee)
t_adv_magic_resistance_effect::t_adv_magic_resistance_effect(t_army const& army)
	: t_adventure_animation_spell_effect(army, false, get_animation())
{
}

VA(0x00509e20, 0x165)
t_cached_ptr<t_animation> t_adv_magic_resistance_effect::get_animation()
{
	static t_animation_cache animation("spell.adventure.magic resistance");

	return animation.get();
}

VA(0x00509fa0, 0xee)
t_adv_mire_effect::t_adv_mire_effect(t_army const& army) : t_adventure_animation_spell_effect(army, true, get_animation())
{
}

VA(0x0050a190, 0x165)
t_cached_ptr<t_animation> t_adv_mire_effect::get_animation()
{
	static t_animation_cache animation("spell.adventure.mire");

	return animation.get();
}
