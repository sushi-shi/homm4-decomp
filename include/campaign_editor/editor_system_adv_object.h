// What the editor itself puts on its map.
#ifndef EDITOR_SYSTEM_ADV_OBJECT_H
#define EDITOR_SYSTEM_ADV_OBJECT_H

#include "editor_stationary_adv_object.h"

class t_editor_system_adv_object : public t_editor_stationary_adv_object
{
public:
	t_editor_system_adv_object(std::string const& model_name)
		: t_editor_stationary_adv_object(model_name)
	{
	}
	t_editor_system_adv_object(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_stationary_adv_object(model)
	{
	}

	virtual void accept(t_editor_adv_object_visitor& visitor);
	virtual void accept(t_editor_adv_object_visitor& visitor) const;
}; // SIZE(t_editor_system_adv_object, 0x18)

#endif
