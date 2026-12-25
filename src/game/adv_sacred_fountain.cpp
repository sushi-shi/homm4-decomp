#include "precompiled.h"

#include "adv_sacred_fountain.h"

#include "basic_dialog.h"
#include "dialog_magic_gem.h"
#include "hero.h"
#include "keyword_replacer.h"
#include "object_registration.h"
#include "va.h"

namespace
{
	int const k_bonus = 3;

	DATA(0x00a97e88)
	t_object_registration<t_adv_sacred_fountain> const k_registration(k_adv_object_sacred_grove);
}

VA(0x00468790, 0x157)
t_adv_sacred_fountain::t_adv_sacred_fountain(std::string const& model_name)
	: t_single_use_object(model_name)
{
}

VA(0x00468980, 0x149)
std::string t_adv_sacred_fountain::add_icons(t_basic_dialog* dialog, std::string const& text,
                                             std::vector<t_hero*> const& heroes)
{
	dialog->add_spell_points(k_bonus);
	return replace_keywords(text, "%spell points", "3");
}

VA(0x00468ad0, 0x12)
void t_adv_sacred_fountain::visit(t_hero* hero)
{
	add_to_spell_points(hero, k_bonus);
}
