#include "precompiled.h"

#include "buy_building_detail.h"

#include "adventure_map.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "building_traits.h"
#include "button.h"
#include "button_cache.h"
#include "buy_building_window.h"
#include "external_string.h"
#include "font.h"
#include "format_string.h"
#include "interface_help.h"
#include "keyword_replacer.h"
#include "material_icons.h"
#include "material_keywords.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "town.h"
#include "town_window.h"

#include "va.h"

extern t_button_cache const    k_buy_button;
extern t_external_string const k_hotkey_buy;

DATA(0x00aa5a38)
static t_bitmap_group_cache const k_bitmaps("dialog.buy_building_detail");
DATA(0x00aa5a28)
t_button_cache const              k_buy_button("button.buy");
DATA(0x00aa5a10)
static t_external_string const    k_text_title("buy_building.title");
DATA(0x00aa59f8)
static t_external_string const    k_text_built("built_building.dialog");
DATA(0x00aa59e0)
static t_external_string const    k_text_not_enough_resources("not_enough_resources_to_build.dialog");
DATA(0x00aa59c8)
static t_external_string const    k_text_already_built("already_built_for_day.dialog");

VA(0x005a3620, 0x14c2)
t_buy_building_detail::t_buy_building_detail(t_town* town, t_town_building building, t_window* parent,
                                             t_adventure_frame* frame)
	: t_window(k_opaque, parent), t_adventure_frame_listener(frame)
{
	t_cached_ptr<t_bitmap_group> bitmaps = k_bitmaps.get();
	t_screen_rect                rect = bitmaps->find("background")->get_rect();
	t_help_block const&          help = get_help_block("town_hall");
	t_bitmap_layer const*        background = bitmaps->find("background");
	t_window*                    background_window = new t_bitmap_layer_window(background, t_screen_point(0, 0), this, true);
	m_bitmaps = k_bitmaps.get();


	t_bitmap_layer const*    layer = bitmaps->find("title");
	t_screen_rect            text_rect = layer->get_rect();
	std::string              text;
	t_building_traits const& traits = get_traits(town->get_type(), building);
	t_text_window*           text_window;

	text = k_text_title;
	text_window = new t_text_window(get_font(text_rect.height()), text_rect, this, text, t_pixel_24(0, 0, 0), false, false);
	text_window->set_center_horizontal(true);
	text_window->set_center_vertical(true);
	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));

	t_screen_point position;

	m_building_icons = g_building_thumbnails[town->get_type()]->get();
	m_material_icons = g_material_icons.get();
	layer = bitmaps->find("thumbnail");

	t_bitmap_layer const* icon = m_building_icons->find(traits.layer_name);

	position = t_screen_point((layer->get_width() - icon->get_width()) / 2, (layer->get_height() - icon->get_height()) / 2);

	t_window* window = new t_bitmap_layer_window(icon, layer->get_rect().top_left() + position, this, true);

	text_rect = bitmaps->find("structure_name")->get_rect();
	text_window = new t_text_window(get_font(14), text_rect, this, traits.name.c_str(), t_pixel_24(0, 0, 0), false, false);
	text_window->set_center_horizontal(true);
	text_window->set_center_vertical(true);
	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));

	layer = bitmaps->find("description");
	text_rect = layer->get_rect();
	text_window = new t_text_window(get_font(18), text_rect, this, traits.help_text, t_pixel_24(0, 0, 0), false, false);
	text_window->set_center_horizontal(true);
	text_window->set_center_vertical(true);
	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));

	t_adventure_map* map = town->get_map();
	int              player_number = map->get_local_player_number();

	layer = bitmaps->find("requirements");
	if (town->has(building))
		text = replace_keywords(k_text_built, "%building", traits.name.c_str());
	else if (town->get_owner_number() != player_number)
		text = k_buy_building_not_owner;
	else if (!town->can_build(building))
		text = town->get_requirements_text(building);
	else if (!town->can_afford(building))
		text = k_text_not_enough_resources;
	else if (town->has_built())
		text = k_text_already_built;
	else
		text = town->get_requirements_text(building);
	text_window = new t_text_window(get_font(19), layer->get_rect(), this, text, t_pixel_24(0, 0, 0), false, false);
	text_window->set_center_horizontal(true);
	text_window->set_center_vertical(true);
	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));

	t_button* button;

	if (!town->has(building) && town->can_build(building) && town->can_buy(building)
	    && town->get_owner_number() == player_number)
	{
		layer = bitmaps->find("buy_button");
		button = new t_button(k_buy_button.get(), layer->get_rect().top_left(), this, "");
		button->set_click_handler(bound_handler(*this, &t_buy_building_detail::buy));
		set_help(button, help, "buy");
		button->add_hotkey(t_key_event(k_hotkey_buy.c_str()[0], 0));
	}
	layer = bitmaps->find("cancel_button");
	button = new t_button(g_cancel_button.get(), layer->get_rect().top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_buy_building_detail::cancel));
	set_help(button, help, "cancel");
	button->add_hotkey(t_key_event(k_key_escape, 0));
	create_material_icons(traits.cost);
	rect += t_screen_point((parent->get_width() - rect.width()) / 2, (parent->get_height() - rect.height()) / 2);
	init(rect);
}

void t_buy_building_detail::buy(t_button* button)
{
	m_modal_result = 1;
	close(true);
}

void t_buy_building_detail::cancel(t_button* button)
{
	m_modal_result = 0;
	close(true);
}

void t_buy_building_detail::close_dialog()
{
	if (is_open())
		cancel(0);
}

VA(0x005a4c50, 0x658)
void t_buy_building_detail::create_material_icons(t_material_array const& cost)
{
	int count = 0;
	int i;

	for (i = 0; i < k_material_count; i++)
	{
		if (cost[i] > 0)
			count++;
	}
	if (count == 0)
		return;

	int                 number;
	t_screen_rect       rect;
	t_screen_rect       icon_rect;
	t_screen_rect       text_rect;
	t_screen_point      offset;
	std::string         text;
	t_help_block const& help = get_help_block("material_display");

	rect = m_bitmaps->find("resource_1")->get_rect();
	icon_rect = m_material_icons->find(k_material_keyword[0])->get_rect();
	offset = t_screen_point((rect.width() - icon_rect.width()) / 2, (rect.height() - icon_rect.height()) / 2);
	number = 1;
	for (i = 0; i < k_material_count; i++)
	{
		if (cost[i] > 0)
		{
			t_window*      window;
			t_text_window* text_window;

			rect = m_bitmaps->find(format_string("resource_%i", number))->get_rect();
			window = new t_bitmap_layer_window(m_material_icons->find(k_material_keyword[i]), rect.top_left() + offset, this,
			                                   true);
			set_help(window, help, k_material_keyword[i]);
			text = format_string("%i", cost[i]);
			text_rect = m_bitmaps->find(format_string("resource_%i_text", number))->get_rect();
			text_window = new t_text_window(get_font(text_rect.height()), text_rect, this, text, t_pixel_24(0, 0, 0), false,
			                                false);
			text_window->set_center_horizontal(true);
			number++;
		}
	}
}
