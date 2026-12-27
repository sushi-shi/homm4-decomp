#include "stdafx.h"

#include "editor_obelisk.h"

#include "editor_adv_object_type_factory.h"
#include "editor_adv_object_visitor.h"

namespace
{
	t_editor_adv_object_type_registration<t_editor_obelisk> const k_registration(k_adv_object_obelisk);
}

VA(0x0057e3d0, 0x24)
void t_editor_obelisk::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x0057e400, 0x24)
void t_editor_obelisk::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x0057e430, 0x106)
std::auto_ptr<t_abstract_adv_object> t_editor_obelisk::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_editor_obelisk(*this));
}
