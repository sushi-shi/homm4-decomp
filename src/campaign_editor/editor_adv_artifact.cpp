#include "editor_adv_artifact.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "artifact_properties.h"

namespace
{
	t_editor_adv_object_type_registration<t_editor_adv_artifact> const k_registration(k_adv_object_artifact);
}

void t_editor_adv_artifact::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

void t_editor_adv_artifact::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

// Ours, not proven: the named auto_ptr result.
std::unique_ptr<t_abstract_adv_object> t_editor_adv_artifact::clone() const
{
	std::unique_ptr<t_abstract_adv_object> result(new t_editor_adv_artifact(*this));

	return result;
}

t_artifact_type t_editor_adv_artifact::get_artifact_type() const
{
	return t_artifact_type(get_model().get_qualified_type().major_subtype());
}

std::string t_editor_adv_artifact::get_name() const
{
	return ::get_name(get_artifact_type(), false);
}
