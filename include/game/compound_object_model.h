// The image of an object of the battlefield, cut into the segments that are drawn on their own, so
// that a creature can stand in front of one end and behind the other: squares as large as length
// and width allow, or single cells if creatures can walk through the object.
//
// Evidence: the constructors 0x00638b80 and the destructors give the layout, 0x9c and 0x1c bytes;
// the names of the functions are those of the debug build.
#ifndef COMPOUND_OBJECT_MODEL_H
#define COMPOUND_OBJECT_MODEL_H

#include <vector>

#include "combat_object_model.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "image_sequence.h"
#include "map_point_2d.h"
#include "map_point_3d.h"
#include "screen_point.h"

class t_object_segment : public t_counted_object, public t_image_sequence, public t_combat_object_model_root
{
public:
	t_object_segment(t_combat_object_model_root const& model, int footprint_size, t_map_point_2d const& offset,
	                 t_image_sequence_base_base const& sequence, t_bitmap_group const& frames);

	int get_footprint_size() const
	{
		return m_footprint_size;
	}
	t_map_point_2d const& get_segment_offset() const // in parts of a cell
	{
		return m_segment_offset;
	}

protected:
	int            m_footprint_size;
	t_map_point_2d m_segment_offset;
}; // SIZE(t_object_segment, 0x9c)

class t_compound_object_model
{
public:
	t_compound_object_model(t_combat_object_model_24 const& model, double scale);
	~t_compound_object_model();

	t_map_point_2d const& get_footprint_size() const
	{
		return m_footprint_size;
	}
	std::vector<t_counted_ptr<t_object_segment> > const& get_segments() const
	{
		return m_segments;
	}
	int get_frame_count() const
	{
		return m_segments[0]->get_frame_count();
	}
	t_obstacle_type get_type() const
	{
		return m_type;
	}

protected:
	t_map_point_2d                                m_footprint_size;
	std::vector<t_counted_ptr<t_object_segment> > m_segments;
	t_obstacle_type                               m_type;
}; // SIZE(t_compound_object_model, 0x1c)

// Where a point of the battlefield, in cells, lies on the screen, from the point 0.
t_screen_point get_base_point(t_map_point_3d const& point, double scale);

#endif
