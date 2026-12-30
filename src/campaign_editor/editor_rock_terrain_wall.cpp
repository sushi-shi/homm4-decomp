#include "fixed_ints.h"
#include "editor_rock_terrain_wall.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"

namespace
{
	// "wall" is the only major subtype of "system_object".
	i32 const k_wall_subtype = 0;

	t_editor_adv_object_type_registration<t_editor_rock_terrain_wall> const k_registration(
		k_adv_object_system_adv_object, k_wall_subtype);
}

std::unique_ptr<t_abstract_adv_object> t_editor_rock_terrain_wall::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_rock_terrain_wall(*this));
}

void t_editor_rock_terrain_wall::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_system_adv_object::accept(visitor);
}

void t_editor_rock_terrain_wall::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_system_adv_object::accept(visitor);
}
