#include "precompiled.h"

#include "editor_obelisk.h"

#include "adv_object_model.h"
#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"

namespace
{
	t_editor_adv_object_type_registration<t_editor_obelisk> const k_registration(k_adv_object_obelisk);
}

void t_editor_obelisk::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

void t_editor_obelisk::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_obelisk::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_obelisk(*this));
}

t_obelisk_color t_editor_obelisk::get_color() const
{
	return t_obelisk_color(get_model().get_qualified_type().major_subtype());
}
