#include "precompiled.h"

#include "spell_icon_window.h"

#include "mouse_event.h"
#include "simple_dialog.h"
#include "spell_icon.h"
#include "spell_properties.h"

t_spell_icon_window::t_spell_icon_window(t_spell spell, t_screen_rect const& rect, t_window* parent)
	: t_bitmap_layer_cache_window(t_cached_ptr<t_bitmap_layer>(), rect.top_left(), parent, true)
{
	m_size = rect.height();
	m_spell = k_spell_none;
	set_spell(spell);
}

void t_spell_icon_window::right_button_up(t_mouse_event const& event)
{
	if (m_spell == k_spell_none)
		return;
	show_popup_text(get_spell_help(m_spell), event.screen_point);
}

void t_spell_icon_window::set_spell(t_spell spell)
{
	if (spell == m_spell)
		return;
	m_spell = spell;
	set_visible(spell != k_spell_none);
	if (spell != k_spell_none)
	{
		set_bitmap(get_spell_icon(spell, m_size), false);
		set_help_balloon_text(get_spell_name(spell));
	}
}
