// The wall that the editor puts where a level of the map is solid rock. Nobody places it by hand.
#ifndef EDITOR_ROCK_TERRAIN_WALL_H
#define EDITOR_ROCK_TERRAIN_WALL_H

#include "editor_system_adv_object.h"

class t_editor_rock_terrain_wall : public t_editor_system_adv_object
{
public:
	t_editor_rock_terrain_wall(std::string const& model_name)
		: t_editor_system_adv_object(model_name)
	{
	}
	t_editor_rock_terrain_wall(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_system_adv_object(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
}; // SIZE(t_editor_rock_terrain_wall, 0x18)

#endif
