// Drag from a vertex to change the height of the ground around it.
#ifndef EDITOR_ELEVATION_H
#define EDITOR_ELEVATION_H

#include <map>
#include <memory>

#include "adv_map_point.h"
#include "vector_set.h"

class t_editor_adventure_map;
class t_editor_adv_object;

namespace editor
{
	using t_height_map = std::map<t_map_point_2d, i32>;
	class t_document;

	struct t_elevation_options
	{
		i32 size;
		i32 distance;
	};

	class t_elevation
	{
	public:
		t_elevation(t_document& document, t_level_map_point_2d const& center, i32 y, t_elevation_options options);
		~t_elevation();
		void drag(i32 y);

	private:
		class t_impl;
		std::unique_ptr<t_impl> m_impl;
	};

	struct t_ground_changes
	{
		t_vector_set<t_map_point_2d> tiles;
		std::map<i32, i32> objects;
	};

	t_ground_changes apply_ground(t_editor_adventure_map& map, i32 level, t_height_map const& heights);
	// Placement flattens the ground underneath buildings and grades the slopes around them.
	t_height_map ground_for(t_editor_adventure_map const& map, t_editor_adv_object const& object,
	                        t_level_map_point_2d const& pos, i32 moving = -1);
}

#endif
