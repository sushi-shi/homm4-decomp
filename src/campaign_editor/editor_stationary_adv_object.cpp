#include "precompiled.h"

#include "editor_stationary_adv_object.h"

#include "adv_object_model.h"
#include "adv_object_strings.h"
#include "editor_adv_object_visitor.h"

void t_editor_stationary_adv_object::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_adv_object::accept(visitor);
}

void t_editor_stationary_adv_object::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_adv_object::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_stationary_adv_object::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_stationary_adv_object(*this));
}

std::string t_editor_stationary_adv_object::get_name() const
{
	t_adv_object_model const& model = get_model();
	std::string               name;

	::get_name(model.get_qualified_type()).swap(name);
	if (!name.empty())
		return name;
	return get_model_name();
}
