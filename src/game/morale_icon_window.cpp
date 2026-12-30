#include "precompiled.h"

#include "morale_icon_window.h"

#include "creature_array.h"
#include "creature_stack.h"
#include "external_string.h"
#include "format_string.h"

extern t_bitmap_group_cache const k_morale_icons_44("icons.morale.44");
extern t_bitmap_group_cache const k_morale_icons_34("icons.morale.34");

static t_external_string const k_text_morale("morale.dialog");
static t_external_string const k_text_neutral_morale("neutral_morale.dialog");
static t_external_string const k_text_morale_help("morale.help");

static t_cached_ptr<t_bitmap_group> get_icons(int size)
{
	if (size < 44)
		return k_morale_icons_34.get();
	return k_morale_icons_44.get();
}

t_morale_icon_display::t_morale_icon_display(t_screen_rect const& rect, t_window* parent, int morale)
	: t_bitmap_group_window(get_icons(rect.height()), rect.top_left(), 0, parent)
{
	set_value(morale);
	set_right_click_text(k_text_morale_help);
}
void t_morale_icon_display::set_value(int morale)
{
	std::string text;

	if (morale < -k_max_morale)
		morale = -k_max_morale;
	if (morale > k_max_morale)
		morale = k_max_morale;
	set_frame(format_string("%i morale", morale));
	if (morale != 0)
		text = format_string("%+i ", morale) + k_text_morale.get();
	else
		text = k_text_neutral_morale;
	set_help_balloon_text(text);
}

t_morale_icon_window::t_morale_icon_window(t_screen_rect const& rect, t_window* parent)
	: t_morale_icon_display(rect, parent, 0)
{
	m_creature = NULL;
	m_army = NULL;
}

void t_morale_icon_window::set_creature(t_creature_stack const* creature, t_creature_array const* army)
{
	if (m_creature == creature && m_army == army)
		return;
	m_creature = creature;
	m_army = army;
	update();
}

void t_morale_icon_window::update()
{
	if (m_creature == NULL || m_army == NULL)
		return;
	set_value(m_creature->get_morale(*m_army));
}
