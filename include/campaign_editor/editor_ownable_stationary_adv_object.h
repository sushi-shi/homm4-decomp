// An object of the editor's map that stands still and flies the flag of its owner.
//
// Evidence: the names of the members are ours.
#ifndef EDITOR_OWNABLE_STATIONARY_ADV_OBJECT_H
#define EDITOR_OWNABLE_STATIONARY_ADV_OBJECT_H

#include "editor_ownable_adv_object.h"
#include "editor_stationary_adv_object.h"

class t_editor_ownable_stationary_adv_object : public t_editor_stationary_adv_object, public t_editor_ownable_adv_object
{
public:
	t_editor_ownable_stationary_adv_object(std::string const& model_name)
		: t_editor_stationary_adv_object(model_name)
	{
	}
	t_editor_ownable_stationary_adv_object(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_stationary_adv_object(model)
	{
	}

	virtual t_editor_adv_object&       get_object();
	virtual t_editor_adv_object const& get_object() const;
	virtual t_player_color             get_player_color() const;
	virtual void                       set_owner(t_player_color owner);
}; // SIZE(t_editor_ownable_stationary_adv_object, 0x20)

#endif
