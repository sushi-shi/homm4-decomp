// Map objects and the installed groups of object palettes.
#ifndef EDITOR_OBJECTS_H
#define EDITOR_OBJECTS_H

#include <memory>

#include "adv_map_point.h"
#include "editor_adv_object.h"
#include "player_color.h"

class t_adv_object_palette_metagroup;
class t_editor_adventure_map;

namespace editor
{
	class t_document;

	bool load_palettes(t_adv_object_palette_metagroup& palettes);
	std::unique_ptr<t_editor_adv_object> copy_object(t_editor_adv_object const& source);
	bool can_place(t_editor_adventure_map const& map, t_editor_adv_object const& object, t_level_map_point_2d const& pos);
	i32 place_map_object(t_editor_adventure_map& map, std::unique_ptr<t_editor_adv_object> object,
	                     t_level_map_point_2d const& pos);
	i32 place_object(t_document& document, std::unique_ptr<t_editor_adv_object> object, t_level_map_point_2d const& pos);
	bool move_object(t_document& document, i32 id, t_level_map_point_2d const& pos);
	void replace_object(t_document& document, i32 id, std::unique_ptr<t_editor_adv_object> object);
	std::unique_ptr<t_editor_adv_object> take_object(t_editor_adventure_map& map, i32 id);
	void set_owner(t_editor_adv_object& object, t_player_color color);
}

#endif
