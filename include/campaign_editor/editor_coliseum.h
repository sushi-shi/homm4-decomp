// A coliseum of the editor's map.
#ifndef EDITOR_COLISEUM_H
#define EDITOR_COLISEUM_H

#include "editor_stationary_adv_object.h"

class t_editor_coliseum : public t_editor_stationary_adv_object
{
public:
	t_editor_coliseum(std::string const& model_name)
		: t_editor_stationary_adv_object(model_name)
	{
	}
	t_editor_coliseum(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_stationary_adv_object(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
}; // SIZE(t_editor_coliseum, 0x18)

#endif
