#include "stdafx.h"

#include "edit_adv_spell_artifact.h"

#include <iostream>

#include "editor_adv_spell_artifact.h"
#include "select_spell.h"

VA(0x004e9af0, 0xa9)
bool edit_adv_spell_artifact(CWnd* parent, t_editor_adv_spell_artifact& object, t_edit_adv_object_context const& context)
{
	t_spell spell = object.get_spell();

	if (!select_spell(parent, spell, ~std::bitset<k_spell_count>()))
		return false;
	if (spell == object.get_spell())
		return false;
	object.set_spell(spell);
	return true;
}
