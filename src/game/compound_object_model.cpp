#include "precompiled.h"
#include "compound_object_model.h"

#include "battlefield_size.h"
#include "bitmap_group.h"
#include "bitmap_layer.h"
#include "rational.h"
#include "scale_bitmap.h"
#include "va.h"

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

	t_map_point_3d             point(0, 0, 0);
	t_screen_rect              rect = frames.get_rect();
	t_screen_point             origin;
	t_screen_point             top_point;
	t_screen_point             left_point;
	t_screen_point             right_point;
	t_screen_point             bottom_point;
	std::vector<t_bitmap_line> lines;
	int                        width = rect.width();
	t_map_point_2d             left_offset(segment_size, 0);
	t_map_point_2d             right_offset(0, segment_size);
	t_map_point_2d             bottom_offset(segment_size, segment_size);
	t_bitmap_line              line;
	int                        top_x;
	int                        upper_height;
	int                        lower_height;
	int                        distance;
	int                        i;

	point.height = model.get_height();
	for (point.row = 0; point.row < m_footprint_size.row; point.row += segment_size)
	{
		for (point.column = 0; point.column < m_footprint_size.column; point.column += segment_size)
		{
			top_point = get_base_point(point, scale) - model.get_offset();
			left_point = get_base_point(point + left_offset, scale) - model.get_offset();
			right_point = get_base_point(point + right_offset, scale) - model.get_offset();
			bottom_point = get_base_point(point + bottom_offset, scale) - model.get_offset();
			lines.clear();
			origin.x = rect.left;
			top_x = top_point.x - rect.left;
			left_point.x -= rect.left;
			right_point.x -= rect.left;
			if (point.row == 0 && point.column == 0)
			{
				origin.y = rect.top;
				line.left = 0;
				line.right = width;
				for (i = rect.top; i < top_point.y; i++)
					lines.push_back(line);
			}
			else
				origin.y = top_point.y;

			upper_height = left_point.y - top_point.y;
			for (i = 0; i < upper_height; i++)
			{
				distance = (i + 1) * 2 * scale;
				if (point.column == 0)
					line.left = 0;
				else
					line.left = top_x - distance;
				if (point.row == 0)
					line.right = width;
				else
					line.right = top_x + distance;
				lines.push_back(line);
			}

			lower_height = bottom_point.y - top_point.y - upper_height;
			for (i = 0; i < lower_height; i++)
			{
				distance = (i + 1) * 2 * scale;
				if (point.row + segment_size != m_footprint_size.row)
					line.left = left_point.x + distance;
				else if (point.column == 0)
					line.left = 0;
				else
					line.left = left_point.x;
				if (point.column + segment_size != m_footprint_size.column)
					line.right = right_point.x - distance;
				else if (point.row == 0)
					line.right = width;
				else
					line.right = right_point.x;
				lines.push_back(line);
			}
			if (point.row + segment_size == m_footprint_size.row || point.column + segment_size == m_footprint_size.column)
			{
				if (point.row + segment_size != m_footprint_size.row)
					line.left = top_x;
				else if (point.column == 0)
					line.left = 0;
				else
					line.left = left_point.x;
				if (point.column + segment_size != m_footprint_size.column)
					line.right = top_x;
				else if (point.row == 0)
					line.right = width;
				else
					line.right = right_point.x;
				for (i = top_point.y + lower_height + upper_height; i < rect.bottom; i++)
					lines.push_back(line);
			}

			t_bitmap_group segment_frames;

			copy_bitmaps(frames, segment_frames, origin, lines);
			if (segment_frames.get_rect().width() == 0)
				continue;
			else
			{
				t_object_segment* segment
				    = new t_object_segment(model, segment_size, point << 4, model, segment_frames);

				top_point.y += point.height * scale;
				segment->set_offset(-top_point);
				m_segments.push_back(segment);
			}
		}
	}
}

VA(0x00639740, 0x50)
t_compound_object_model::~t_compound_object_model()
{
}
