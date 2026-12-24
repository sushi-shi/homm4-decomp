#include "precompiled.h"

#include "skill_icon.h"

#include "creature_ability_properties.h"
#include "mouse_event.h"
#include "simple_dialog.h"
#include "skill_properties.h"

#include "va.h"

VA(0x00851980, 0x103)
t_skill_icon::t_skill_icon(t_screen_rect const& rect, t_window* parent)
	: t_bitmap_layer_window(0, rect.top_left(), parent, true)
{
	m_size = rect.height();
	initialize();
}

VA(0x00851b80, 0x110)
t_skill_icon::t_skill_icon(t_skill const& skill, t_screen_rect const& rect, t_window* parent)
	: t_bitmap_layer_window(0, rect.top_left(), parent, true)
{
	m_size = rect.height();
	initialize();
	set_skill(skill);
}

void t_skill_icon::initialize()
{
	m_skill.type = k_skill_none;
	m_skill.mastery = k_mastery_none;
	m_ability = k_ability_none;
	m_mastery_window = new t_bitmap_layer_window(0, t_screen_point(0, 0), this, true);
}

VA(0x00851c90, 0x28a)
void t_skill_icon::set_ability(t_creature_ability ability)
{
	if (m_ability == ability && m_skill.type == k_skill_none)
		return;
	m_skill.type = k_skill_none;
	m_skill.mastery = k_mastery_none;
	m_ability = ability;
	m_mastery_window->set_visible(false);
	m_mastery_window->set_bitmap(0, false);
	if (m_ability == k_ability_none)
	{
		set_bitmap(0, false);
		set_help_balloon_text("");
		return;
	}

	t_screen_point origin = to_parent(get_screen_rect().top_left());

	m_icons = get_ability_icons(m_size);
	set_bitmap(m_icons->find(get_ability_keyword(ability)), origin);
	set_help_balloon_text(get_ability_name(ability));
}

VA(0x00851f20, 0x333)
void t_skill_icon::set_skill(t_skill const& skill)
{
	if (skill.type == m_skill.type && skill.mastery == m_skill.mastery && m_ability == k_ability_none)
		return;
	m_skill = skill;
	m_ability = k_ability_none;
	if (skill.type == k_skill_none || skill.mastery == k_mastery_none)
	{
		set_bitmap(0, false);
		set_help_balloon_text("");
		return;
	}

	t_screen_point               origin = to_parent(get_screen_rect().top_left());
	t_screen_point               mastery_origin(0, 0);
	t_cached_ptr<t_bitmap_group> icons;

	icons = get_skill_icons(skill.type, m_size);
	m_mastery_window->set_bitmap(icons->find(get_mastery_keyword(skill.mastery)), mastery_origin);
	m_mastery_window->set_visible(true);
	m_icons = icons;
	set_bitmap(icons->find(get_keyword(skill.type)), origin);
	set_help_balloon_text(get_name(skill));
}

VA(0x00852260, 0x89)
void t_skill_icon::right_button_up(t_mouse_event const& event)
{
	if (!m_popup_text.empty())
		show_popup_text(m_popup_text, this);
	else if (m_skill.type != k_skill_none)
		show_popup_text(::get_help_text(m_skill), this);
	else if (m_ability != k_ability_none)
		show_popup_text(get_ability_help(m_ability), this);
}
