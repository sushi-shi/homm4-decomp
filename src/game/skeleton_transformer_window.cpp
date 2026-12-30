#include "precompiled.h"

#include "adventure_map.h"
#include "army.h"
#include "bitmap_group_cache.h"
#include "blacksmith_window.h"
#include "button.h"
#include "button_cache.h"
#include "combat_actor_action.h"
#include "combat_sounds.h"
#include "creature_array.h"
#include "creature_rings.h"
#include "creature_traits.h"
#include "external_string.h"
#include "format_string.h"
#include "handler.h"
#include "key_event.h"
#include "portrait_size.h"
#include "skeleton_transformer_window.h"
#include "sound.h"
#include "sound_configurations.h"
#include "standard_fonts.h"
#include "tile_size.h"
#include "town.h"
#include "town_window.h"

namespace
{
	// One row of rings. A t_creature_array_window has the same layouts.
	class t_creature_select_array_window : public t_window
	{
	public:
		enum t_layout
		{
			k_layout_single, // a row that stands alone
			k_layout_upper,  // the upper one of two rows
			k_layout_lower,
			k_layout_columns // two rings above each other in every column but the last
		};

		t_creature_select_array_window(t_screen_rect const& rect, t_creature_array* army, t_layout layout,
		                               t_skeleton_transformer_window* parent, std::vector<t_transformer_window_item>& items,
		                               int player_number);

	protected:
		t_cached_ptr<t_bitmap_group> m_rings;
	}; // SIZE(t_creature_select_array_window, 0xcc)

	t_bitmap_group_cache k_skeleton_transformer_bitmaps("dialog.skeleton_transformer");
}

DATA_AT(0x00ac3d10)
static t_external_string const k_text_skeleton_transformer_title("skeleton_transformer_title.misc");
DATA_AT(0x00ac3cf8)
static t_external_string const k_text_introduction("skeleton_transformer_text.misc");
DATA_AT(0x00ac3ce0)
static t_external_string const k_text_transform_denied("skeleton_transformer_transform_denied.misc");
DATA_AT(0x00ac3cc8)
static t_external_string const k_text_transform_button("skeleton_transformer_transform_button.misc");
DATA_AT(0x00ac3cb0)
static t_external_string const k_text_max_button("skeleton_transformer_max_button.misc");

DATA_AT(0x009941f8)
static t_ring_place const k_ring_places[][t_creature_array::k_size] = {
	{{1, 0}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 2}},
	{{0, 0}, {0, 1}, {0, 1}, {0, 1}, {0, 1}, {0, 1}, {0, 2}},
	{{2, 0}, {2, 1}, {2, 1}, {2, 1}, {2, 1}, {2, 1}, {2, 2}},
	{{0, 0}, {2, 0}, {0, 1}, {2, 1}, {0, 1}, {2, 2}, {1, 2}},
};

DATA_AT(0x00a8133c)
static char const* k_ring_names[k_ring_rows][k_ring_columns] = {
	{"top_left",    "top",    "top_right"   },
	{"left",        "middle", "right"       },
	{"bottom_left", "bottom", "bottom_right"},
};

VA(0x0084b6d0, 0x31e)
static void create_creature_button(t_button* button, t_screen_point& point, std::string const& name,
                                   t_cached_ptr<t_bitmap_group> bitmaps)
{
	t_screen_rect         window_rect;
	t_screen_point        origin;
	t_bitmap_layer const* layer = bitmaps->find(name);
	t_window*             window;
	t_window*             layer_window; // Dead in retail (never read)

	origin = layer->get_rect().top_left();
	window_rect = t_screen_rect(0, 0, 0, 0);
	window = new t_window(window_rect, t_window::k_invisible, button);
	layer_window = new t_bitmap_layer_window(layer, -origin, window);
	window->set_size_from_children();
	button->set_released_image(window);

	layer = bitmaps->find(name + "_highlight");
	window = new t_window(window_rect, t_window::k_invisible, button);
	layer_window = new t_bitmap_layer_window(layer, -origin, window);
	window->set_size_from_children();
	button->set_pressed_image(window);

	layer = bitmaps->find(name + "_disabled");
	window = new t_window(window_rect, t_window::k_invisible, button);
	layer_window = new t_bitmap_layer_window(layer, -origin, window);
	window->set_size_from_children();
	button->set_disabled_image(window);
}

VA(0x0084ac40, 0xa84)
t_creature_select_array_window::t_creature_select_array_window(t_screen_rect const& rect, t_creature_array* army,
                                                               t_layout layout, t_skeleton_transformer_window* parent,
                                                               std::vector<t_transformer_window_item>& items,
                                                               int player_number)
	: t_window(k_invisible, parent)
{
	t_screen_rect  portrait_rect;
	t_screen_point point;
	int            i;

	m_rings = g_creature_rings.get();
	init(rect);

	std::string           name;
	t_screen_point        ring_point;
	t_bitmap_layer const* inset = m_rings->find("inset");
	t_screen_point        inset_point = inset->get_rect().top_left();
	t_bitmap_layer const* inset_text = m_rings->find("inset_text");

	point.x = 0;
	point.y = 0;
	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack*            creature = &(*army)[i];
		// Retail bug: the list gets a copy, and nothing deletes this one.
		t_transformer_window_item*   item = new t_transformer_window_item;
		t_cached_ptr<t_bitmap_layer> portrait = creature->get_portrait(k_small_portrait_size, false);
		t_toggle_button*             button = new t_toggle_button(point, this, false);

		// The picture of the ring by the layout of the row and the place in the army:
		//
		//      i                   0             1 .. 5     6
		//      k_layout_single     left          middle     right
		//      k_layout_upper      top_left      top        top_right
		//      k_layout_lower      bottom_left   bottom     bottom_right
		int row = k_ring_places[layout][i].row;
		int column = k_ring_places[layout][i].column;

		name = k_ring_names[row][column];

		t_window*             window = new t_window(t_screen_rect(0, 0, 0, 0), k_invisible, button);
		t_bitmap_layer const* ring = m_rings->find(name);

		ring_point = ring->get_rect().top_left();
		portrait_rect = m_rings->find("portrait")->get_rect();

		t_bitmap_layer_window* portrait_window = new t_bitmap_layer_window(
			t_cached_ptr<t_bitmap_layer>(), portrait_rect.top_left() - ring_point, window);

		portrait_window->set_bitmap(portrait, false);
		portrait_window->set_help_balloon_text(creature->get_name(false));
		window->set_size_from_children();
		item->portrait = portrait_window;
		create_creature_button(button, point, name, m_rings);
		item->button = button;
		if (portrait.get())
		{
			item->inset = new t_bitmap_layer_window(inset, point - ring_point, this);

			t_screen_rect text_rect = inset_text->get_rect() - inset_point;

			item->number =
				new t_text_window(get_font(text_rect.height()), text_rect, item->inset, "", t_pixel_24(0, 0, 0));
			item->number->set_center_horizontal();
			item->number->set_drop_shadow(true, t_pixel_24(200, 200, 200));
			item->number->set_text(format_string("%d", creature->get_number()));
		}
		if (portrait == NULL)
			button->enable(false);
		if (creature->get_hero() != NULL)
			button->enable(false);
		if (creature->has_ability(k_ability_mechanical))
			button->enable(false);
		if (creature->has_ability(k_ability_undead))
			button->enable(false);
		if (creature->has_ability(k_ability_elemental))
			button->enable(false);
		if (army->get_owner_number() != player_number)
			button->enable(false);
		point.x += ring->get_width();
		items.push_back(*item);
	}
	set_size_from_children();
}

// Builds the window of the town's transformer. With a visiting army the army's row stands one
// ring's height below the place of the garrison's row and the two join as an upper and a lower
// row; without one the garrison has a single row and a picture covers the empty place. A slot
// can be chosen only if it holds creatures of the local player that are not heroes and not
// mechanical, undead or elemental.
VA(0x0084bab0, 0xe07)
t_skeleton_transformer_window::t_skeleton_transformer_window(t_town_window* parent, t_town* town, t_army* army)
	: t_window(k_invisible, parent), t_adventure_frame_listener(parent->get_adventure_frame())
{
	t_screen_rect         rect;
	t_adventure_map*      map = town->get_map();
	t_bitmap_layer const* layer;
	t_window*             background;
	t_button*             button;
	t_text_window*        text_window;
	t_window*             window;
	int                   i;

	m_bitmaps = k_skeleton_transformer_bitmaps.get();
	m_army = army;
	m_garrison = &town->get_garrison();

	t_screen_point origin(0, 0);

	layer = m_bitmaps->find("background");
	background = new t_bitmap_layer_window(layer, origin, this);

	t_screen_rect parent_rect;

	parent_rect = get_parent()->get_client_rect();
	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);

	t_cached_ptr<t_bitmap_group>             rings = g_creature_rings.get();
	t_creature_select_array_window::t_layout layout;

	if (m_army != NULL)
	{
		rect = m_bitmaps->find("garrison_rings")->get_rect();
		layer = rings->find("top");
		rect += t_screen_point(0, layer->get_height());
		window = new t_creature_select_array_window(rect, m_army, t_creature_select_array_window::k_layout_lower, this,
		                                            m_army_items, map->get_local_player_number());
		layout = t_creature_select_array_window::k_layout_upper;
	}
	else
	{
		layer = m_bitmaps->find("Background.Killer");
		new t_bitmap_layer_window(layer, origin, background);
		layout = t_creature_select_array_window::k_layout_single;
	}
	rect = m_bitmaps->find("garrison_rings")->get_rect();
	window = new t_creature_select_array_window(rect, m_garrison, layout, this, m_garrison_items,
	                                            map->get_local_player_number());

	rect = m_bitmaps->find("close_button")->get_rect();
	button = new t_button(k_close_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_skeleton_transformer_window::close_click));
	button->add_hotkey(t_key_event(k_key_escape));

	rect = m_bitmaps->find("max_button")->get_rect();
	button = new t_button(g_max_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_skeleton_transformer_window::max_click));
	button->set_help_balloon_text(k_text_max_button);

	m_transform_button = create_blacksmith_button("transform_button", m_bitmaps, this);
	m_transform_button->set_click_handler(bound_handler(*this, &t_skeleton_transformer_window::transform_click));
	m_transform_button->set_help_balloon_text(k_text_transform_button);

	rect = m_bitmaps->find("title")->get_rect();
	text_window = new t_text_window(get_font(18), rect, this, "", t_pixel_24(0, 0, 0));
	text_window->set_text(k_text_skeleton_transformer_title);
	text_window->set_center_horizontal();

	rect = m_bitmaps->find("text")->get_rect();
	text_window = new t_text_window(get_font(18), rect, this, "", t_pixel_24(0, 0, 0));
	text_window->set_text(k_text_introduction);
	text_window->set_center_horizontal();

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (m_garrison_items[i].inset)
			m_garrison_items[i].inset->move_to_front();
	}
}

// Retail bug: the text of the window says that creatures of level 4 become ghosts, too. They become
// vampires, and the black dragon and the faerie dragon become bone dragons.
//
// Retail bug: the new name goes to the balloon of the button, and so does the reason why too few
// creatures stay as they are. But the picture covers the button and has a balloon of its own, which
// keeps the old name.
VA(0x0084ca70, 0x408)
void t_skeleton_transformer_window::do_transform(t_creature_array* army, int index,
                                                 std::vector<t_transformer_window_item>& items)
{
	t_creature_stack*               creature = &(*army)[index];
	t_counted_ptr<t_creature_stack> reference = creature;
	int                             number = creature->get_number();
	int                             experience = creature->get_experience_value(k_whole_stack);
	t_creature_type                 type = creature->get_creature_type();
	t_creature_type                 new_type;
	int                             new_experience;
	int                             new_number;
	int                             level = get_traits(type).level;

	switch (level)
	{
	case 1:
	case 2:
		new_type = k_creature_skeleton;
		break;
	case 3:
		new_type = k_creature_ghost;
		break;
	case 4:
		new_type = k_creature_vampire;
		break;
	}
	if (type == k_creature_faerie_dragon || type == k_creature_black_dragon)
		new_type = k_creature_bone_dragon;
	new_experience = get_traits(new_type).experience;
	new_number = experience / new_experience;
	if (new_number > number)
		new_number = number;
	if (new_number > 0)
	{
		t_cached_ptr<t_sound> sound = get_combat_sound(*creature, k_combat_actor_action_die);

		sound->play(get_sound_volume());
		army->clear(index);
		army->add(new_type, new_number, index);

		t_creature_stack& new_creature = (*army)[index];

		for (int i = 0; i < creature->get_backpack_count(); i++)
			new_creature.add(creature->get_backpack_slot(i), true);
		items[index].portrait->set_bitmap(get_creature_portrait(new_type, k_small_portrait_size), false);
		items[index].button->set_help_balloon_text(get_creature_name(new_type, new_number, false, false));
		items[index].button->enable(false);
		items[index].number->set_text(format_string("%d", new_number));
	}
	else
		items[index].button->set_help_balloon_text(k_text_transform_denied);
}

VA(0x0084ce80, 0xad)
void t_skeleton_transformer_window::transform_click(t_button* button)
{
	int i;

	for (i = 0; i < m_garrison_items.size(); i++)
	{
		if (m_garrison_items[i].button->is_enabled() && m_garrison_items[i].button->is_pressed())
			do_transform(m_garrison, i, m_garrison_items);
	}
	for (i = 0; i < m_army_items.size(); i++)
	{
		if (m_army_items[i].button->is_enabled() && m_army_items[i].button->is_pressed())
			do_transform(m_army, i, m_army_items);
	}
}

VA(0x0084cf30, 0x7d)
void t_skeleton_transformer_window::max_click(t_button* button)
{
	int i;

	for (i = 0; i < m_garrison_items.size(); i++)
	{
		if (m_garrison_items[i].button->is_enabled())
			m_garrison_items[i].button->set_pressed(true);
	}
	for (i = 0; i < m_army_items.size(); i++)
	{
		if (m_army_items[i].button->is_enabled())
			m_army_items[i].button->set_pressed(true);
	}
}

void t_skeleton_transformer_window::close_click(t_button* button)
{
	close();
}

// Evidence: folded with t_scenario_info_window::close_dialog.
void t_skeleton_transformer_window::close_dialog()
{
	if (is_open())
		close_click(NULL);
}
