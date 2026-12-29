#include "precompiled.h"

#include "editor_coliseum.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"

namespace
{
	t_editor_adv_object_type_registration<t_editor_coliseum> const k_registration(k_adv_object_coliseum);
}

void t_editor_coliseum::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

void t_editor_coliseum::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

std::unique_ptr<t_abstract_adv_object> t_editor_coliseum::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_editor_coliseum(*this));
}
