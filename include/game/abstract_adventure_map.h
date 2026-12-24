// The part of the adventure map that only knows tiles and the places and images of objects.
//
// Evidence: only what the units matched so far need is described. The debug map has the names. The order of the virtual
// functions is that of the tables 0x009705dc and 0x00979aec, which go on behind the last one here.
#ifndef ABSTRACT_ADVENTURE_MAP_H
#define ABSTRACT_ADVENTURE_MAP_H

#include "abstract_tile.h"
#include "copy_on_write_ptr.h"
#include "difficulty.h"
#include "screen_point.h"

#include <string>

class t_abstract_adv_object;
struct t_level_map_point_2d;
template <class t_type>
class t_isometric_vertex_map;

class t_abstract_adventure_map
{
public:
	virtual ~t_abstract_adventure_map();

	virtual int compute_height(t_abstract_adv_object const& object, t_level_map_point_2d const& point) const;
	// The objects have numbers. -1 stands for none.
	virtual int                          get_first_object_id() const = 0;
	virtual int                          get_last_object_id() const = 0;
	virtual int                          get_next_object_id(int object_id) const = 0;
	virtual t_abstract_adv_object&       get_object(int object_id) = 0;
	virtual t_abstract_adv_object const& get_object(int object_id) const = 0;

	void           apply_height_map(t_isometric_vertex_map<int> const& heights);
	int            get_num_levels() const;
	int            get_size() const;
	int            get_vertex_row_end(int row) const;
	int            get_vertex_row_start(int row) const;
	bool           is_valid(t_level_map_point_2d const& point) const;
	t_screen_point get_view_size() const;

protected:
	t_abstract_adventure_map();
	t_abstract_adventure_map(t_abstract_adventure_map const& other);

	void set_map_description(std::string const& description);
	void set_map_difficulty(t_difficulty difficulty);
	void set_map_name(std::string const& name);

private:
	class t_impl;

	t_copy_on_write_ptr<t_impl> m_impl;
};

#endif
