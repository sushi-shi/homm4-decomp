#include "stdafx.h"

#include "editor_coliseum.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"

namespace
{
	t_editor_adv_object_type_registration<t_editor_coliseum> const k_registration(k_adv_object_coliseum);
}

VA(0x00572170, 0x24)
void t_editor_coliseum::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x005721a0, 0x24)
void t_editor_coliseum::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x005721d0, 0x106)
std::auto_ptr<t_abstract_adv_object> t_editor_coliseum::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_coliseum(*this));
}
