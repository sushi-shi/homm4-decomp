#include "precompiled.h"

#include "luck_icon_window.h"

#include "creature_stack.h"
#include "external_string.h"
#include "format_string.h"
#include "morale_icon_window.h"

static t_external_string const k_text_luck("luck.dialog");
static t_external_string const k_text_neutral_luck("neutral_luck.dialog");
static t_external_string const k_text_luck_help("luck.help");

static t_cached_ptr<t_bitmap_group> get_icons(i32 size)
{
	if (size < 44)
		return k_morale_icons_34.get();
	return k_morale_icons_44.get();
}

t_luck_icon_display::t_luck_icon_display(t_screen_rect const& rect, t_window* parent, i32 luck)
	: t_bitmap_group_window(get_icons(rect.height()), rect.top_left(), 0, parent)
{
	set_value(luck);
	set_right_click_text(k_text_luck_help);
}

void t_luck_icon_display::set_value(i32 luck)
{
	std::string text;

	set_frame(format_string("%i luck", luck));
	if (luck != 0)
		text = format_string("%+i ", luck) + k_text_luck.get();
	else
		text = k_text_neutral_luck;
	set_help_balloon_text(text);
}

void t_luck_icon_window::set_creature(t_creature_stack const* creature)
{
	if (m_creature == creature)
		return;
	m_creature = creature;
	update();
}

void t_luck_icon_window::update()
{
	if (m_creature == NULL)
		return;
	set_value(m_creature->get_luck());
}
