#include "precompiled.h"

#include "buy_building_window.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "basic_dialog.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "building_traits.h"
#include "button.h"
#include "button_cache.h"
#include "buy_building_detail.h"
#include "elements_of.h"
#include "external_string.h"
#include "format_string.h"
#include "handler.h"
#include "interface_help.h"
#include "simple_dialog.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "town.h"

DATA_AT(0x00aa5ab0)
static t_bitmap_group_cache const k_bitmaps("dialog.buy_building");
DATA_AT(0x00aa5aa8)
static t_bitmap_group_cache       k_life_icons("town.life.thumbnails");
DATA_AT(0x00aa5aa0)
static t_bitmap_group_cache       k_order_icons("town.order.thumbnails");
DATA_AT(0x00aa5a98)
static t_bitmap_group_cache       k_death_icons("town.death.thumbnails");
DATA_AT(0x00aa5a90)
static t_bitmap_group_cache       k_chaos_icons("town.chaos.thumbnails");
DATA_AT(0x00aa5a88)
static t_bitmap_group_cache       k_nature_icons("town.nature.thumbnails");
DATA_AT(0x00aa5a80)
static t_bitmap_group_cache       k_might_icons("town.might.thumbnails");
DATA_AT(0x00aa5a68)
static t_external_string const    k_text_title("town_hall.title");
DATA_AT(0x00aa5a50)
static t_external_string const    k_text_disabled_building("disabled_building.dialog");

DATA_AT(0x00a5c348)
t_bitmap_group_cache* g_building_thumbnails[] =
{
	&k_life_icons,
	&k_order_icons,
	&k_death_icons,
	&k_chaos_icons,
	&k_nature_icons,
	&k_might_icons
};

namespace
{
	// In the order of their importance: a button shows the first of its buildings that has the
	// greatest one, and of those that the town has the last.
	enum t_button_state
	{
		k_state_none,
		k_state_built,
		k_state_disabled,
		k_state_not_possible,
		k_state_too_expensive,
		k_state_not_owner,
		k_state_available,
		k_button_state_count
	};

	int const k_button_columns = 4;
	int const k_button_rows = 5;
	int const k_button_count = k_button_columns * k_button_rows;

	struct t_button_info
	{
		t_button_state  state;
		t_town_building building;
	};

	// Which button shows a building.
	struct t_button_map
	{
		t_town_building building;
		int             button;
	};

	struct t_button_map_list
	{
		t_button_map const* data;
		int                 size;
	};

	// The buttons lie in five rows of four. In a row with fewer of them they move to its middle.
	//
	//      0 hall          1 fort          2 tavern        3 blacksmith
	//      4 dwelling 1    5 dwelling 3    6 dwelling 5    7 dwelling 7
	//      8 dwelling 2    9 dwelling 4   10 dwelling 6   11 dwelling 8
	//     12 mage guild   13 library 1    14 library 2    15 *
	//     16 caravan      17 shipyard     18 *            19 *
	//
	// * stands for a building that the other towns do not have there. A town of might has no guild
	// and no library: 12 to 15 are its training grounds, arena, magic dampener and breeding pit.
	DATA_AT(0x0097e210)
	t_button_map const k_common_buttons[] =
	{
		{k_building_village_hall,  0},
		{k_building_town_hall,     0},
		{k_building_city_hall,     0},
		{k_building_fort,          1},
		{k_building_citadel,       1},
		{k_building_castle,        1},
		{k_building_tavern,        2},
		{k_building_blacksmith,    3},
		{k_building_dwelling_1,    4},
		{k_building_dwelling_2,    8},
		{k_building_dwelling_3,    5},
		{k_building_dwelling_4,    9},
		{k_building_dwelling_5,    6},
		{k_building_dwelling_6,   10},
		{k_building_dwelling_7,    7},
		{k_building_dwelling_8,   11},
		{k_building_caravan,      16},
		{k_building_shipyard,     17}
	};
	DATA_AT(0x0097e2a0)
	t_button_map const k_life_buttons[] =
	{
		{k_building_mage_guild_1, 12},
		{k_building_mage_guild_2, 12},
		{k_building_mage_guild_3, 12},
		{k_building_mage_guild_4, 12},
		{k_building_mage_guild_5, 12},
		{k_building_library_1,    13},
		{k_building_library_2,    14},
		{k_building_stables,      15},
		{k_building_abbey,        18},
		{k_building_seminary,     19}
	};
	DATA_AT(0x0097e2f0)
	t_button_map const k_order_buttons[] =
	{
		{k_building_mage_guild_1, 12},
		{k_building_mage_guild_2, 12},
		{k_building_mage_guild_3, 12},
		{k_building_mage_guild_4, 12},
		{k_building_mage_guild_5, 12},
		{k_building_library_1,    13},
		{k_building_library_2,    14},
		{k_building_treasury,     18},
		{k_building_university,   19}
	};
	DATA_AT(0x0097e338)
	t_button_map const k_death_buttons[] =
	{
		{k_building_mage_guild_1,          12},
		{k_building_mage_guild_2,          12},
		{k_building_mage_guild_3,          12},
		{k_building_mage_guild_4,          12},
		{k_building_mage_guild_5,          12},
		{k_building_library_1,             13},
		{k_building_library_2,             14},
		{k_building_necromancy_amplifier,  15},
		{k_building_skeleton_transformer,  18}
	};
	DATA_AT(0x0097e380)
	t_button_map const k_chaos_buttons[] =
	{
		{k_building_mage_guild_1,     12},
		{k_building_mage_guild_2,     12},
		{k_building_mage_guild_3,     12},
		{k_building_mage_guild_4,     12},
		{k_building_mage_guild_5,     12},
		{k_building_library_1,        13},
		{k_building_library_2,        14},
		{k_building_mana_vortex,      15},
		{k_building_academy,          18},
		{k_building_training_grounds, 19}
	};
	DATA_AT(0x0097e3d0)
	t_button_map const k_nature_buttons[] =
	{
		{k_building_mage_guild_1,    12},
		{k_building_mage_guild_2,    12},
		{k_building_mage_guild_3,    12},
		{k_building_mage_guild_4,    12},
		{k_building_mage_guild_5,    12},
		{k_building_library_1,       13},
		{k_building_library_2,       14},
		{k_building_creature_portal, 15},
		{k_building_rainbow,         18},
		{k_building_grove,           19}
	};
	DATA_AT(0x0097e420)
	t_button_map const k_might_buttons[] =
	{
		{k_building_breeding_pit,     15},
		{k_building_magic_dampener,   14},
		{k_building_arena,            13},
		{k_building_training_grounds, 12}
	};

	DATA_AT(0x0097e440)
	t_button_map_list const k_town_buttons[k_town_type_count] =
	{
		{k_life_buttons,   ELEMENTS_OF(k_life_buttons)},
		{k_order_buttons,  ELEMENTS_OF(k_order_buttons)},
		{k_death_buttons,  ELEMENTS_OF(k_death_buttons)},
		{k_chaos_buttons,  ELEMENTS_OF(k_chaos_buttons)},
		{k_nature_buttons, ELEMENTS_OF(k_nature_buttons)},
		{k_might_buttons,  ELEMENTS_OF(k_might_buttons)}
	};
}

VA(0x005a5d60, 0x795)
t_buy_building_window::t_buy_building_window(t_town* town, t_window* parent, t_adventure_frame* frame)
	: t_window(k_opaque, parent), t_adventure_frame_listener(frame), m_town(town)
{
	m_bitmaps = k_bitmaps.get();

	t_help_block const&   help = get_help_block("town_hall");
	t_bitmap_layer const* layer = m_bitmaps->find("background");
	t_window*             background = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);
	t_screen_rect         rect;
	t_text_window*        text_window;
	t_button*             button;
	// Chosen for the match, not proven: the debug build has 4 bytes in its frame here that nothing
	// reads; the name is ours.
	int                   i;

	rect = m_bitmaps->find("title")->get_rect();
	text_window = new t_text_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0));
	text_window->set_text(k_text_title);
	text_window->set_center_horizontal();

	layer = m_bitmaps->find("ok_button");
	button = new t_button(g_ok_button.get(), layer->get_rect().top_left(), background, "");
	button->set_click_handler(bound_handler(*this, &t_buy_building_window::close_click));
	set_help(button, help, "ok");
	button->add_hotkey(t_key_event(k_key_enter));

	create_buttons(background);
	m_materials.init(m_bitmaps, &town->get_map()->get_local_player(), t_screen_point(0, 0), background);

	t_screen_rect window_rect = background->get_client_rect();

	window_rect += t_screen_point((parent->get_width() - window_rect.width()) / 2,
	                              (parent->get_height() - window_rect.height()) / 2);
	init(window_rect);
	set_drop_shadow(true);
}

// Finds out what each button shows.
VA(0x005a6670, 0x12c)
void set_button_state(t_button_info* buttons, t_town const* town, t_button_map const* map, int count)
{
	t_adventure_map* adventure_map = town->get_map();
	int              player_number = adventure_map->get_local_player_number();

	for (int i = 0; i < count; i++)
	{
		t_town_building building = map[i].building;

		if (!town->is_legal(building))
			continue;

		t_button_info& info = buttons[map[i].button];
		t_button_state state;

		if (town->has(building))
			state = k_state_built;
		else if (!town->is_enabled(building))
			state = k_state_disabled;
		else if (player_number != town->get_owner_number())
			state = k_state_not_owner;
		else if (!town->can_build(building))
			state = k_state_not_possible;
		else if (!town->can_afford(building))
			state = k_state_too_expensive;
		else if (town->has_built())
			state = k_state_not_possible;
		else
			state = k_state_available;
		if (state < info.state)
			continue;
		if (state == info.state && state != k_state_built)
			continue;
		info.state = state;
		info.building = building;
	}
}

// Evidence: the frame of the debug build shows which variables stand outside the loops, and that
// the bar has a layer and a window of its own.
VA(0x005a67a0, 0x11a0)
void t_buy_building_window::create_buttons(t_window* parent)
{
	t_town_type         town_type = m_town->get_type();
	t_help_block const& help = get_help_block("town_hall");
	t_button_info       button_info[k_button_count];
	int                 i;

	for (i = 0; i < k_button_count; i++)
	{
		button_info[i].building = k_building_none;
		button_info[i].state = k_state_none;
	}
	set_button_state(button_info, m_town, k_common_buttons, ELEMENTS_OF(k_common_buttons));
	set_button_state(button_info, m_town, k_town_buttons[town_type].data, k_town_buttons[town_type].size);

	t_bitmap_layer const* frame = m_bitmaps->find("frame");
	t_screen_point        frame_origin = frame->get_rect().top_left();
	t_bitmap_layer const* thumbnail = m_bitmaps->find("thumbnail");
	t_screen_point        icon_point = thumbnail->get_rect().top_left() - frame_origin;
	t_bitmap_layer const* cannot_build = m_bitmaps->find("cannot build");
	t_bitmap_layer const* bars[k_button_state_count - 1]; // none has no bar

	m_building_icons = g_building_thumbnails[town_type]->get();
	bars[k_state_disabled - 1] = m_bitmaps->find("gray bar");
	bars[k_state_built - 1] = m_bitmaps->find("gold bar");
	bars[k_state_not_possible - 1] = m_bitmaps->find("red bar");
	bars[k_state_too_expensive - 1] = bars[k_state_not_possible - 1];
	bars[k_state_not_owner - 1] = bars[k_state_not_possible - 1];
	bars[k_state_available - 1] = m_bitmaps->find("green bar");

	int                   row_counts[k_button_rows];
	int                   row_steps[k_button_rows];
	int                   row_starts[k_button_rows];
	t_bitmap_layer const* rows[k_button_rows];
	int                   free_width;

	for (i = 0; i < k_button_rows; i++)
	{
		row_counts[i] = 0;
		rows[i] = m_bitmaps->find(format_string("row %i", i + 1));
	}
	for (i = 0; i < k_button_count; i++)
	{
		if (button_info[i].state != k_state_none)
			row_counts[i / k_button_columns]++;
	}
	for (i = 0; i < k_button_rows; i++)
	{
		free_width = rows[i]->get_width() - k_button_columns * frame->get_width();
		row_steps[i] = free_width / (k_button_columns - 1) + frame->get_width();
		row_starts[i] =
			(rows[i]->get_width() - frame->get_width() - row_steps[i] * (row_counts[i] - 1)) / 2;
	}

	t_screen_point  button_position;
	t_screen_rect   rect;
	t_town_building building;
	int             row;
	t_window*       released_image;
	t_window*       window; // the parent keeps each of them
	t_screen_rect   text_rect = m_bitmaps->find("building_text")->get_rect();

	for (i = 0; i < k_button_count; i++)
	{
		if (button_info[i].state == k_state_none)
			continue;

		building = button_info[i].building;

		t_building_traits const& traits = get_traits(town_type, building);
		t_button*                button;
		t_text_window*           text_window;

		row = i / k_button_columns;
		button_position = rows[row]->get_rect().top_left();
		button_position.x += row_steps[row] * (i % k_button_columns) + row_starts[row];
		button = new t_button(button_position, parent);
		rect = frame->get_rect() - frame->get_rect().top_left();
		released_image = new t_window(rect, k_invisible, button);
		window = new t_bitmap_layer_window(frame, -frame->get_rect().top_left(), released_image);

		t_bitmap_layer const* icon = m_building_icons->find(traits.layer_name);

		window = new t_bitmap_layer_window(icon, icon_point, released_image);
		switch (button_info[i].state)
		{
		case k_state_disabled:
		case k_state_not_possible:
		case k_state_too_expensive:
			window = new t_bitmap_layer_window(cannot_build, -frame_origin, released_image);
			break;
		}

		t_bitmap_layer const* bar = bars[button_info[i].state - 1];
		t_window*             bar_window = new t_bitmap_layer_window(bar, -frame_origin, released_image);

		text_window = new t_text_window(get_font(text_rect.height() / 2), text_rect - bar->get_rect().top_left(), bar_window,
		                                traits.name, t_pixel_24(0, 0, 0));
		text_window->set_center_horizontal();
		text_window->set_center_vertical();
		switch (button_info[i].state)
		{
		case k_state_built:
			set_help(button, help, "gold_bar");
			break;
		case k_state_disabled:
			set_help(button, help, "gray_bar");
			break;
		case k_state_not_possible:
			set_help(button, help, "red_bar_x");
			break;
		case k_state_too_expensive:
			set_help(button, help, "red_bar_$");
			break;
		case k_state_not_owner:
			set_help(button, help, "red_bar_owner");
			break;
		default:
			set_help(button, help, "green_bar");
			break;
		}
		released_image->set_size_from_children();
		button->set_released_image(released_image);
		if (button_info[i].state == k_state_disabled)
			button->set_click_handler(add_2nd_argument(
				bound_handler(*this, &t_buy_building_window::disabled_building_click), int(button_info[i].building)));
		else
			button->set_click_handler(
				add_2nd_argument(bound_handler(*this, &t_buy_building_window::building_click), int(button_info[i].building)));
		button->set_right_click_handler(
			add_2nd_argument(bound_handler(*this, &t_buy_building_window::describe_building), int(button_info[i].building)));
	}
}

VA(0x005a7940, 0x11)
void t_buy_building_window::close_click(t_button* button)
{
	m_modal_result = k_building_none;
	close();
}

VA(0x005a7960, 0x1cc)
void t_buy_building_window::building_click(t_button* button, int building)
{
	t_counted_ptr<t_buy_building_detail> dialog =
		new t_buy_building_detail(m_town, t_town_building(building), this, m_frame);

	if (dialog->run_modal() == t_buy_building_detail::k_result_cancel)
		return;
	if (!m_frame->can_act())
	{
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
		return;
	}
	m_modal_result = building;
	close();
}

VA(0x005a7b30, 0xc9)
void t_buy_building_window::disabled_building_click(t_button* button, int building)
{
	t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(this);

	dialog->set_text(k_text_disabled_building);
	dialog->add_ok_button();
	dialog->set_default_result(t_basic_dialog::k_result_ok);
	dialog->open();
	dialog->run_modal();
}

VA(0x005a7c00, 0xda)
void t_buy_building_window::describe_building(t_button* button, int building)
{
	t_building_traits const&      traits = get_traits(m_town->get_type(), t_town_building(building));
	t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(this);

	dialog->set_text(traits.help_text);
	dialog->add_ok_button();
	dialog->set_default_result(t_basic_dialog::k_result_ok);
	dialog->set_title(traits.name);
	dialog->open();
	dialog->run_modal();
}

VA(0x005a7ce0, 0x1c)
void t_buy_building_window::close_dialog()
{
	if (is_open())
		close_click(NULL);
}
