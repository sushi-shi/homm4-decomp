#include "stdafx.h"

#include "editor_adv_artifact.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"
#include "artifact_properties.h"

namespace
{
	t_editor_adv_object_type_registration<t_editor_adv_artifact> const k_registration(k_adv_object_artifact);
}

VA(0x0053e3b0, 0x24)
void t_editor_adv_artifact::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x0053e3e0, 0x24)
void t_editor_adv_artifact::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

// Chosen for the match, not proven: the named auto_ptr result.
//
// Evidence: the clone calls the editor object copy constructor at 0x53e520. Returning the
// temporary directly inlines that copy and loses the separate constructor.
VA(0x0053e410, 0x105)
std::auto_ptr<t_abstract_adv_object> t_editor_adv_artifact::clone() const
{
	std::auto_ptr<t_abstract_adv_object> result(new t_editor_adv_artifact(*this));

	return result;
}

// Evidence: folded with the equal function of t_editor_creature_dwelling at 0x00574890.
t_artifact_type t_editor_adv_artifact::get_artifact_type() const
{
	return t_artifact_type(get_model().get_qualified_type().major_subtype());
}

VA(0x0053e590, 0x2b)
std::string t_editor_adv_artifact::get_name() const
{
	return ::get_name(get_artifact_type(), false);
}
