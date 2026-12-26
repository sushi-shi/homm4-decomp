#include "precompiled.h"

// Chosen for the match, not proven: the class is named here, in front of the header that uses it.
class t_window;

#include "dialog_creature_portal.h"

#include "adventure_frame.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "building_traits.h"
#include "create_creature_button.h"
#include "creature_select_window.h"
#include "creature_traits.h"
#include "format_string.h"
#include "handler.h"
#include "portrait_size.h"
#include "toggle_button.h"
#include "town.h"

#include <string>
#include <vector>

DATA_AT(0x00ab9110)
static t_bitmap_group_cache const k_bitmaps("dialog.creature_portal");

static int get_discount_price(t_creature_type type, int discount)
{
	int cost = get_traits(type).cost[k_gold];

	return (cost * (100 - discount) + 50) / 100;
}

VA(0x006ad310, 0x4a8)
t_dialog_creature_portal::t_dialog_creature_portal(t_window* parent, t_adventure_frame* frame, t_town* town,
                                                   t_material_array const& funds, int discount)
	: t_recruit_dialog(parent, frame, town->get_portal_creature(), town->get_portal_population(), funds, k_bitmaps.get(),
	                   get_discount_price(town->get_portal_creature(), discount))
{
	m_button_bitmaps = k_creature_select_bitmaps.get();
	m_town = town;
	m_discount = discount;

	std::string                         name;
	t_screen_point                      position;
	t_handler_1<t_button*>              handler;
	std::vector<t_creature_type> const& types = get_portal_creature_types();
	int                                 i;

	for (i = 0; i < types.size(); i++)
	{
		name = format_string("ring_%i", i + 1);
		position = m_bitmaps->find(name)->get_rect().top_left();

		t_toggle_button* button = new t_toggle_button(position, this, true);

		create_creature_button(button, m_button_bitmaps.get(), get_creature_portrait(types[i], k_small_portrait_size), "",
		                       false, 0);
		button->set_pressed(types[i] == town->get_portal_creature());
		button->set_help_balloon_text(get_creature_name(types[i], 2, false, false));
		button->set_right_click_text(get_traits(types[i]).help_text);
		handler = add_2nd_argument(bound_handler(*this, &t_dialog_creature_portal::select_creature), types[i]);
		button->set_click_handler(handler);
		m_buttons.add(button);
	}
}

VA(0x006adc30, 0x6e)
void t_dialog_creature_portal::select_creature(t_button* button, t_creature_type type)
{
	if (!button->is_pressed())
		return;
	m_town->set_portal_creature(type);
	set_creature(type, m_town->get_portal_population(), get_discount_price(type, m_discount));
}
