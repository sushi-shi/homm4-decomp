#include "stdafx.h"

#include "edit_prison.h"

#include "campaign_editor_strings.h"
#include "edit_adv_object_context.h"
#include "edit_hero.h"
#include "editor_prison.h"
#include "external_string.h"

VA(0x0052c490, 0x220)
bool edit_prison(CWnd* parent, t_editor_prison& object, t_edit_adv_object_context const& context)
{
	t_editor_hero hero = object.get_hero();

	if (edit_hero(parent, hero, context, k_prison_property_title))
	{
		object.get_hero() = hero;
		return true;
	}
	return false;
}
