#include "precompiled.h"

#include "morale_icon_window.h"

#include "creature_array.h"
#include "creature_stack.h"
#include "external_string.h"
#include "format_string.h"

#include "va.h"

DATA(0x00abfff8)
extern t_bitmap_group_cache const k_morale_icons_44("icons.morale.44");
DATA(0x00abfff0)
extern t_bitmap_group_cache const k_morale_icons_34("icons.morale.34");

DATA(0x00abffd8)
static t_external_string const k_morale_text("morale.dialog");
DATA(0x00abffc0)
static t_external_string const k_neutral_morale_text("neutral_morale.dialog");
DATA(0x00abffa8)
static t_external_string const k_morale_help("morale.help");

static t_cached_ptr<t_bitmap_group> get_icons(int size);

VA(0x007a2d90, 0x21a)
t_morale_icon_display::t_morale_icon_display(t_screen_rect const& rect, t_window* parent, int morale)
	: t_bitmap_group_window(get_icons(rect.height()), rect.top_left(), 0, parent)
{
	set_value(morale);
	set_right_click_text(k_morale_help);
}

VA(0x007a2fb0, 0x2e)
static t_cached_ptr<t_bitmap_group> get_icons(int size)
{
	if (size < 44)
		return k_morale_icons_34.get();
	return k_morale_icons_44.get();
}

VA(0x007a30a0, 0x243)
void t_morale_icon_display::set_value(int morale)
{
	std::string text;

	if (morale < -10)
		morale = -10;
	else if (morale > 10)
		morale = 10;
	set_frame(format_string("%i morale", morale));
	if (morale != 0)
		text = format_string("%+i ", morale) + k_morale_text.get();
	else
		text = k_neutral_morale_text;
	set_help_balloon_text(text);
}

VA(0x007a32f0, 0x1fe)
t_morale_icon_window::t_morale_icon_window(t_screen_rect const& rect, t_window* parent)
	: t_morale_icon_display(rect, parent, 0)
{
	m_creature = 0;
	m_army = 0;
}

VA(0x007a35b0, 0x43)
void t_morale_icon_window::set_creature(t_creature_stack const* creature, t_creature_array const* army)
{
	if (m_creature == creature && m_army == army)
		return;
	m_creature = creature;
	m_army = army;
	if (m_creature != 0 && m_army != 0)
		set_value(m_creature->get_morale(*m_army));
}

VA(0x007a3600, 0x27)
void t_morale_icon_window::update()
{
	if (m_creature != 0 && m_army != 0)
		set_value(m_creature->get_morale(*m_army));
}
