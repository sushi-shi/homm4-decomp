#include "precompiled.h"
#include "combat_area_shader.h"

#include <memory.h>

#include "battlefield.h"
#include "battlefield_window.h"
#include "combat_area_shader_map.h"
#include "combat_window.h"
#include "owned_ptr.h"
#include "shared_array.h"

VA(0x005e79a0, 0x68)
t_combat_area_shader::t_combat_area_shader(t_battlefield* battlefield)
	: t_abstract_combat_object(battlefield)
{
	// A third of k_opaque_alpha. The grid and the quicksand set their own.
	set_alpha(*battlefield, 5);
}

VA(0x005e7a30, 0x94)
t_combat_area_shader::~t_combat_area_shader()
{
}

// Fills the mask between two lines, one column of pixels after the other. Both lines begin in the
// same column and end in the same one farther to the right, so the two sides are upright.
VA(0x005e85a0, 0xb8)
static void fill_trapezoid(unsigned char* mask, int width, int height, unsigned char color, t_screen_point upper_left,
                           t_screen_point upper_right, t_screen_point lower_left, t_screen_point lower_right)
{
	// Fixed point, with 16 bits for the fraction.
	int upper_step = ((upper_left.y - upper_right.y) << 16) / (upper_left.x - upper_right.x);
	int lower_step = ((lower_left.y - lower_right.y) << 16) / (lower_left.x - lower_right.x);
	int upper = upper_left.y << 16;
	int lower = lower_left.y << 16;

	for (int x = upper_left.x; x <= upper_right.x; x++)
	{
		if (x >= 0 && x < width)
		{
			for (int y = upper >> 16; y <= lower >> 16; y++)
			{
				if (y >= 0 && y < height)
					mask[y * width + x] = color;
			}
		}
		upper += upper_step;
		lower += lower_step;
	}
}

// Lays the colors of the map over its cells: draws them into a mask, and makes a layer of the rows
// of it that are not empty. A cell is drawn as two halves with upright sides:
//
//	             upper  (row, column)
//	              /|\
//	            /  |  \
//	    left  /    |    \  right
//	          \    |    /
//	(row + 1,   \  |  /   (row, column + 1)
//	  column)     \|/
//	             lower  (row + 1, column + 1)
//
// Retail bug: the last row and the last column of pixels of the window never get a color. The right
// and the bottom edge of a rectangle lie outside, and the area is cut to the size less 1.
//
// The left and the right edge of the area lie half a cell too far inside: the corners of the bounds
// are right without the steps (0, 1) and (1, 0). Nobody sees it, because the map makes its bounds
// too large (t_combat_area_shader_map::set).
//
// Evidence: the Mac version, too, counts row_count itself down behind the loop.
//
// Evidence: the first two statements are those of clear(), but no call of it: inside of a copy of
// clear() only 32 tuples would be left for t_owned_ptr::reset(), which costs 56, and the game has
// it expanded.
VA(0x005e7ad0, 0xa5d)
void t_combat_area_shader::set_area(t_combat_area_shader_map const& map, t_battlefield& battlefield)
{
	if (get_list_position() != NULL)
		battlefield.invalidate(*this);
	if (m_layer.get() != NULL)
		m_layer.reset();
	if (map.is_empty())
		return;

	t_battlefield_window* window = battlefield.get_combat_window()->get_battlefield_window();
	t_map_point_2d        point;
	t_screen_rect         area;

	// The part of the window that the cells cover.
	if (battlefield.is_valid(map.get_bounds().top_left))
	{
		area.top = battlefield.cell_to_screen_point(map.get_bounds().top_left).y;
		if (area.top < 0)
			area.top = 0;
	}
	else
		area.top = 0;
	if (battlefield.is_valid(map.get_bounds().bottom_right))
	{
		area.bottom = battlefield.cell_to_screen_point(map.get_bounds().bottom_right + t_map_point_2d(1, 1)).y;
		if (area.bottom >= window->get_height())
			area.bottom = window->get_height() - 1;
	}
	else
		area.bottom = window->get_height() - 1;
	if (battlefield.is_valid(map.get_bounds().bottom_left()))
	{
		area.left = battlefield.cell_to_screen_point(map.get_bounds().bottom_left() + t_map_point_2d(0, 1)).x;
		if (area.left < 0)
			area.left = 0;
	}
	else
		area.left = 0;
	if (battlefield.is_valid(map.get_bounds().top_right()))
	{
		area.right = battlefield.cell_to_screen_point(map.get_bounds().top_right() + t_map_point_2d(1, 0)).x;
		if (area.right >= window->get_width())
			area.right = window->get_width() - 1;
	}
	else
		area.right = window->get_width() - 1;

	int                          height = area.height();
	int                          width = area.width();
	int                          size = height * width;
	t_owned_array<unsigned char> mask(new unsigned char[size]);

	memset(mask.get(), t_combat_area_shader_map::k_no_color, size);
	for (point.row = map.get_bounds().top(); point.row < map.get_bounds().bottom(); point.row++)
	{
		for (point.column = map.get_bounds().left(); point.column < map.get_bounds().right(); point.column++)
		{
			if (!battlefield.is_valid(point))
				continue;

			unsigned char color = map.get_cells().get(point);

			if (color == t_combat_area_shader_map::k_no_color)
				continue;

			t_screen_point upper = battlefield.cell_to_screen_point(point);
			t_screen_point left_corner = battlefield.cell_to_screen_point(point + t_map_point_2d(1, 0));
			t_screen_point right_corner = battlefield.cell_to_screen_point(point + t_map_point_2d(0, 1));
			t_screen_point lower = battlefield.cell_to_screen_point(point + t_map_point_2d(1, 1));

			upper -= area.top_left();
			left_corner -= area.top_left();
			right_corner -= area.top_left();
			lower -= area.top_left();
			fill_trapezoid(mask.get(), width, height, color, left_corner, upper, left_corner, lower);
			fill_trapezoid(mask.get(), width, height, color, upper, right_corner, lower, right_corner);
		}
	}

	t_owned_array<t_bitmap_row>   rows(new t_bitmap_row[area.height()]);
	t_shared_array<unsigned char> data(new unsigned char[size]);
	int                           row_count = 0;
	int                           offset = 0;
	t_screen_rect                 rect(area);

	// Each row begins with its first pixel and ends with its last one. The empty rows above
	// and below are not needed.
	for (int y = 0; y < height; y++)
	{
		t_bitmap_row& row = rows[row_count];

		row.offset = offset;
		row.left = 0;
		row.right = area.width();
		while (row.left < width && mask[y * width + row.left] == t_combat_area_shader_map::k_no_color)
			row.left++;
		if (row.left == width)
		{
			if (row_count == 0)
			{
				rect.top++;
				continue;
			}
		}
		else
		{
			while (row.right > row.left && mask[y * width + row.right - 1] == t_combat_area_shader_map::k_no_color)
				row.right--;
			int row_width = row.get_width();

			memcpy(&data[offset], &mask[y * width + row.left], row_width);
			offset += row_width;
		}
		row_count++;
	}

	// From here on this is the number of the last row.
	row_count--;
	while (row_count >= 0 && rows[row_count].get_width() == 0)
	{
		row_count--;
		rect.bottom--;
	}
	if (row_count == -1)
		return;

	t_shared_array<unsigned char> alpha_mask;

	m_layer.reset(new t_paletted_16_layer("", rect, 1, map.get_colors(), rows.get(), data, alpha_mask));
	set_screen_position(t_screen_point(0, 0));
	if (get_list_position() != NULL)
		battlefield.invalidate(*this);
}

VA(0x005e8660, 0x32)
void t_combat_area_shader::clear(t_battlefield& battlefield)
{
	if (get_list_position() != NULL)
		battlefield.invalidate(*this);
	if (m_layer.get() != NULL)
		m_layer.reset();
}

bool t_combat_area_shader::blocks_movement() const
{
	return false;
}

void t_combat_area_shader::draw_shadow_to(unsigned long time, t_screen_rect const& source, t_abstract_bitmap<unsigned short>& bitmap,
                                          t_screen_point const& position) const
{
}

void t_combat_area_shader::draw_shadow_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap,
                                          t_screen_point const& position) const
{
}

VA(0x005e86a0, 0x88)
void t_combat_area_shader::draw_to(unsigned long time, t_screen_rect const& source, t_abstract_bitmap<unsigned short>& bitmap,
                                   t_screen_point const& position) const
{
	if (m_layer.get() != NULL)
		m_layer->draw_to(source, bitmap, position, get_alpha());
}

VA(0x005e8730, 0x86)
void t_combat_area_shader::draw_to(unsigned long time, t_abstract_bitmap<unsigned short>& bitmap,
                                   t_screen_point const& position) const
{
	if (m_layer.get() != NULL)
		m_layer->draw_to(bitmap, position, get_alpha());
}

static int const k_shader_depth = 10000; // the name is ours

// Drawn after what lies on the ground, which has k_underlay_depth in its depth, and before all that
// stands, whose depth is 0 or less. So it need not be an underlay itself.
VA(0x005e87c0, 0x6)
int t_combat_area_shader::get_depth() const
{
	return k_shader_depth;
}

int t_combat_area_shader::get_footprint_size() const
{
	return 0;
}

int t_combat_area_shader::get_height() const
{
	return 0;
}

t_combat_object_type t_combat_area_shader::get_object_type() const
{
	return k_combat_object_unsaved;
}

VA(0x005e87d0, 0x41)
t_screen_rect t_combat_area_shader::get_rect() const
{
	if (m_layer.get() == NULL)
		return t_screen_rect();
	return m_layer->get_rect();
}

VA(0x005e8820, 0x11)
t_screen_rect t_combat_area_shader::get_rect(unsigned long time) const
{
	return get_rect();
}

t_screen_rect t_combat_area_shader::get_shadow_rect() const
{
	return t_screen_rect();
}

t_screen_rect t_combat_area_shader::get_shadow_rect(unsigned long time) const
{
	return t_screen_rect();
}

bool t_combat_area_shader::hit_test(unsigned long time, t_screen_point const& point) const
{
	return false;
}

bool t_combat_area_shader::is_animated() const
{
	return false;
}

bool t_combat_area_shader::is_underlay() const
{
	return false;
}

bool t_combat_area_shader::needs_redrawing(unsigned long old_time, unsigned long new_time) const
{
	return false;
}

void t_combat_area_shader::on_placed()
{
}

void t_combat_area_shader::on_removed()
{
}

void t_combat_area_shader::place_during_read(t_battlefield& battlefield)
{
}

bool t_combat_area_shader::read(t_combat_reader& reader)
{
	return true;
}

bool t_combat_area_shader::write(t_combat_writer& writer) const
{
	return true;
}
