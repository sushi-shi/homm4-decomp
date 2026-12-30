#include "precompiled.h"

#include "overlay_adv_object_image.h"

#include "adv_object_image_visitor.h"
#include "streambuf_operators.h"

#include <algorithm>
#include <assert.h>

namespace
{
	int const k_version_with_image_version = 1;
	int const k_version_without_shadow_depths = 2;
	int const k_version = k_version_without_shadow_depths;
}

// Retail bug: the opacity is lost, the object is always drawn as if it were 15.
VA(0x007cc3c0, 0xa9)
void t_overlay_adv_object_subimage::draw_to(int frame_num, t_screen_rect const& rect,
                                            t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point,
                                            int opacity) const
{
	get_image().draw_column_to(get_column(), frame_num, rect, bitmap, point, k_opaque_alpha);
}

VA(0x007cc470, 0x4a)
void t_overlay_adv_object_subimage::draw_to(int frame_num, t_abstract_bitmap<unsigned short>& bitmap,
                                            t_screen_point const& point) const
{
	get_image().draw_column_to(get_column(), frame_num, bitmap, point);
}

t_overlay_adv_object_image_base_base::t_overlay_adv_object_image_base_base(t_screen_rect const& rect)
{
	int left = get_left_col(rect.left);
	int right = get_right_col(rect.right);

	m_column_depth_offsets.resize(right - left, 0);
}

// The columns at the ends count for everything beyond them.
int t_overlay_adv_object_image_base_base::get_column_depth_offset(int column) const
{
	column -= get_left_column();
	if (column < 0)
		column = 0;
	else if (column >= m_column_depth_offsets.size())
		column = m_column_depth_offsets.size() - 1;
	return m_column_depth_offsets[column];
}

// Dead in retail (never called).
void t_overlay_adv_object_image_base_base::set_column_depth_offset(int column, int depth_offset)
{
	column -= get_left_column();
	assert(column >= 0 && column < m_column_depth_offsets.size());
	m_column_depth_offsets[column] = depth_offset;
}

t_screen_rect t_overlay_adv_object_image_base_base::get_column_rect(int column) const
{
	t_screen_rect image_rect = get_image_rect();
	t_screen_rect column_rect;

	column_rect.left = column * k_column_width;
	column_rect.top = image_rect.top;
	column_rect.right = column_rect.left + k_column_width;
	column_rect.bottom = image_rect.bottom;
	return intersection(image_rect, column_rect);
}

// Before version 2 there is a depth for the columns under the shadow as well.
VA(0x007cc590, 0x627)
bool t_overlay_adv_object_image_base_base::read_version(std::streambuf& stream, int version,
                                                        t_screen_rect const& old_rect)
{
	try
	{
		int             count = get<unsigned long>(stream);
		std::deque<int> column_depth_offsets(count);

		for (std::deque<int>::iterator offset = column_depth_offsets.begin(); offset != column_depth_offsets.end(); ++offset)
			*offset = get<short>(stream);
		if (version < k_version_without_shadow_depths)
		{
			int old_left = get_left_col(old_rect.left);
			int old_right = get_right_col(old_rect.right);

			if (column_depth_offsets.size() != old_right - old_left)
				return false;

			t_screen_rect rect = get_image_rect();
			int           left = get_left_col(rect.left);
			int           right = get_right_col(rect.right);

			if (right < old_right)
				column_depth_offsets.erase(column_depth_offsets.end() - (old_right - right), column_depth_offsets.end());
			if (left > old_left)
				column_depth_offsets.erase(column_depth_offsets.begin(), column_depth_offsets.begin() + (left - old_left));
		}
		if (column_depth_offsets.size() != get_right_column() - get_left_column())
			return false;
		m_column_depth_offsets.swap(column_depth_offsets);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

// Dead in retail (never called).
bool t_overlay_adv_object_image_base_base::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned long>(stream, m_column_depth_offsets.size());
		for (std::deque<int>::const_iterator offset = m_column_depth_offsets.begin(); offset != m_column_depth_offsets.end(); ++offset)
			put<short>(stream, *offset);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

// Columns that stay keep their depth, the others get 0.
//
// Column 0 begins at x 0, and what lies left of that has negative numbers:
//
//     x         -64     -32      0       32      64
//                |  -2   |  -1   |   0   |   1   |
//     old rect         +--------------+                -40 .. 20: columns -2, -1, 0
//     depths         a       b       c
//     new rect              +----------------+         -20 .. 45: columns -1, 0, 1
//     depths                 b       c       0
VA(0x007ccbc0, 0x8a6)
void t_overlay_adv_object_image_base_base::on_rect_changed(t_screen_rect const& old_rect, t_screen_rect const& new_rect)
{
	int old_left = get_left_col(old_rect.left);
	int old_right = get_right_col(old_rect.right);
	int new_left = get_left_col(new_rect.left);
	int new_right = get_right_col(new_rect.right);

	if (old_left >= new_right || new_left >= old_right)
	{
		m_column_depth_offsets.resize(new_right - new_left, 0);
		std::fill(m_column_depth_offsets.begin(), m_column_depth_offsets.end(), 0);
		return;
	}
	if (new_left < old_left)
		m_column_depth_offsets.insert(m_column_depth_offsets.begin(), old_left - new_left, 0);
	else if (new_left > old_left)
		m_column_depth_offsets.erase(m_column_depth_offsets.begin(), m_column_depth_offsets.begin() + new_left - old_left);
	if (new_right > old_right)
		m_column_depth_offsets.insert(m_column_depth_offsets.end(), new_right - old_right, 0);
	else if (new_right < old_right)
		m_column_depth_offsets.erase(m_column_depth_offsets.end() - (old_right - new_right), m_column_depth_offsets.end());
}

VA(0x007cd470, 0xc4)
t_overlay_adv_object_image_24::t_overlay_adv_object_image_24()
	: t_overlay_adv_object_image_base<t_simple_adv_object_image_24, t_overlay_adv_object_image_24,
                                      t_overlay_adv_object_subimage_24>(*this)
{
}

t_overlay_adv_object_image_24::t_overlay_adv_object_image_24(t_overlay_adv_object_image_24 const& other)
	: t_overlay_adv_object_image_base<t_simple_adv_object_image_24, t_overlay_adv_object_image_24,
                                      t_overlay_adv_object_subimage_24>(other, *this)
{
}

t_overlay_adv_object_image_24::t_overlay_adv_object_image_24(t_simple_adv_object_image_24 const& other)
	: t_overlay_adv_object_image_base<t_simple_adv_object_image_24, t_overlay_adv_object_image_24,
                                      t_overlay_adv_object_subimage_24>(other, *this)
{
}

void t_overlay_adv_object_image_24::accept(t_adv_object_image_visitor_24& visitor)
{
	visitor.visit(*this);
}

void t_overlay_adv_object_image_24::accept(t_adv_object_image_visitor_24& visitor) const
{
	visitor.visit(*this);
}

VA(0x007cd7b0, 0x139)
std::auto_ptr<t_adv_object_image_24> t_overlay_adv_object_image_24::clone() const
{
	return std::auto_ptr<t_adv_object_image_24>(new t_overlay_adv_object_image_24(*this));
}

VA(0x007cd910, 0x124)
std::auto_ptr<t_adv_object_image> t_overlay_adv_object_image_24::clone_as_16() const
{
	return std::auto_ptr<t_adv_object_image>(new t_overlay_adv_object_image(*this));
}

VA(0x007cdad0, 0x141)
bool t_overlay_adv_object_image_24::read(std::streambuf& stream)
{
	int version;

	try
	{
		version = get<unsigned short>(stream);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return read_version(stream, version);
}

// Before version 1 there is the body of a simple image of version 0.
VA(0x007cdc20, 0xdd)
bool t_overlay_adv_object_image_24::read_version(std::streambuf& stream, int version)
{
	bool ok;

	if (version < 0 || version > k_version)
		return false;
	if (version >= k_version_with_image_version)
		ok = t_simple_adv_object_image_24::read(stream);
	else
		ok = t_simple_adv_object_image_24::read_version(stream, 0);
	return ok
	    && t_overlay_adv_object_image_base_base::read_version(stream, version, get_extent(get_rect(), get_shadow_rect()));
}

// Dead in retail (never called).
bool t_overlay_adv_object_image_24::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return t_simple_adv_object_image_24::write(stream) && t_overlay_adv_object_image_base_base::write(stream);
}

t_overlay_adv_object_image::t_overlay_adv_object_image()
	: t_overlay_adv_object_image_base<t_simple_adv_object_image, t_overlay_adv_object_image,
                                      t_overlay_adv_object_subimage>(*this)
{
}

t_overlay_adv_object_image::t_overlay_adv_object_image(t_overlay_adv_object_image const& other)
	: t_overlay_adv_object_image_base<t_simple_adv_object_image, t_overlay_adv_object_image,
                                      t_overlay_adv_object_subimage>(other, *this)
{
}

t_overlay_adv_object_image::t_overlay_adv_object_image(t_overlay_adv_object_image_24 const& other)
	: t_overlay_adv_object_image_base<t_simple_adv_object_image, t_overlay_adv_object_image,
                                      t_overlay_adv_object_subimage>(other, *this)
{
}

t_overlay_adv_object_image::t_overlay_adv_object_image(t_simple_adv_object_image const& other)
	: t_overlay_adv_object_image_base<t_simple_adv_object_image, t_overlay_adv_object_image,
                                      t_overlay_adv_object_subimage>(other, *this)
{
}

void t_overlay_adv_object_image::accept(t_adv_object_image_visitor& visitor)
{
	visitor.visit(*this);
}

void t_overlay_adv_object_image::accept(t_adv_object_image_visitor& visitor) const
{
	visitor.visit(*this);
}

VA(0x007cde90, 0x139)
std::auto_ptr<t_adv_object_image> t_overlay_adv_object_image::clone() const
{
	return std::auto_ptr<t_adv_object_image>(new t_overlay_adv_object_image(*this));
}

void t_overlay_adv_object_image::draw_column_to(int column, int frame_num, t_screen_rect const& rect,
                                                t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& point,
                                                int opacity) const
{
	assert(column >= get_left_column() && column < get_right_column());

	t_screen_rect column_rect = get_rect();

	column_rect.left = column * k_column_width;
	column_rect.right = column_rect.left + k_column_width;
	if (intersect(column_rect, rect))
		draw_to(frame_num, intersection(column_rect, rect), bitmap, point, opacity);
}

void t_overlay_adv_object_image::draw_column_to(int column, int frame_num, t_abstract_bitmap<unsigned short>& bitmap,
                                                t_screen_point const& point) const
{
	assert(column >= get_left_column() && column < get_right_column());

	t_screen_rect column_rect = get_rect();

	column_rect.left = column * k_column_width;
	column_rect.right = column_rect.left + k_column_width;
	draw_to(frame_num, column_rect, bitmap, point, k_opaque_alpha);
}
