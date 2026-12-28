// An obelisk of the editor's map.
#ifndef EDITOR_OBELISK_H
#define EDITOR_OBELISK_H

#include "editor_stationary_adv_object.h"
#include "obelisk_color.h"

class t_editor_obelisk : public t_editor_stationary_adv_object
{
public:
	t_editor_obelisk(std::string const& model_name)
		: t_editor_stationary_adv_object(model_name)
	{
	}
	t_editor_obelisk(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_stationary_adv_object(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	t_obelisk_color                              get_color() const;
}; // SIZE(t_editor_obelisk, 0x18)

#endif
