// An object of the editor's map that stands still and is drawn from a model.
//
// Evidence: the complete object locators for the tables at 0x73d924 and 0x73d8a4
// put t_editor_adv_object first and t_abstract_adv_object at offset 0x14.
#ifndef EDITOR_STATIONARY_ADV_OBJECT_H
#define EDITOR_STATIONARY_ADV_OBJECT_H

#include "abstract_stationary_adv_object.h"
#include "editor_adv_object.h"

class t_editor_stationary_adv_object : public t_editor_adv_object, public t_abstract_stationary_adv_object
{
public:
	t_editor_stationary_adv_object(std::string const& model_name)
		: t_abstract_stationary_adv_object(model_name)
	{
	}
	t_editor_stationary_adv_object(t_resource_cache<t_adv_object_model> const& model)
		: t_abstract_stationary_adv_object(model)
	{
	}

	using t_abstract_stationary_adv_object::accept;
	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual std::string                          get_name() const; // of its type, or of its model if the type has none
}; // SIZE(t_editor_stationary_adv_object, 0x18)

#endif
