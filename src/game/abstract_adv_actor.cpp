// What all moving objects of the adventure map share, and the ring around the chosen one.
#include "precompiled.h"

// FLAGGED FOR CLEANUP (accepted for 100%): the classes whose type information and adjustors the
// original has in a known order are named here once, in that order, behind the names that the
// row itself needs; nothing uses the four typedefs.
class t_animation;
class t_animation_24;
template <class t_type> class t_abstract_cache_data;
template <class t_type> class t_abstract_resource_cache_data;
template <class t_file_type, class t_type> class t_conversion_cache_data;
template <class t_file_type, class t_type> class t_conversion_cache;
typedef t_abstract_cache_data<t_animation> t_named_class_1;
class t_counted_object;
class t_animation_cache;
typedef t_conversion_cache<t_animation_24, t_animation> t_named_class_2;
typedef t_conversion_cache_data<t_animation_24, t_animation> t_named_class_3;
typedef t_abstract_resource_cache_data<t_animation> t_named_class_4;
class t_abstract_adv_actor;
class t_abstract_adv_object;
#include "abstract_adv_actor.h"

#include <assert.h>
#include <stdlib.h>

#include "abstract_adv_object_visitor.h"
#include "adv_actor_model.h"
#include "adv_object_flag.h"
#include "animation_cache.h"
#include "owned_ptr.h"
#include "tile_size.h"

DATA_AT(0x00a8d748)
static t_animation_cache g_highlight_animation("highlight_ring");

namespace
{

// The middle of the picture where the file gives no base point.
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

// The ring on the ground around the army that the player has chosen.
class t_highlight_subimage : public t_adv_object_subimage
{
public:
	t_highlight_subimage();

	int  compute_frame(unsigned long time) const;
	int  get_frame_count() const;
	bool hit_test(int frame_num, t_screen_point const& point) const;

	virtual void          draw_to(int frame_num, t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& bitmap,
	                              t_screen_point const& point, int opacity) const;
	virtual void          draw_to(int frame_num, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point) const;
	virtual int           get_depth_offset() const;
	virtual t_screen_rect get_rect() const;
	virtual t_screen_rect get_rect(int frame_num) const;
	virtual bool          is_underlay() const;

private:
	static t_screen_point const& get_offset()
	{
		static t_screen_point const k_offset(0, k_adventure_tile_height / 2);

		return k_offset;
	}

	unsigned long pick_time_offset() const;

	t_cached_ptr<t_animation> m_animation;
	t_screen_point            m_base_point; // of the animation
	unsigned long             m_time_offset;
}; // SIZE(t_highlight_subimage, 0x18)

t_highlight_subimage::t_highlight_subimage()
	: m_animation(g_highlight_animation.get()), m_base_point(get_base_point(*m_animation)), m_time_offset(pick_time_offset())
{
}

int t_highlight_subimage::compute_frame(unsigned long time) const
{
	t_animation const& animation = *m_animation;

	return (time + m_time_offset) / animation.get_frame_delay() % animation.get_frame_count();
}

VA(0x004027a0, 0x194)
void t_highlight_subimage::draw_to(int frame_num, t_screen_rect const& rect, t_abstract_bitmap<unsigned short>& bitmap,
                                   t_screen_point const& point, int opacity) const
{
	assert(frame_num >= 0 && frame_num < m_animation->get_frame_count());
	assert(m_animation->get_frame(frame_num) != 0);

	t_screen_point        offset = get_offset() - m_base_point;
	t_screen_rect         clip_rect = rect - offset;
	t_bitmap_layer const& layer = *m_animation->get_frame(frame_num);
	t_screen_rect const&  layer_rect = layer.get_rect();

	if (!intersect(clip_rect, layer_rect))
		return;
	clip_rect = intersection(clip_rect, layer_rect);
	layer.draw_to(clip_rect, bitmap, point + offset + clip_rect.top_left(), opacity);
}

VA(0x00402940, 0xbb)
void t_highlight_subimage::draw_to(int frame_num, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point) const
{
	assert(frame_num >= 0 && frame_num < m_animation->get_frame_count());
	assert(m_animation->get_frame(frame_num) != 0);

	m_animation->get_frame(frame_num)->draw_to(bitmap, point + get_offset() - m_base_point);
}

VA(0x00402a00, 0x4)
int t_highlight_subimage::get_depth_offset() const
{
	return -1;
}

int t_highlight_subimage::get_frame_count() const
{
	return m_animation->get_frame_count();
}

VA(0x00402a10, 0x99)
t_screen_rect t_highlight_subimage::get_rect() const
{
	return m_animation->get_rect() + get_offset() - m_base_point;
}

VA(0x00402ab0, 0xa8)
t_screen_rect t_highlight_subimage::get_rect(int frame_num) const
{
	assert(frame_num >= 0 && frame_num < m_animation->get_frame_count());
	assert(m_animation->get_frame(frame_num) != 0);

	return m_animation->get_frame(frame_num)->get_rect() + get_offset() - m_base_point;
}

bool t_highlight_subimage::hit_test(int frame_num, t_screen_point const& point) const
{
	assert(frame_num >= 0 && frame_num < m_animation->get_frame_count());
	assert(m_animation->get_frame(frame_num) != 0);

	return m_animation->get_frame(frame_num)->contains(point - get_offset() + m_base_point);
}

bool t_highlight_subimage::is_underlay() const
{
	return false;
}

VA(0x00402b60, 0x3c)
unsigned long t_highlight_subimage::pick_time_offset() const
{
	t_animation const& animation = *m_animation;

	return rand() % (animation.get_frame_count() * animation.get_frame_delay());
}

} // namespace

namespace abstract_adv_actor_details
{

class t_impl
{
public:
	t_impl()
		: m_flag_color(k_player_gray)
	{
	}
	t_impl(t_impl const& other);

	t_impl& operator=(t_impl const& other);

	t_player_color                    m_flag_color;
	t_owned_ptr<t_adv_object_flag>    m_flag; // 0 without an owner
	t_owned_ptr<t_highlight_subimage> m_highlight;
};

VA(0x00402ba0, 0x175)
t_impl::t_impl(t_impl const& other)
	: m_flag_color(other.m_flag_color)
{
	if (other.m_flag.get() != 0)
		m_flag.reset(new t_adv_object_flag(*other.m_flag));
	if (other.m_highlight.get() != 0)
		m_highlight.reset(new t_highlight_subimage(*other.m_highlight));
}

// Dead in retail (never called).
t_impl& t_impl::operator=(t_impl const& other)
{
	t_owned_ptr<t_adv_object_flag>    flag;
	t_owned_ptr<t_highlight_subimage> highlight;

	if (other.m_flag.get() != 0)
		flag.reset(new t_adv_object_flag(*other.m_flag));
	if (other.m_highlight.get() != 0)
		highlight.reset(new t_highlight_subimage(*other.m_highlight));
	m_flag_color = other.m_flag_color;
	m_flag.swap(flag);
	m_highlight.swap(highlight);
	return *this;
}

} // namespace abstract_adv_actor_details

using abstract_adv_actor_details::t_impl;

VA(0x00402d40, 0xb8)
t_abstract_adv_actor::t_abstract_adv_actor()
{
}

// Dead in retail (never called).
t_abstract_adv_actor::t_abstract_adv_actor(t_abstract_adv_actor const& other)
	: m_impl(other.m_impl)
{
}

VA(0x00402e20, 0x99)
t_abstract_adv_actor::~t_abstract_adv_actor()
{
}

VA(0x00402ec0, 0x12)
void t_abstract_adv_actor::accept(t_abstract_adv_object_visitor& visitor)
{
	visitor.visit(*this);
}

VA(0x00402ee0, 0x12)
void t_abstract_adv_actor::accept(t_abstract_adv_object_visitor& visitor) const
{
	visitor.visit(*this);
}

VA(0x00402f00, 0x5a)
bool t_abstract_adv_actor::animates() const
{
	if (do_animates())
		return true;

	t_adv_object_flag const* flag = m_impl->m_flag.get();

	if (flag != 0 && flag->get_frame_count() > 1)
		return true;

	t_highlight_subimage const* highlight = m_impl->m_highlight.get();

	return highlight != 0 && highlight->get_frame_count() > 1;
}

namespace
{

template <class t_subimage>
inline void draw_subimage_helper(t_abstract_adv_actor const& actor, t_subimage const& subimage, unsigned long time,
                                 t_screen_rect const& clip, t_abstract_bitmap<unsigned short>& destination,
                                 t_screen_point const& point, int opacity)
{
	t_screen_point offset = actor.get_frame_offset();

	subimage.draw_to(subimage.compute_frame(time), clip - offset, destination, point + offset, opacity);
}

template <class t_subimage>
inline void draw_subimage_helper(t_abstract_adv_actor const& actor, t_subimage const& subimage, unsigned long time,
                                 t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point)
{
	t_screen_point offset = actor.get_frame_offset();

	subimage.draw_to(subimage.compute_frame(time), destination, point + offset);
}

} // namespace

// The ring is the first subimage, the actor the second and the flag of its owner the third. Without
// a ring the others move up.
VA(0x00402f60, 0x175)
void t_abstract_adv_actor::draw_subimage_to(int subimage, unsigned long time, t_screen_rect const& clip,
                                            t_abstract_bitmap<unsigned short>& destination, t_screen_point const& point,
                                            int opacity) const
{
	t_impl const& impl = *m_impl;

	if (impl.m_highlight.get() != 0)
	{
		if (subimage == 0)
		{
			draw_subimage_helper(*this, *impl.m_highlight, time, clip, destination, point, opacity);
			return;
		}
		subimage--;
	}
	if (subimage == 0)
	{
		do_draw_to(time, clip, destination, point, opacity);
		return;
	}
	assert(subimage == 1);
	assert(impl.m_flag.get() != 0);
	draw_subimage_helper(*this, *impl.m_flag, time, clip, destination, point, opacity);
}

VA(0x004030e0, 0x104)
void t_abstract_adv_actor::draw_subimage_to(int subimage, unsigned long time, t_abstract_bitmap<unsigned short>& destination,
                                            t_screen_point const& point) const
{
	t_impl const& impl = *m_impl;

	if (impl.m_highlight.get() != 0)
	{
		if (subimage == 0)
		{
			draw_subimage_helper(*this, *impl.m_highlight, time, destination, point);
			return;
		}
		subimage--;
	}
	if (subimage == 0)
	{
		do_draw_to(time, destination, point);
		return;
	}
	assert(subimage == 1);
	assert(impl.m_flag.get() != 0);
	draw_subimage_helper(*this, *impl.m_flag, time, destination, point);
}

VA(0x004031f0, 0x178)
void t_abstract_adv_actor::draw_to(unsigned long time, t_screen_rect const& clip, t_abstract_bitmap<unsigned short>& destination,
                                   t_screen_point const& point) const
{
	t_impl const& impl = *m_impl;

	if (impl.m_highlight.get() != 0)
		draw_subimage_helper(*this, *impl.m_highlight, time, clip, destination, point, k_opaque_alpha);
	do_draw_to(time, clip, destination, point, k_opaque_alpha);
	if (impl.m_flag.get() != 0)
		draw_subimage_helper(*this, *impl.m_flag, time, clip, destination, point, k_opaque_alpha);
}

VA(0x004033b0, 0xf7)
void t_abstract_adv_actor::draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination,
                                   t_screen_point const& point) const
{
	t_impl const& impl = *m_impl;

	if (impl.m_highlight.get() != 0)
		draw_subimage_helper(*this, *impl.m_highlight, time, destination, point);
	do_draw_to(time, destination, point);
	if (impl.m_flag.get() != 0)
		draw_subimage_helper(*this, *impl.m_flag, time, destination, point);
}

VA(0x004034b0, 0x181)
void t_abstract_adv_actor::enable_highlight(bool enable)
{
	t_impl& impl = *m_impl;

	if (enable)
	{
		if (impl.m_highlight.get() == 0)
			impl.m_highlight.reset(new t_highlight_subimage);
	}
	else if (impl.m_highlight.get() != 0)
		impl.m_highlight.reset();
}

VA(0x00403640, 0x16)
t_footprint const& t_abstract_adv_actor::get_footprint() const
{
	return get_model();
}

VA(0x00403660, 0x14)
t_screen_point t_abstract_adv_actor::get_frame_offset() const
{
	return t_screen_point(0, 0);
}

VA(0x00403680, 0x12a)
t_screen_rect t_abstract_adv_actor::get_rect() const
{
	t_screen_rect            result = do_get_rect();
	t_adv_object_flag const* flag = m_impl->m_flag.get();

	if (flag != 0)
		result = get_extent(result, flag->get_rect() + get_frame_offset());

	t_highlight_subimage const* highlight = m_impl->m_highlight.get();

	if (highlight != 0)
		result = get_extent(result, highlight->get_rect() + get_frame_offset());
	return result;
}

VA(0x004037b0, 0x16d)
t_screen_rect t_abstract_adv_actor::get_rect(unsigned long time) const
{
	t_screen_rect            result = do_get_rect(time);
	t_adv_object_flag const* flag = m_impl->m_flag.get();

	if (flag != 0)
	{
		int frame = flag->compute_frame(time);

		result = get_extent(result, flag->get_rect(frame) + get_frame_offset());
	}

	t_highlight_subimage const* highlight = m_impl->m_highlight.get();

	if (highlight != 0)
	{
		int frame = highlight->compute_frame(time);

		result = get_extent(result, highlight->get_rect(frame) + get_frame_offset());
	}
	return result;
}

VA(0x00403920, 0x21)
int t_abstract_adv_actor::get_subimage_count() const
{
	t_impl const& impl = *m_impl;

	return (impl.m_highlight.get() != 0) + (impl.m_flag.get() != 0) + 1;
}

VA(0x00403950, 0x15)
int t_abstract_adv_actor::get_subimage_depth_offset(int subimage) const
{
	assert(subimage >= 0 && subimage < get_subimage_count());
	return -get_model().get_footprint_size();
}

VA(0x00403970, 0xda)
t_screen_rect t_abstract_adv_actor::get_subimage_rect(int subimage) const
{
	t_impl const& impl = *m_impl;

	if (impl.m_highlight.get() != 0)
	{
		if (subimage == 0)
			return impl.m_highlight->get_rect() + get_frame_offset();
		subimage--;
	}
	if (subimage == 0)
		return do_get_rect();
	assert(subimage == 1);
	assert(impl.m_flag.get() != 0);
	return impl.m_flag->get_rect() + get_frame_offset();
}

VA(0x00403a50, 0xe7)
t_screen_rect t_abstract_adv_actor::get_subimage_rect(int subimage, unsigned long time) const
{
	t_impl const& impl = *m_impl;

	if (impl.m_highlight.get() != 0)
	{
		if (subimage == 0)
		{
			t_highlight_subimage const& highlight = *impl.m_highlight;
			int                         frame = highlight.compute_frame(time);

			return highlight.get_rect(frame) + get_frame_offset();
		}
		subimage--;
	}
	if (subimage == 0)
		return do_get_rect(time);
	assert(subimage == 1);
	assert(impl.m_flag.get() != 0);

	t_adv_object_flag const& flag = *impl.m_flag;
	int                      frame = flag.compute_frame(time);

	return flag.get_rect(frame) + get_frame_offset();
}

VA(0x00403b40, 0x161)
bool t_abstract_adv_actor::hit_test(unsigned long time, t_screen_point const& point) const
{
	if (do_hit_test(time, point))
		return true;

	t_impl const&            impl = *m_impl;
	t_adv_object_flag const* flag = impl.m_flag.get();

	if (flag != 0)
	{
		int frame = flag->compute_frame(time);

		if (flag->hit_test(frame, point - get_frame_offset()))
			return true;
	}

	t_highlight_subimage const* highlight = impl.m_highlight.get();

	if (highlight == 0)
		return false;

	int frame = highlight->compute_frame(time);

	return highlight->hit_test(frame, point - get_frame_offset());
}

VA(0x00403cb0, 0x10)
bool t_abstract_adv_actor::is_highlighted() const
{
	return m_impl->m_highlight.get() != 0;
}

VA(0x00403cc0, 0xc3)
bool t_abstract_adv_actor::needs_redrawing(unsigned long old_time, unsigned long new_time) const
{
	if (do_needs_redrawing(old_time, new_time))
		return true;

	t_impl const&            impl = *m_impl;
	t_adv_object_flag const* flag = impl.m_flag.get();

	if (flag != 0 && flag->compute_frame(old_time) != flag->compute_frame(new_time))
		return true;

	t_highlight_subimage const* highlight = impl.m_highlight.get();

	return highlight != 0 && highlight->compute_frame(old_time) != highlight->compute_frame(new_time);
}

VA(0x00403d90, 0x6f)
bool t_abstract_adv_actor::subimage_animates(int subimage) const
{
	t_impl const& impl = *m_impl;

	if (impl.m_highlight.get() != 0)
	{
		if (subimage == 0)
			return impl.m_highlight->get_frame_count() > 1;
		subimage--;
	}
	if (subimage == 0)
		return do_animates();
	assert(subimage == 1);
	assert(impl.m_flag.get() != 0);
	return impl.m_flag->get_frame_count() > 1;
}

bool t_abstract_adv_actor::subimage_is_underlay(int subimage) const
{
	assert(subimage >= 0 && subimage < get_subimage_count());
	return false;
}

VA(0x00403e00, 0xc0)
bool t_abstract_adv_actor::subimage_needs_redrawing(int subimage, unsigned long old_time, unsigned long new_time) const
{
	t_impl const& impl = *m_impl;

	if (impl.m_highlight.get() != 0)
	{
		if (subimage == 0)
		{
			t_highlight_subimage const& highlight = *impl.m_highlight;

			return highlight.compute_frame(old_time) != highlight.compute_frame(new_time);
		}
		subimage--;
	}
	if (subimage == 0)
		return do_needs_redrawing(old_time, new_time);
	assert(subimage == 1);
	assert(impl.m_flag.get() != 0);

	t_adv_object_flag const& flag = *impl.m_flag;

	return flag.compute_frame(old_time) != flag.compute_frame(new_time);
}

// Dead in retail (never called).
t_abstract_adv_actor& t_abstract_adv_actor::operator=(t_abstract_adv_actor const& other)
{
	m_impl = other.m_impl;
	return *this;
}

VA(0x00403ec0, 0xfd)
void t_abstract_adv_actor::on_model_changed()
{
	t_impl const& impl = *m_impl.get_const();

	if (impl.m_flag_color != k_player_gray)
	{
		assert(impl.m_flag.get() != 0);

		t_adv_actor_model const& model = get_model();
		int                      depth = -model.get_footprint_size();

		m_impl->m_flag.reset(new t_adv_object_flag(impl.m_flag_color, model.get_flag_offset(), depth));
	}
}

VA(0x00403fc0, 0x112)
void t_abstract_adv_actor::set_flag_color(t_player_color color)
{
	assert(color >= 0 && color < k_player_color_count);
	if (color == m_impl.get_const()->m_flag_color)
		return;

	t_owned_ptr<t_adv_object_flag> flag;

	if (color != k_player_gray)
	{
		t_adv_actor_model const& model = get_model();
		int                      depth = -model.get_footprint_size();

		flag.reset(new t_adv_object_flag(color, model.get_flag_offset(), depth));
	}

	t_impl& impl = *m_impl;

	impl.m_flag_color = color;
	impl.m_flag.swap(flag);
}

VA(0x004040e0, 0x28)
bool t_abstract_adv_actor::visible_through_obstacles(int subimage) const
{
	t_impl const& impl = *m_impl;

	if (impl.m_highlight.get() != 0)
	{
		if (subimage == 0)
			return false;
		subimage--;
	}
	if (subimage == 0)
		return do_visible_through_obstacles();
	assert(subimage == 1);
	assert(impl.m_flag.get() != 0);
	return false;
}

bool t_abstract_adv_actor::do_visible_through_obstacles() const
{
	return false;
}
