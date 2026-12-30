#include "precompiled.h"

#include "abstract_stationary_adv_object.h"

#include <assert.h>
#include <limits>
#include <stdlib.h>
#include <string.h>

#include "abstract_adv_object_visitor.h"
#include "abstract_resource_cache.h"
#include "adv_object_flag.h"
#include "adv_object_model.h"
#include "adv_object_model_cache.h"
#include "bitmap_layer.h"
#include "resource_traits.h"
#include "strip_resource_name.h"
#include "tile_size.h"

namespace
{

unsigned long pick_time_offset(int frames_per_second, int frame_count)
{
	return rand() % (1000 / frames_per_second * frame_count);
}

// The flag gets the depth of the foremost picture that it touches, and so it is drawn over it.
std::auto_ptr<t_adv_object_flag> create_flag_subimage(t_adv_object_model const& model, t_player_color color)
{
	if (!model.has_flag() || color == k_player_gray)
		return std::auto_ptr<t_adv_object_flag>(NULL);

	t_screen_point            position = model.get_flag_offset();
	t_screen_rect             rect = t_adv_object_flag::get_flag_extent() + position;
	bool                      is_covered = false;
	int                       depth_offset = std::numeric_limits<int>::max();
	t_adv_object_image const& image = model.get_image();
	int                       count = image.get_subimage_count();
	int                       i;

	for (i = 0; i < count; i++)
	{
		t_adv_object_subimage const& subimage = image.get_subimage(i);

		if (subimage.is_underlay() || !intersect(rect, subimage.get_rect()))
			continue;
		is_covered = true;

		int subimage_offset = subimage.get_depth_offset();

		if (subimage_offset < depth_offset)
			depth_offset = subimage_offset;
	}
	if (!is_covered)
		depth_offset = -(position.y / (k_adventure_tile_height / 2));
	return std::auto_ptr<t_adv_object_flag>(new t_adv_object_flag(color, position, depth_offset));
}

} // namespace

namespace abstract_stationary_adv_object_details
{

class t_impl
{
public:
	t_impl();
	t_impl(t_impl const& other);

	t_impl& operator=(t_impl const& other);

	int                          compute_frame(unsigned long time) const;
	// The flag comes after the subimages of the model.
	t_adv_object_subimage const& get_subimage(int subimage) const;
	t_adv_object_subimage const& get_subimage(int subimage, unsigned long time, int& frame) const;
	int                          get_subimage_count() const
	{
		return m_flag_subimage + (m_flag.get() != NULL);
	}
	void                         set_model(t_resource_cache<t_adv_object_model> const& model);

	t_cached_ptr<t_adv_object_model> m_model;
	int                              m_flag_subimage;
	std::string                      m_model_name; // of the resource
	unsigned long                    m_time_offset; // so that not all objects of a kind move in step
	t_player_color                   m_flag_color;
	t_owned_ptr<t_adv_object_flag>   m_flag; // NULL without a flag
};

t_impl::t_impl()
	: m_flag_subimage(0), m_time_offset(0), m_flag_color(k_player_gray)
{
}

VA(0x00411bd0, 0x184)
t_impl::t_impl(t_impl const& other)
	: m_model(other.m_model), m_flag_subimage(other.m_flag_subimage), m_model_name(other.m_model_name),
	  m_time_offset(other.m_time_offset), m_flag_color(other.m_flag_color)
{
	if (other.m_flag.get() != NULL)
		m_flag.reset(new t_adv_object_flag(*other.m_flag));
}

int t_impl::compute_frame(unsigned long time) const
{
	t_adv_object_model const& model = *m_model;
	int                       frame_count = model.get_image().get_frame_count();

	return (time + m_time_offset) * model.get_frames_per_second() / 1000 % frame_count;
}

t_adv_object_subimage const& t_impl::get_subimage(int subimage) const
{
	if (m_flag.get() != NULL && subimage == m_flag_subimage)
		return *m_flag;
	return m_model->get_image().get_subimage(subimage);
}

t_adv_object_subimage const& t_impl::get_subimage(int subimage, unsigned long time, int& frame) const
{
	if (m_flag.get() != NULL && subimage == m_flag_subimage)
	{
		frame = m_flag->compute_frame(time);
		return *m_flag;
	}
	frame = compute_frame(time);
	return m_model->get_image().get_subimage(subimage);
}

VA(0x00411d60, 0x16c)
void t_impl::set_model(t_resource_cache<t_adv_object_model> const& model)
{
	t_cached_ptr<t_adv_object_model> new_model = model.get();

	assert(new_model.get() != NULL);

	t_owned_ptr<t_adv_object_flag> flag(create_flag_subimage(*new_model, m_flag_color));

	m_model_name = model.get_name();
	m_model = new_model;
	m_flag_subimage = m_model->get_image().get_subimage_count();
	m_time_offset = pick_time_offset(new_model->get_frames_per_second(), new_model->get_image().get_frame_count());
	m_flag.swap(flag);
}

// Dead in retail (never called).
t_impl& t_impl::operator=(t_impl const& other)
{
	t_owned_ptr<t_adv_object_flag> flag;

	if (other.m_flag.get() != NULL)
		flag.reset(new t_adv_object_flag(*other.m_flag));
	m_model = other.m_model;
	m_flag_subimage = other.m_flag_subimage;
	m_model_name = other.m_model_name;
	m_time_offset = other.m_time_offset;
	m_flag_color = other.m_flag_color;
	m_flag.swap(flag);
	return *this;
}

} // namespace abstract_stationary_adv_object_details

using abstract_stationary_adv_object_details::t_impl;

VA(0x00411f00, 0x4b)
t_abstract_stationary_adv_object::t_abstract_stationary_adv_object(t_abstract_stationary_adv_object const& other)
	: m_impl(other.m_impl)
{
}

VA(0x00411f50, 0x194)
t_abstract_stationary_adv_object::t_abstract_stationary_adv_object(std::string const& model_name)
{
	set_model(model_name);
}

// Dead in retail (never called).
t_abstract_stationary_adv_object::t_abstract_stationary_adv_object(t_resource_cache<t_adv_object_model> const& model)
{
	set_model(model);
}

VA(0x004120f0, 0xed)
t_abstract_stationary_adv_object::~t_abstract_stationary_adv_object()
{
}

VA(0x004121e0, 0x12)
void t_abstract_stationary_adv_object::accept(t_abstract_adv_object_visitor& visitor)
{
	visitor.visit(*this);
}

VA(0x00412200, 0x12)
void t_abstract_stationary_adv_object::accept(t_abstract_adv_object_visitor& visitor) const
{
	visitor.visit(*this);
}

VA(0x00412220, 0x36)
bool t_abstract_stationary_adv_object::animates() const
{
	t_impl const& impl = *m_impl;

	return impl.m_model->get_image().get_frame_count() > 1
	    || (impl.m_flag.get() != NULL && impl.m_flag->get_frame_count() > 1);
}

VA(0x00412260, 0x5c)
void t_abstract_stationary_adv_object::draw_shadow_to(unsigned long time, t_screen_rect const& clip,
                                                      t_abstract_bitmap<unsigned short>& destination,
                                                      t_screen_point const& point) const
{
	t_impl const& impl = *m_impl;

	impl.m_model->get_image().draw_shadow_to(impl.compute_frame(time), clip, destination, point);
}

VA(0x004122c0, 0x57)
void t_abstract_stationary_adv_object::draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination,
                                                      t_screen_point const& point) const
{
	t_impl const& impl = *m_impl;

	impl.m_model->get_image().draw_shadow_to(impl.compute_frame(time), destination, point);
}

// The opacity is not used: only an actor can be drawn with less.
VA(0x00412320, 0x87)
void t_abstract_stationary_adv_object::draw_subimage_to(int subimage, unsigned long time, t_screen_rect const& clip,
                                                        t_abstract_bitmap<unsigned short>& destination,
                                                        t_screen_point const& point, int opacity) const
{
	int                          frame;
	t_adv_object_subimage const& image = m_impl->get_subimage(subimage, time, frame);

	image.draw_to(frame, clip, destination, point, k_opaque_alpha);
}

VA(0x004123b0, 0x80)
void t_abstract_stationary_adv_object::draw_subimage_to(int subimage, unsigned long time,
                                                        t_abstract_bitmap<unsigned short>& destination,
                                                        t_screen_point const& point) const
{
	int                          frame;
	t_adv_object_subimage const& image = m_impl->get_subimage(subimage, time, frame);

	image.draw_to(frame, destination, point);
}

// The flag does not wave here and in the function below: it always has its first frame.
VA(0x00412430, 0x81)
void t_abstract_stationary_adv_object::draw_to(unsigned long time, t_screen_rect const& clip,
                                               t_abstract_bitmap<unsigned short>& destination,
                                               t_screen_point const& point) const
{
	t_impl const& impl = *m_impl;

	impl.m_model->get_image().draw_to(impl.compute_frame(time), clip, destination, point, k_opaque_alpha);
	if (impl.m_flag.get() != NULL)
		impl.m_flag->draw_to(0, clip, destination, point, k_opaque_alpha);
}

VA(0x004124c0, 0x73)
void t_abstract_stationary_adv_object::draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& destination,
                                               t_screen_point const& point) const
{
	t_impl const& impl = *m_impl;

	impl.m_model->get_image().draw_to(impl.compute_frame(time), destination, point);
	if (impl.m_flag.get() != NULL)
		impl.m_flag->draw_to(0, destination, point);
}

VA(0x00412540, 0x7)
t_footprint const& t_abstract_stationary_adv_object::get_footprint() const
{
	return get_model();
}

t_adv_object_model const& t_abstract_stationary_adv_object::get_model() const
{
	return *m_impl->m_model;
}

namespace
{
	std::string const k_prefix = t_resource_traits<t_adv_object_model_24>::prefix;
	std::string const k_extension = ".h4d"; // Dead in retail (never read)
}

VA(0x00412720, 0x17e)
std::string t_abstract_stationary_adv_object::get_model_name() const
{
	std::string result = m_impl->m_model_name;

	assert(strncmp(result.c_str(), k_prefix.c_str(), k_prefix.size()) == 0);
	result = strip_prefix(result);
	result = strip_extension(result);
	return result;
}

VA(0x004128a0, 0x91)
t_screen_rect t_abstract_stationary_adv_object::get_rect() const
{
	t_impl const& impl = *m_impl;
	t_screen_rect result = impl.m_model->get_image().get_rect();

	if (impl.m_flag.get() != NULL)
		result = get_extent(result, impl.m_flag->get_rect());
	return result;
}

VA(0x00412940, 0xd4)
t_screen_rect t_abstract_stationary_adv_object::get_rect(unsigned long time) const
{
	t_impl const& impl = *m_impl;
	t_screen_rect result = impl.m_model->get_image().get_rect(impl.compute_frame(time));

	if (impl.m_flag.get() != NULL)
	{
		t_adv_object_flag const& flag = *impl.m_flag;

		result = get_extent(result, flag.get_rect(flag.compute_frame(time)));
	}
	return result;
}

VA(0x00412a20, 0x1d)
t_screen_rect t_abstract_stationary_adv_object::get_shadow_rect() const
{
	return m_impl->m_model->get_image().get_shadow_rect();
}

VA(0x00412a40, 0x54)
t_screen_rect t_abstract_stationary_adv_object::get_shadow_rect(unsigned long time) const
{
	t_impl const& impl = *m_impl;

	return impl.m_model->get_image().get_shadow_rect(impl.compute_frame(time));
}

VA(0x00412aa0, 0x18)
int t_abstract_stationary_adv_object::get_subimage_count() const
{
	t_impl const& impl = *m_impl;

	return impl.m_flag_subimage + (impl.m_flag.get() != NULL);
}

VA(0x00412ac0, 0x33)
int t_abstract_stationary_adv_object::get_subimage_depth_offset(int subimage) const
{
	return m_impl->get_subimage(subimage).get_depth_offset();
}

VA(0x00412b00, 0x4a)
t_screen_rect t_abstract_stationary_adv_object::get_subimage_rect(int subimage) const
{
	return m_impl->get_subimage(subimage).get_rect();
}

VA(0x00412b50, 0x7d)
t_screen_rect t_abstract_stationary_adv_object::get_subimage_rect(int subimage, unsigned long time) const
{
	int                          frame;
	t_adv_object_subimage const& image = m_impl->get_subimage(subimage, time, frame);

	return image.get_rect(frame);
}

VA(0x00412bd0, 0x8e)
bool t_abstract_stationary_adv_object::hit_test(unsigned long time, t_screen_point const& point) const
{
	t_impl const& impl = *m_impl;

	if (impl.m_model->get_image().hit_test(impl.compute_frame(time), point))
		return true;
	if (impl.m_flag.get() != NULL)
	{
		t_adv_object_flag const& flag = *impl.m_flag;

		return flag.hit_test(flag.compute_frame(time), point);
	}
	return false;
}

VA(0x00412c60, 0x10)
bool t_abstract_stationary_adv_object::is_decorative() const
{
	return get_model().get_qualified_type().get() == k_adv_object_decorative;
}

VA(0x00412c70, 0x74)
bool t_abstract_stationary_adv_object::needs_redrawing(unsigned long old_time, unsigned long new_time) const
{
	t_impl const& impl = *m_impl;

	return impl.compute_frame(new_time) != impl.compute_frame(old_time);
}

VA(0x00412cf0, 0xca)
void t_abstract_stationary_adv_object::set_model(std::string const& name)
{
	assert(strncmp(name.c_str(), k_prefix.c_str(), k_prefix.size()) != 0);
	m_impl->set_model(get_adv_object_model_cache(name));
}

void t_abstract_stationary_adv_object::set_model(t_resource_cache<t_adv_object_model> const& model)
{
	m_impl->set_model(model);
}

VA(0x00412dc0, 0x3f)
bool t_abstract_stationary_adv_object::subimage_animates(int subimage) const
{
	t_impl const& impl = *m_impl;

	assert(subimage >= 0 && subimage < impl.get_subimage_count());
	if (subimage == impl.m_flag_subimage)
	{
		assert(impl.m_flag.get() != NULL);
		return impl.m_flag->get_frame_count() > 1;
	}
	return impl.m_model->get_image().get_frame_count() > 1;
}

VA(0x00412e00, 0x33)
bool t_abstract_stationary_adv_object::subimage_is_underlay(int subimage) const
{
	return m_impl->get_subimage(subimage).is_underlay();
}

VA(0x00412e40, 0xa9)
bool t_abstract_stationary_adv_object::subimage_needs_redrawing(int subimage, unsigned long old_time,
                                                                unsigned long new_time) const
{
	t_impl const& impl = *m_impl;

	assert(subimage >= 0 && subimage < impl.get_subimage_count());
	if (subimage == impl.m_flag_subimage)
	{
		assert(impl.m_flag.get() != NULL);

		t_adv_object_flag const& flag = *impl.m_flag;

		return flag.compute_frame(new_time) != flag.compute_frame(old_time);
	}
	return impl.compute_frame(new_time) != impl.compute_frame(old_time);
}

VA(0x00412ef0, 0x43)
t_abstract_stationary_adv_object& t_abstract_stationary_adv_object::operator=(t_abstract_stationary_adv_object const& other)
{
	m_impl = other.m_impl;
	return *this;
}

VA(0x00412f40, 0xe5)
void t_abstract_stationary_adv_object::set_flag_color(t_player_color color)
{
	// Evidence: places and lengths of both are those of the debug build, the words are ours.
	assert(color >= 0 && color < k_player_color_count);
	if (color == m_impl.get_const()->m_flag_color)
		return;

	t_impl& impl = *m_impl;

	if (impl.m_flag.get() == NULL)
		impl.m_flag = create_flag_subimage(*impl.m_model, color);
	else
	{
		assert(impl.m_model->has_flag());
		if (color != k_player_gray)
			impl.m_flag->set_color(color);
		else
			impl.m_flag.reset();
	}
	impl.m_flag_color = color;
}
