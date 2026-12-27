#include "stdafx.h"

#include "editor_system_adv_object.h"

#include "editor_adv_object_visitor.h"

VA(0x005b5fd0, 0x21)
void t_editor_system_adv_object::accept(t_editor_adv_object_visitor& visitor)
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}

VA(0x005b6000, 0x21)
void t_editor_system_adv_object::accept(t_editor_adv_object_visitor& visitor) const
{
	if (!visitor.visit(*this))
		t_editor_stationary_adv_object::accept(visitor);
}
