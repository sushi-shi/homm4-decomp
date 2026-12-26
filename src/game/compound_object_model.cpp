#include "precompiled.h"

// FLAGGED FOR CLEANUP (accepted for 100%): the class is named once more here. With it the type
// information and the adjustors of this file stand in the original's order.
class t_paletted_16_layer;
#include "compound_object_model.h"

#include "battlefield_size.h"
#include "bitmap_group.h"
#include "bitmap_layer.h"
#include "rational.h"
#include "scale_bitmap.h"

t_object_segment::t_object_segment(t_combat_object_model_root const& model, int footprint_size, t_map_point_2d const& offset,
                                   t_image_sequence_base_base const& sequence, t_bitmap_group const& frames)
	: t_image_sequence(sequence, frames), t_combat_object_model_root(model)
{
	m_footprint_size = footprint_size;
	m_segment_offset = offset;
}

VA(0x00638af0, 0x85)
t_screen_point get_base_point(t_map_point_3d const& point, double scale)
{
	t_screen_point result;

	// A cell is 32 pixels wide and 16 high.
	result.x = point.column * 16 * scale - point.row * 16 * scale;
	result.y = point.row * 8 * scale + point.column * 8 * scale;
	result.y = result.y - point.height * scale;
	return result;
}

// Cuts the area of the lines out of every picture.
static void copy_bitmaps(t_bitmap_group const& source, t_bitmap_group& result, t_screen_point const& origin,
                         std::vector<t_bitmap_line> const& lines)
{
	for (int i = 0; i < source.size(); i++)
	{
		t_bitmap_layer const& layer = source[i];
		t_bitmap_layer*       copy = layer.copy(origin, lines);

		result.push_back(copy);
	}
}

// Cuts the picture into segments, each of them for a square of the ground. Rows go to the lower
// left and columns to the lower right, so that a square looks like this, at the height of the
// obstacle:
//
//            top          A segment has the lines from `top` down, the first one also those above it.
//          /     \        Where another segment follows on one of the four sides, that side is the
//      left       right   edge. Where none follows behind, the segment goes on to the end of the
//          \     /        picture. Where none follows in front, it has the wall of the obstacle below
//           bottom        that side, down to the last line.
//
// What lies flat on the ground is divided, too, although nothing can stand between its parts. See
// remove_underlays in battlefield_window.cpp for what comes of it.
//
// Retail bug: a side goes two pixels to the left or right with each line, whatever the scale is,
// but here it is less than two on screens smaller than 1280x1024. There the segments part beside
// the true edge, up to four pixels for each cell of their length, and what lies between may cover
// a creature that should stand in front of it.
VA(0x00638b80, 0xb70)
t_compound_object_model::t_compound_object_model(t_combat_object_model_24 const& model, double scale)
{
	t_bitmap_group frames;

	m_type = model.get_type();
	if (scale == 1.0)
		frames = t_bitmap_group(model.get_frames());
	else
	{
		t_bitmap_group_24 frames_24 = model.get_frames();

		frames_24.offset(model.get_offset());
		scale_group(frames_24, frames, scale);
		frames.offset(-model.get_offset());
	}
	m_footprint_size = model.get_footprint_size();

	int segment_size;

	if (model.blocks_movement() || model.is_underlay() || model.get_type() == k_obstacle_special
	    || model.get_type() == k_obstacle_castle_tower)
		segment_size = greatest_common_divisor(m_footprint_size.row, m_footprint_size.column);
	else
		segment_size = 1;
	if ((segment_size == m_footprint_size.row && segment_size == m_footprint_size.column) || m_footprint_size.row == 0
	    || m_footprint_size.column == 0)
	{
		t_object_segment* segment = new t_object_segment(model, segment_size, t_map_point_2d(0, 0), model, frames);

		m_segments.push_back(segment);
		return;
	}

	t_map_point_3d             map_point(0, 0, 0);
	t_screen_rect              rect = frames.get_rect();
	t_screen_point             origin;
	t_screen_point             segment_top;
	t_screen_point             segment_left;
	t_screen_point             segment_right;
	t_screen_point             segment_bottom;
	std::vector<t_bitmap_line> lines;
	int                        image_width = rect.width();
	t_map_point_2d             left_offset(segment_size, 0);
	t_map_point_2d             right_offset(0, segment_size);
	t_map_point_2d             bottom_offset(segment_size, segment_size);
	t_bitmap_line              line;
	int                        top_x;
	int                        top_height;
	int                        bottom_height;
	int                        distance;
	int                        i;

	map_point.height = model.get_height();
	for (map_point.row = 0; map_point.row < m_footprint_size.row; map_point.row += segment_size)
	{
		for (map_point.column = 0; map_point.column < m_footprint_size.column; map_point.column += segment_size)
		{
			segment_top = get_base_point(map_point, scale) - model.get_offset();
			segment_left = get_base_point(map_point + left_offset, scale) - model.get_offset();
			segment_right = get_base_point(map_point + right_offset, scale) - model.get_offset();
			segment_bottom = get_base_point(map_point + bottom_offset, scale) - model.get_offset();
			lines.clear();
			origin.x = rect.left;
			top_x = segment_top.x - rect.left;
			segment_left.x -= rect.left;
			segment_right.x -= rect.left;
			if (map_point.row == 0 && map_point.column == 0)
			{
				origin.y = rect.top;
				line.left = 0;
				line.right = image_width;
				for (i = rect.top; i < segment_top.y; i++)
					lines.push_back(line);
			}
			else
				origin.y = segment_top.y;

			top_height = segment_left.y - segment_top.y;
			for (i = 0; i < top_height; i++)
			{
				distance = (i + 1) * 2 * scale;
				if (map_point.column == 0)
					line.left = 0;
				else
					line.left = top_x - distance;
				if (map_point.row == 0)
					line.right = image_width;
				else
					line.right = top_x + distance;
				lines.push_back(line);
			}

			bottom_height = segment_bottom.y - segment_top.y - top_height;
			for (i = 0; i < bottom_height; i++)
			{
				distance = (i + 1) * 2 * scale;
				if (map_point.row + segment_size != m_footprint_size.row)
					line.left = segment_left.x + distance;
				else if (map_point.column == 0)
					line.left = 0;
				else
					line.left = segment_left.x;
				if (map_point.column + segment_size != m_footprint_size.column)
					line.right = segment_right.x - distance;
				else if (map_point.row == 0)
					line.right = image_width;
				else
					line.right = segment_right.x;
				lines.push_back(line);
			}
			if (map_point.row + segment_size == m_footprint_size.row || map_point.column + segment_size == m_footprint_size.column)
			{
				if (map_point.row + segment_size != m_footprint_size.row)
					line.left = top_x;
				else if (map_point.column == 0)
					line.left = 0;
				else
					line.left = segment_left.x;
				if (map_point.column + segment_size != m_footprint_size.column)
					line.right = top_x;
				else if (map_point.row == 0)
					line.right = image_width;
				else
					line.right = segment_right.x;
				for (i = segment_top.y + bottom_height + top_height; i < rect.bottom; i++)
					lines.push_back(line);
			}

			t_bitmap_group segment_frames;

			copy_bitmaps(frames, segment_frames, origin, lines);
			if (segment_frames.get_rect().width() == 0)
				continue;
			else
			{
				t_object_segment* segment
				    = new t_object_segment(model, segment_size, map_point << 4, model, segment_frames);

				segment_top.y += map_point.height * scale;
				segment->set_offset(-segment_top);
				m_segments.push_back(segment);
			}
		}
	}
}

VA(0x00639740, 0x50)
t_compound_object_model::~t_compound_object_model()
{
}
