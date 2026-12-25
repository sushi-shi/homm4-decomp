// The ring with the portrait of a creature that fights.
#include "precompiled.h"
#include "combat_creature_icon.h"

#include "combat_window.h"
#include "dialog_combat_creature.h"
#include "va.h"

VA(0x005fc160, 0x38)
t_combat_creature_icon::t_combat_creature_icon(t_screen_rect const& rect, t_window* parent, t_combat_window* combat_window)
	: t_creature_icon_window(rect, parent, 0, false), m_combat_window(combat_window)
{
}

VA(0x005fc320, 0xf1)
void t_combat_creature_icon::right_button_up(t_mouse_event const& event)
{
	if (m_creature == 0)
		return;

	t_screen_point point;

	point = m_combat_window->to_client(event.screen_point);
	// Dead in retail (never read):
	t_dialog_combat_creature* dialog
	    = new t_dialog_combat_creature(m_creature, m_combat_window->get_battlefield(), point, m_combat_window,
	                                   m_combat_window->get_client_rect());
}

VA(0x005fc440, 0x5e)
void t_combat_creature_icon::set_creature(t_combat_creature const* creature, bool as_living)
{
	m_creature = creature;
	t_creature_icon_window::set_creature(creature, as_living);
}

VA(0x005fc4a0, 0x2f)
void t_combat_creature_icon::clear_creature()
{
	m_creature = 0;
	t_creature_icon_window::clear_creature();
}
