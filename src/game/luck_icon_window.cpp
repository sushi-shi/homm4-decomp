#include "precompiled.h"

#include "luck_icon_window.h"

#include "creature_stack.h"
#include "external_string.h"
#include "format_string.h"
#include "morale_icon_window.h"

#include "va.h"

DATA(0x00abde88)
static t_external_string const k_luck_text("luck.dialog");
DATA(0x00abde70)
static t_external_string const k_neutral_luck_text("neutral_luck.dialog");
DATA(0x00abde58)
static t_external_string const k_luck_help("luck.help");

static t_cached_ptr<t_bitmap_group> get_icons(int size)
{
	if (size < 44)
		return k_morale_icons_34.get();
	return k_morale_icons_44.get();
}

VA(0x0075d210, 0x21a)
t_luck_icon_display::t_luck_icon_display(t_screen_rect const& rect, t_window* parent, int luck)
	: t_bitmap_group_window(get_icons(rect.height()), rect.top_left(), 0, parent)
{
	set_value(luck);
	set_right_click_text(k_luck_help);
}

VA(0x0075d4f0, 0x22d)
void t_luck_icon_display::set_value(int luck)
{
	std::string text;

	set_frame(format_string("%i luck", luck));
	if (luck != 0)
		text = format_string("%+i ", luck) + k_luck_text.get();
	else
		text = k_neutral_luck_text;
	set_help_balloon_text(text);
}

VA(0x0075d720, 0x2e)
void t_luck_icon_window::set_creature(t_creature_stack const* creature)
{
	if (m_creature == creature)
		return;
	m_creature = creature;
	if (m_creature != 0)
		set_value(m_creature->get_luck());
}

VA(0x0075d750, 0x20)
void t_luck_icon_window::update()
{
	if (m_creature != 0)
		set_value(m_creature->get_luck());
}
