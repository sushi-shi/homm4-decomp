// An obstacle or a part of a castle on the battlefield. It consists of the stationary objects for
// the segments of its model, and moves their animation.
//
// Evidence: the constructor 0x00637a90 and read (0x00638360) give the layout, 0x60 bytes; the names
// of the functions are those of the debug build.
#ifndef COMPOUND_OBJECT_H
#define COMPOUND_OBJECT_H

#include <string>
#include <vector>

#include "cached_ptr.h"
#include "combat_saveable_object.h"
#include "compound_object_model.h"
#include "idle_processor.h"
#include "map_point_3d.h"
#include "map_rect_2d.h"

class t_battlefield;
class t_combat_object_model_cache;
class t_stationary_combat_object;

class t_compound_object : public t_combat_saveable_object, public t_idle_processor
{
public:
	t_compound_object();
	t_compound_object(t_battlefield& battlefield); // for a saved game
	t_compound_object(t_combat_object_model_cache const& cache);

	virtual t_combat_object_type get_object_type() const;
	virtual void                 place(t_battlefield& battlefield, t_map_point_2d const& position);
	virtual bool                 read(t_combat_reader& reader);
	virtual void                 remove(t_battlefield& battlefield);
	virtual bool                 write(t_combat_writer& writer) const;

	void                                            enable_animation(bool enable);
	t_map_rect_2d                                   get_cell_rect() const;
	std::vector<t_stationary_combat_object*> const& get_objects() const
	{
		return m_segments;
	}
	bool                                            is_underlay() const
	{
		return m_is_underlay;
	}
	void place_segment(t_battlefield& battlefield, t_stationary_combat_object* object);
	void set_underlay(t_battlefield& battlefield, bool is_underlay);

	virtual void on_idle();

protected:
	bool                                     m_is_animated;
	bool                                     m_is_underlay;
	t_cached_ptr<t_compound_object_model>    m_model;
	std::string                              m_model_name;
	t_map_point_3d                           m_position; // in parts of a cell
	bool                                     m_is_removed;
	std::vector<t_stationary_combat_object*> m_segments;
}; // SIZE(t_compound_object, 0x60)

#endif
