#include "precompiled.h"

#include "spellbook_window.h"

#include "abstract_creature.h"
#include "artifact.h"
#include "artifact_icon.h"
#include "artifact_props.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "blended_bitmap_window.h"
#include "button.h"
#include "button_cache.h"
#include "cached_grail_data_source.h"
#include "elements_of.h"
#include "enum_operators.h"
#include "external_string.h"
#include "font.h"
#include "format_string.h"
#include "interface_help.h"
#include "mage_guild_window.h"
#include "main_window.h"
#include "replace_keywords.h"
#include "spell_icon.h"
#include "spell_icon_window.h"
#include "spell_properties.h"
#include "standard_fonts.h"
#include "string_insensitive_compare.h"
#include "text_window.h"
#include "toggle_button.h"

#include <algorithm>
#include <string.h>

extern t_pointer_cache<t_font> k_script_font;

typedef t_artifact_prop::t_effect<t_artifact_prop::t_spell_charges_base, k_artifact_effect_spell_charges> t_spell_charges;

static t_button_cache k_cast_button("button.spellbook.cast_spell");

namespace
{
	t_external_string const k_hot_key_damage("damage.hot_keys");
	t_external_string const k_hot_key_summoning("summoning.hot_keys");
	t_external_string const k_hot_key_curses("curses.hot_keys");
	t_external_string const k_hot_key_blessings("blessings.hot_keys");
	t_external_string const k_hot_key_all_spells("all_spells.hot_keys");
	t_external_string const k_hot_key_adventure("adventure.hot_keys");
	t_external_string const k_hot_key_combat("combat.hot_keys");
	t_external_string const k_hot_key_index("index.hot_keys");
	t_external_string const k_hot_key_artifacts("artifacts.hot_keys");
}

bool t_spell_tester::operator()(t_spell spell) const
{
	return true;
}

namespace
{
	class t_spell_func : public t_spell_tester
	{
	public:
		t_spell_func(bool (*function)(t_spell));

		virtual bool operator()(t_spell spell) const;

	private:
		bool (*m_function)(t_spell);
	};

	t_spell_func::t_spell_func(bool (*function)(t_spell))
		: m_function(function)
	{
	}

	bool t_spell_func::operator()(t_spell spell) const
	{
		return m_function(spell);
	}

	class t_school_tester : public t_spell_tester
	{
	public:
		t_school_tester(t_town_type school);

		virtual bool operator()(t_spell spell) const;

	private:
		t_town_type m_school;
	};

	t_school_tester::t_school_tester(t_town_type school)
	{
		m_school = school;
	}

	bool t_school_tester::operator()(t_spell spell) const
	{
		return get_spell_alignment(spell) == m_school;
	}

	// By level, then by name.
	class t_sort_spells
	{
	public:
		bool operator()(t_spellbook_window_data const& left, t_spellbook_window_data const& right) const
		{
			if (get_spell_level(left.spell) == get_spell_level(right.spell))
				return string_insensitive_compare(get_spell_name(left.spell), get_spell_name(right.spell)) < 0;
			return get_spell_level(left.spell) < get_spell_level(right.spell);
		}
	};
}

static t_bitmap_group_cache const k_bitmaps("dialog.spell_book");
static t_bitmap_group_cache const k_spell_type_icons("icons.spells.type");

t_spellbook_window_data::t_spellbook_window_data(t_spell new_spell)
{
	spell = new_spell;
	is_artifact = false;
	spell_points = 0;
	max_spell_points = 0;
	slot = k_artifact_slot_none;
	potion_count = 0;
	backpack_index = k_not_in_backpack;
}

t_spellbook_window_data::t_spellbook_window_data(t_spell new_spell, i32 new_spell_points, i32 new_max_spell_points,
                                                 t_artifact_slot new_slot)
{
	spell = new_spell;
	is_artifact = true;
	spell_points = new_spell_points;
	max_spell_points = new_max_spell_points;
	slot = new_slot;
	potion_count = 0;
	backpack_index = k_not_in_backpack;
}

// Which members it names is ours, not proven.
t_spellbook_window_data::t_spellbook_window_data(t_spell new_spell, i32 new_spell_points, i32 new_max_spell_points,
                                                 i32 new_backpack_index)
{
	spell = new_spell;
	is_artifact = true;
	spell_points = new_spell_points;
	max_spell_points = spell_points; // is set again at once
	max_spell_points = new_max_spell_points;
	slot = k_artifact_slot_none;
	potion_count = 1;
	backpack_index = new_backpack_index;
}

t_spellbook_window::t_spellbook_window(t_abstract_creature const* creature, t_window* parent, t_adventure_frame* frame,
                                       t_cached_grail_data_source const& grail_data, t_open_mode mode)
	: t_window(k_invisible, parent), t_adventure_frame_listener(frame), m_grail_data(grail_data), m_tab(k_tab_damage)
{
	t_screen_rect rect;
	t_screen_rect parent_rect = get_parent()->get_client_rect();

	m_frames = k_frame_bitmaps.get();
	m_bitmaps = k_bitmaps.get();
	m_spell_type_icons = k_spell_type_icons.get();
	m_creature = creature;

	// The window opens in the middle of its parent.
	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);

	t_screen_point         position;
	t_screen_point         origin(0, 0);
	t_bitmap_layer const*  layer = m_bitmaps->find("background");
	t_bitmap_layer_window* window;

	origin = layer->get_rect().top_left();
	window = new t_bitmap_layer_window(layer, position, this);

	m_index_window = new t_window(layer->get_rect() - origin, k_invisible, window);

	layer = m_bitmaps->find("spell_name_background");
	m_detail_backgrounds[0] = new t_bitmap_layer_window(layer, position - origin, window);
	m_detail_backgrounds[0]->set_visible(false);
	layer = m_bitmaps->find("spell_name_2_background");
	m_detail_backgrounds[1] = new t_bitmap_layer_window(layer, position - origin, window);
	m_detail_backgrounds[1]->set_visible(false);

	rect = m_bitmaps->find("spell_name")->get_rect();
	m_detail_names[0] = new t_text_window(get_font(rect.height() / 2), rect - origin, window, "", t_pixel_24(0, 0, 0));
	m_detail_names[0]->set_center_horizontal();
	m_detail_names[0]->set_center_vertical();
	m_detail_names[0]->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	rect = m_bitmaps->find("spell_name_2")->get_rect();
	m_detail_names[1] = new t_text_window(get_font(rect.height() / 2), rect - origin, window, "", t_pixel_24(0, 0, 0));
	m_detail_names[1]->set_center_horizontal();
	m_detail_names[1]->set_center_vertical();
	m_detail_names[1]->set_drop_shadow(true, t_pixel_24(200, 200, 200));

	layer = m_bitmaps->find("spell_details");
	m_detail_windows[0] = new t_spellbook_detail_window(layer->get_rect().top_left() - origin, m_creature, window, this,
                                                     m_grail_data, m_detail_backgrounds[0], m_detail_names[0]);
	layer = m_bitmaps->find("spell_details2");
	m_detail_windows[1] = new t_spellbook_detail_window(layer->get_rect().top_left() - origin, m_creature, window, this,
                                                     m_grail_data, m_detail_backgrounds[1], m_detail_names[1]);

	layer = m_bitmaps->find("top");
	window = new t_bitmap_layer_window(layer, position, this);
	layer = m_bitmaps->find("left");
	window = new t_bitmap_layer_window(layer, position, this);
	layer = m_bitmaps->find("bottom");
	window = new t_bitmap_layer_window(layer, position, this);
	layer = m_bitmaps->find("right");
	window = new t_bitmap_layer_window(layer, position, this);

	create_buttons(origin);
	create_labels(origin);
	create_spell_icons(origin);

	rect = m_bitmaps->find("header_icon")->get_rect();
	m_spell_type_icon = new t_bitmap_layer_window(NULL, rect.top_left() + t_screen_point(0, 5), this);

	switch (mode)
	{
	case k_open_combat_spells:
		combat_spells_click(NULL);
		break;
	case k_open_adventure_spells:
		adventure_spells_click(NULL);
		break;
	default:
		all_spells_click(NULL);
		break;
	}
}

void t_spellbook_window::set_spell_type(char const* name)
{
	m_header_text = get_element_name("spellbook", name);
	m_spell_type_icon->set_bitmap(m_spell_type_icons->find(name), false);
	std::sort(m_spells.begin(), m_spells.end(), t_sort_spells());
	scroll_spells(0);
}

void t_spellbook_window::add_spells(t_spell_tester const& tester)
{
	m_spells.clear();
	for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (m_creature->knows_spell(spell) && tester(spell))
			m_spells.push_back(spell);
	}
	add_artifacts(tester);
}

void t_spellbook_window::adventure_spells_click(t_button* button)
{
	if (button != NULL && !button->is_pressed())
		return;
	add_spells(t_spell_func(is_adventure));
	set_spell_type("adventure");
	m_tab = k_tab_adventure;
}

void t_spellbook_window::all_spells_click(t_button* button)
{
	// Ours, not proven.
	i32 i;
	i32 row;
	i32 col;

	if (button != NULL && !button->is_pressed())
		return;
	add_spells(t_spell_tester());
	set_spell_type("all");
	m_tab = k_tab_all;
}

void t_spellbook_window::combat_spells_click(t_button* button)
{
	if (button != NULL && !button->is_pressed())
		return;
	add_spells(t_spell_func(is_combat));
	set_spell_type("combat");
	m_tab = k_tab_combat;
}

void t_spellbook_window::curses_click(t_button* button)
{
	if (button != NULL && !button->is_pressed())
		return;
	add_spells(t_spell_func(is_curse));
	set_spell_type("curse");
	m_tab = k_tab_curses;
}

void t_spellbook_window::blessings_click(t_button* button)
{
	if (button != NULL && !button->is_pressed())
		return;
	add_spells(t_spell_func(is_blessing));
	set_spell_type("blessings");
	m_tab = k_tab_blessings;
}

void t_spellbook_window::close_click(t_button* button)
{
	m_modal_result = k_result_close;
	close();
}

void t_spellbook_window::close_dialog()
{
	if (is_open())
		close_click(NULL);
}

void t_spellbook_window::cast_spell_click(t_button* button, t_spellbook_window_data const* data)
{
	m_modal_result = k_result_cast;
	m_selected_spell = *data;
	close();
}

// Retail bug: neither test for k_tab_count is ever true, because the loops leave tab below it; i
// was probably meant. If no other tab has spells, the handler of the present one runs once more.
//
// Retail bug: the buttons of the tabs do not change. The one that was clicked last stays pressed,
// and a pressed one takes no click: the way back to its page is over another tab.
void t_spellbook_window::cycle_spell_tabs(bool backward)
{
	i32 tab;
	i32 i;

	if (backward)
	{
		for (i = 1; i < k_tab_count; i++)
		{
			tab = (m_tab - i) % k_tab_count;
			if (tab < 0)
				tab += k_tab_count;
			if (m_has_tab[tab])
			{
				m_tab = static_cast<t_tab>(tab);
				break;
			}
		}
#if HOMM4_FIX_BUGS
		if (i == k_tab_count)
			return;
#else
		if (tab == k_tab_count)
			return;
#endif
	}
	else
	{
		for (i = 1; i < k_tab_count; i++)
		{
			tab = (m_tab + i) % k_tab_count;
			if (m_has_tab[tab])
			{
				m_tab = static_cast<t_tab>(tab);
				break;
			}
		}
#if HOMM4_FIX_BUGS
		if (i == k_tab_count)
			return;
#else
		if (tab == k_tab_count)
			return;
#endif
	}
#if HOMM4_FIX_BUGS
	// The button of the new tab is pressed. That releases the others and shows the page, as a
	// click does. The tabs stand in the group in the order of their numbers, without those that
	// the book does not have.
	i32 index = 0;

	for (i = 0; i < m_tab; i++)
	{
		if (m_has_tab[i])
			index++;
	}
	m_tabs.select(index);
	return;
#endif
	switch (m_tab)
	{
	case k_tab_damage:
		damage_spells_click(NULL);
		break;
	case k_tab_curses:
		curses_click(NULL);
		break;
	case k_tab_blessings:
		blessings_click(NULL);
		break;
	case k_tab_summoning:
		summoning_click(NULL);
		break;
	case k_tab_all:
		all_spells_click(NULL);
		break;
	case k_tab_adventure:
		adventure_spells_click(NULL);
		break;
	case k_tab_combat:
		combat_spells_click(NULL);
		break;
	case k_tab_items:
		items_click(NULL);
		break;
	}
}

static bool has_adventure(t_abstract_creature const* creature)
{
	for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (creature->knows_spell(spell) && is_adventure(spell))
			return true;
	}
	return false;
}

static bool has_blessings(t_abstract_creature const* creature)
{
	for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (creature->knows_spell(spell) && is_blessing(spell))
			return true;
	}
	return false;
}

static bool has_curses(t_abstract_creature const* creature)
{
	for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (creature->knows_spell(spell) && is_curse(spell))
			return true;
	}
	return false;
}

static bool has_damage(t_abstract_creature const* creature)
{
	for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (creature->knows_spell(spell) && is_damage(spell))
			return true;
	}
	return false;
}

static bool has_summoning(t_abstract_creature const* creature)
{
	for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (creature->knows_spell(spell) && is_summoning(spell))
			return true;
	}
	return false;
}

static bool has_combat(t_abstract_creature const* creature)
{
	for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (creature->knows_spell(spell) && is_combat(spell))
			return true;
	}
	return false;
}

static bool has_spell_items(t_abstract_creature const* creature)
{
	if (creature->get_hero() == NULL)
		return false;

	for (t_artifact_slot slot = t_artifact_slot(0); slot < k_artifact_slot_hero_count; enum_incr(slot))
	{
		if (creature->get_artifact(slot).has_effect(k_artifact_effect_spell_charges))
			return true;
	}

	i32 i = creature->get_backpack_count();

	while (i--)
	{
		if (!creature->get_backpack_slot(i).is_potion())
			continue;
		if (creature->get_backpack_slot(i).has_effect(k_artifact_effect_spell_charges))
			return true;
	}
	return false;
}

static bool has_spells(t_abstract_creature const* creature, t_town_type school)
{
	for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (creature->knows_spell(spell) && get_spell_alignment(spell) == school)
			return true;
	}
	return false;
}

void t_spellbook_window::create_buttons(t_screen_point origin)
{
	struct t_tab_button
	{
		char const* name;
		void (t_spellbook_window::*click)(t_button*);
		bool (*test)(t_abstract_creature const*); // whether there is something to show, NULL if there always is
		char hotkey;
	};

	t_screen_point      point;
	t_help_block const& help = get_help_block("spellbook");
	t_tab_button        tab_info[k_tab_count] = {
		{ "damage", &t_spellbook_window::damage_spells_click, has_damage, k_hot_key_damage.c_str()[0] },
		{ "curse", &t_spellbook_window::curses_click, has_curses, k_hot_key_curses.c_str()[0] },
		{ "blessings", &t_spellbook_window::blessings_click, has_blessings, k_hot_key_blessings.c_str()[0] },
		{ "summoning", &t_spellbook_window::summoning_click, has_summoning, k_hot_key_summoning.c_str()[0] },
		{ "all", &t_spellbook_window::all_spells_click, NULL, k_hot_key_all_spells.c_str()[0] },
		{ "adventure", &t_spellbook_window::adventure_spells_click, has_adventure, k_hot_key_adventure.c_str()[0] },
		{ "combat", &t_spellbook_window::combat_spells_click, has_combat, k_hot_key_combat.c_str()[0] },
		{ "items", &t_spellbook_window::items_click, has_spell_items, k_hot_key_artifacts.c_str()[0] },
	};
	std::string         layer_name;
	t_toggle_button*    tab;
	i32                 i;

	memset(m_has_tab, 0, sizeof(m_has_tab));
	for (i = 0; i < ELEMENTS_OF(tab_info); i++)
	{
		t_tab_button const& tab_button = tab_info[i];

		if (tab_button.test != NULL && !tab_button.test(m_creature))
			continue;
		layer_name = tab_button.name;
		layer_name += "_released";
		point = m_bitmaps->find(layer_name)->get_rect().top_left();
		tab = new t_toggle_button(point, this, true);
		set_button_layers(tab, m_bitmaps, tab_button.name);
		tab->set_click_handler(bound_handler(*this, tab_button.click));
		layer_name = tab_button.name;
		layer_name += "_button";
		set_help(tab, help, layer_name);
		tab->add_hotkey(t_key_event(tab_button.hotkey));
		m_tabs.add(tab);
		m_has_tab[i] = true;
	}

	t_button* button = create_button(m_bitmaps, "done", this, t_screen_point(0, 0));

	button->set_click_handler(bound_handler(*this, &t_spellbook_window::close_click));
	set_help(button, help, "close_button");
	button->add_hotkey(t_key_event(k_key_enter));

	// Might has no magic.
	for (i = 0; i < k_town_might; i++)
	{
		if (!has_spells(m_creature, static_cast<t_town_type>(i)))
			continue;
		layer_name = k_town_keyword[i];
		layer_name += "_released";
		point = m_bitmaps->find(layer_name)->get_rect().top_left();
		tab = new t_toggle_button(point, this, true);
		set_button_layers(tab, m_bitmaps, k_town_keyword[i]);
		tab->set_click_handler(
			add_2nd_argument(bound_handler(*this, &t_spellbook_window::school_click), static_cast<t_town_type>(i)));
		layer_name = k_town_keyword[i];
		layer_name += "_button";
		set_help(tab, help, layer_name);
		m_tabs.add(tab);
	}

	m_last_button = create_button(m_bitmaps, "back", this, t_screen_point(0, 0));
	m_last_button->set_click_handler(bound_handler(*this, &t_spellbook_window::last_spell_click));
	set_help(m_last_button, help, "last_spell_button");
	m_last_button->add_hotkey(t_key_event(k_key_left));

	m_next_button = create_button(m_bitmaps, "forward", this, t_screen_point(0, 0));
	m_next_button->set_click_handler(bound_handler(*this, &t_spellbook_window::next_spell_click));
	set_help(m_next_button, help, "next_spell_button");
	m_next_button->add_hotkey(t_key_event(k_key_right));

	point = m_bitmaps->find("index_button")->get_rect().top_left();
	m_index_button = new t_button(k_spellbook_index_button.get(), point, this, "");
	m_index_button->set_click_handler(bound_handler(*this, &t_spellbook_window::index_click));
	set_help(m_index_button, help, "index_button");
	m_index_button->add_hotkey(t_key_event(k_hot_key_index.c_str()[0]));
}

void t_spellbook_window::create_labels(t_screen_point origin)
{
	t_screen_rect         rect;
	t_help_block const&   help = get_help_block("spellbook");
	t_bitmap_layer const* layer = m_bitmaps->find("header_background");
	t_window*             window; // the parent keeps it

	rect = layer->get_rect();
	window = new t_bitmap_layer_window(layer, rect.top_left() - origin, m_index_window, false);
	rect = m_bitmaps->find("header")->get_rect() - origin;
	m_header = new t_text_window(get_font(rect.height() / 2), rect, m_index_window, "", t_pixel_24(0, 0, 0));
	m_header->set_center_horizontal();
	m_header->set_center_vertical();
	m_header->set_drop_shadow(true, t_pixel_24(200, 200, 200));

	layer = m_bitmaps->find("points_frame");

	t_bitmap_layer_window* frame = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);

	set_help(frame, help, "spell_points");
	rect = m_bitmaps->find("points")->get_rect() - layer->get_rect().top_left();

	t_text_window* points = new t_text_window(get_font(rect.height() / 2), rect, frame,
                                           format_string("%i", m_creature->get_spell_points()),
                                           t_pixel_24(255, 255, 255));

	points->set_center_horizontal();
	points->set_center_vertical();
	points->set_drop_shadow(true, t_pixel_24(0, 0, 0));
}

void t_spellbook_window::create_spell_icons(t_screen_point origin)
{
	t_screen_point position;
	t_screen_point columns[2];
	t_screen_point rows[k_spells_per_page / 2];
	t_screen_rect  spell_rect;
	t_screen_rect  window_rect(0, 0, 0, 0); // stays empty, the window takes its size from its children
	t_screen_rect  name_rect;
	t_screen_rect  cost_rect;
	t_screen_rect  name_background_bounds;
	t_screen_rect  cost_background_rect;
	t_screen_point artifact_offset;
	std::string    row_name;
	t_screen_rect  icon_bounds;
	t_screen_rect  image_rect; // Unused
	i32            i;
	// Ours, not proven.
	i32            size;
	i32            row;
	i32            col;

	t_help_block const&   help = get_help_block("spellbook");
	t_bitmap_layer const* name_background = m_bitmaps->find("name_background");
	t_bitmap_layer const* charge_background = m_bitmaps->find("charges");
	t_bitmap_layer const* cost_background = m_bitmaps->find("cost_background");

	// All places are relative to the first spell.
	icon_bounds = m_frames->find("spell_icon")->get_rect();
	spell_rect = m_bitmaps->find("spell_1_row_1")->get_rect();
	position = spell_rect.top_left();
	artifact_offset = (spell_rect.size() - t_screen_point(k_artifact_icon_size, k_artifact_icon_size)) / 2;
	spell_rect -= position;
	columns[0] = t_screen_point(0, 0);
	rows[0] = position - origin;
	name_rect = m_bitmaps->find("name")->get_rect();
	name_rect -= position;
	cost_rect = m_bitmaps->find("cost")->get_rect();
	cost_rect -= position;
	name_background_bounds = name_background->get_rect() - position;
	cost_background_rect = cost_background->get_rect() - position;

	t_screen_point information_position = position;

	columns[1] = m_bitmaps->find("spell_2_row_1")->get_rect().top_left() - position;
	for (i = 1; i < k_spells_per_page / 2; i++)
	{
		row_name = format_string("row_%i", i + 1);
		rows[i] = m_bitmaps->find(row_name)->get_rect().top_left() - origin;
	}
	// The numbers of the entries on the page:
	//
	//                columns[0]   columns[1]
	//      rows[0]        0            1
	//      rows[1]        2            3
	//      rows[2]        4            5
	//      rows[3]        6            7
	//      rows[4]        8            9
	//      rows[5]       10           11
	i = 0;
	for (row = 0; row < k_spells_per_page / 2; row++)
	{
		for (col = 0; col < 2; col++)
		{
			t_spell_entry& entry = m_spell_entries[i];

			position = rows[row] + columns[col];
			m_name_backgrounds[i] = new t_bitmap_layer_window(name_background, position + name_background_bounds.top_left(),
                                                     m_index_window, false);
			m_name_backgrounds[i]->set_visible(false);
			m_cost_backgrounds[i] = new t_bitmap_layer_window(cost_background, position + cost_background_rect.top_left(),
                                                     m_index_window, false);
			m_cost_backgrounds[i]->set_visible(false);
			m_charge_windows[i] = new t_bitmap_layer_window(charge_background, position + cost_rect.top_left(), m_index_window, false);
			m_charge_windows[i]->set_visible(false);
			m_frame_windows[i] = new t_bitmap_layer_window(NULL, position, m_index_window, false);
			entry.window = new t_window(window_rect + position, k_invisible, m_index_window);
			entry.button = new t_button(spell_rect.top_left(), entry.window);
			entry.spell_icon = new t_spell_icon_window(
				k_spell_none, spell_rect + icon_bounds.top_left(), entry.button);
			entry.artifact_icon = new t_artifact_icon(artifact_offset + icon_bounds.top_left(), entry.button);
			entry.button->set_released_image(entry.spell_icon);
			entry.name = new t_text_window(get_font(name_rect.height() / 4), name_rect, entry.window, "",
                                  t_pixel_24(0, 0, 0));
			entry.name->set_center_horizontal();
			entry.name->set_center_vertical();
			entry.name->set_drop_shadow(true, t_pixel_24(200, 200, 200));
			entry.cost = new t_text_window(get_font(cost_rect.height() / 2), cost_rect + t_screen_point(0, 2), entry.window,
                                  "", t_pixel_24(0, 0, 0));
			entry.cost->set_center_horizontal();
			entry.cost->set_center_vertical();
			entry.cost->set_drop_shadow(true, t_pixel_24(200, 200, 200));
			entry.information_button = create_button(m_bitmaps, "information", entry.window, information_position);
			set_help(entry.information_button, help, "information");
			i++;
		}
	}
}

void t_spellbook_window::damage_spells_click(t_button* button)
{
	if (button != NULL && !button->is_pressed())
		return;
	add_spells(t_spell_func(is_damage));
	set_spell_type("damage");
	m_tab = k_tab_damage;
}

void t_spellbook_window::index_click(t_button* button)
{
	scroll_spells(m_first_spell);
}

void t_spellbook_window::add_artifact(t_artifact const& artifact, t_artifact_slot slot, i32 backpack_index,
                                      t_spell_tester const& tester)
{
	if (!artifact.has_effect(k_artifact_effect_spell_charges))
		return;

	bool                          is_potion = artifact.is_potion();
	t_artifact_effect_list const& effects = artifact.get_effects();

	for (i32 i = effects.size() - 1; i >= 0; i--)
	{
		t_artifact_effect const* effect = effects[i];

		if (effect->get_effect() != k_artifact_effect_spell_charges)
			continue;

		t_spell_charges const* charges = dynamic_cast<t_spell_charges const*>(effect);

		if (charges == NULL)
			continue;

		t_spell spell = charges->get_spell();
		i32     spell_points = charges->get_spell_points();
		i32     max_spell_points = charges->get_max_spell_points();

		if (!tester(spell))
			continue;
		for (i32 j = 0; j < m_spells.size(); j++)
		{
			if (m_spells[j].spell == spell && m_spells[j].is_artifact)
			{
				if (is_potion)
				{
					if (m_spells[j].potion_count == 0)
						continue;
					m_spells[j].potion_count++;
					return;
				}
				assert(slot != k_artifact_slot_none);
				if (m_spells[j].spell_points < spell_points)
					m_spells[j] = t_spellbook_window_data(spell, spell_points, max_spell_points, slot);
				return;
			}
		}
		if (slot != k_artifact_slot_none)
			m_spells.push_back(t_spellbook_window_data(spell, spell_points, max_spell_points, slot));
		else
			m_spells.push_back(t_spellbook_window_data(spell, spell_points, max_spell_points, backpack_index));
	}
}

void t_spellbook_window::items_click(t_button* button)
{
	if (button != NULL && !button->is_pressed())
		return;
	m_spells.clear();
	add_artifacts(t_spell_tester());
	set_spell_type("items");
	m_tab = k_tab_items;
}

void t_spellbook_window::add_artifacts(t_spell_tester const& tester)
{
	if (m_creature->get_hero() == NULL)
		return;

	for (t_artifact_slot slot = t_artifact_slot(0); slot < k_artifact_slot_hero_count; enum_incr(slot))
		add_artifact(m_creature->get_artifact(slot), slot, k_not_in_backpack, tester);

	i32 i = m_creature->get_backpack_count();

	while (i--)
		if (m_creature->get_backpack_slot(i).is_potion())
			add_artifact(m_creature->get_backpack_slot(i), k_artifact_slot_none, i, tester);
}

void t_spellbook_window::last_spell_click(t_button* button)
{
	if (m_index_window->is_visible())
	{
		if (m_first_spell <= 0)
			return;
		m_first_spell -= k_spells_per_page;
		if (m_first_spell < 0)
			m_first_spell = 0;
		scroll_spells(m_first_spell);
	}
	else
	{
		if (m_detail_index <= 0)
			return;
		m_detail_index -= 2;
		if (m_detail_index < 0)
			m_detail_index = 0;
		spell_click(NULL, m_detail_index);
	}
}

bool t_spellbook_window::key_down(t_key_event event)
{
	if (event.code == k_key_page_down)
	{
		if (g_game_keys[k_game_key_page_down])
			cycle_spell_tabs(false);
		return true;
	}
	if (event.code == k_key_page_up)
	{
		if (g_game_keys[k_game_key_page_up])
			cycle_spell_tabs(true);
		return true;
	}
	return t_window::key_down(event);
}

void t_spellbook_window::next_spell_click(t_button* button)
{
	if (m_index_window->is_visible())
	{
		if (m_first_spell + k_spells_per_page >= m_spells.size())
			return;
		m_first_spell += k_spells_per_page;
		scroll_spells(m_first_spell);
	}
	else
	{
		if (m_detail_index + 2 >= m_spells.size())
			return;
		m_detail_index += 2;
		spell_click(NULL, m_detail_index);
	}
}

void t_spellbook_window::school_click(t_button* button, t_town_type school)
{
	if (!button->is_pressed())
		return;
	t_school_tester tester(school);

	add_spells(tester);
	set_spell_type(k_town_keyword[school]);
}

static t_external_string const k_text_potion("potion.spellbook");
static t_external_string const k_text_potions("potions.spellbook");
// Unused.
static t_external_string const k_text_charge("charge.spellbook");

static i32 get_spell_cost(t_spellbook_window_data const& data, t_abstract_creature const& creature)
{
	if (!data.is_artifact)
		return creature.get_spell_cost(data.spell);
	if (data.potion_count > 0)
		return 0;
	return get_spell_cost(data.spell);
}

static i32 get_spell_points(t_spellbook_window_data const& data, t_abstract_creature const& creature)
{
	if (!data.is_artifact)
		return creature.get_spell_points();
	return data.spell_points;
}

static std::string get_cost_string(t_spellbook_window_data const& data, i32 cost)
{
	if (!data.is_artifact)
		return k_text_cost.get() + format_string(" %i", cost);
	if (data.potion_count == 0)
		return k_text_cost.get() + format_string(" %i ", cost);
	if (data.potion_count == 1)
		return "1 " + k_text_potion.get();
	return format_string("%i ", data.potion_count) + k_text_potions.get();
}

// Retail bug: the bar of a wand is measured with the width that it had before, and nothing gives it
// its full width again. So a wand with half of its points shows a half, then a quarter, then an
// eighth, each time that a page is shown. Another wand that comes to the same place starts with
// what is left of the bar.
void t_spellbook_window::scroll_spells(i32 index)
{
	std::string   name_format;
	std::string   help_format;
	t_screen_rect rect;
	i32           i;

	m_spell_type_icon->set_visible(true);
	name_format = get_element_name("spellbook", "cast_spell");
	help_format = get_element_help("spellbook", "cast_spell");
	m_detail_windows[0]->set_visible(false);
	m_detail_windows[1]->set_visible(false);
	m_detail_backgrounds[0]->set_visible(false);
	m_detail_backgrounds[1]->set_visible(false);
	m_detail_names[0]->set_visible(false);
	m_detail_names[1]->set_visible(false);
	m_index_button->set_visible(false);
	m_index_window->set_visible(true);
	m_first_spell = index;
	m_header->set_text(replace_keywords(m_header_text, "%page", format_string("%i", index / k_spells_per_page + 1)));
	for (i = 0; i < k_spells_per_page; i++)
	{
		m_frame_windows[i]->set_visible(false);
		m_name_backgrounds[i]->set_visible(false);
		m_cost_backgrounds[i]->set_visible(false);
		m_charge_windows[i]->set_visible(false);
	}
	for (i = 0; i < k_spells_per_page && m_first_spell + i < m_spells.size(); i++)
	{
		t_spell_entry&                 entry = m_spell_entries[i];
		std::string                    cost_text;
		std::string                    text;
		t_handler_1<t_button*>         handler;
		t_spellbook_window_data const& data = m_spells[m_first_spell + i];
		t_spell                        spell = data.spell;
		t_artifact const*              artifact;
		t_bitmap_layer const*          frame;

		if (entry.artifact_icon != NULL || entry.spell_icon != NULL)
		{
			t_town_type alignment = get_spell_alignment(spell);

			if (data.is_artifact)
				frame = m_frames->find("generic");
			else
				frame = m_frames->find(k_town_keyword[alignment]);
			rect = frame->get_rect(); // Unused
			m_frame_windows[i]->set_bitmap(frame, false);
			m_frame_windows[i]->set_visible(true);
			m_name_backgrounds[i]->set_visible(true);
			m_cost_backgrounds[i]->set_visible(true);
		}
		if (data.is_artifact)
		{
			if (data.slot != k_artifact_slot_none)
				artifact = &m_creature->get_artifact(data.slot);
			else
				artifact = &m_creature->get_backpack_slot(data.backpack_index);
			entry.artifact_icon->set_artifact(*artifact);
			entry.button->set_released_image(entry.artifact_icon);
			if (artifact->is_wand())
			{
				t_screen_rect charge_rect = m_bitmaps->find("cost")->get_rect(); // is replaced at once
				t_screen_rect window_rect = m_charge_windows[i]->to_parent(m_charge_windows[i]->get_screen_rect());
				double        part = static_cast<double>(data.spell_points) / data.max_spell_points;

				charge_rect.left = window_rect.left;
				charge_rect.top = window_rect.top;
				charge_rect.right = charge_rect.left + window_rect.width();
				charge_rect.bottom = charge_rect.top + window_rect.height();
#if HOMM4_FIX_BUGS
				// The share is of the whole bar, not of what the page before left of it.
				charge_rect.right = m_bitmaps->find("charges")->get_width() * part + window_rect.left;
#else
				charge_rect.right = window_rect.width() * part + window_rect.left;
#endif
				m_charge_windows[i]->move(charge_rect);
				m_charge_windows[i]->set_visible(true);
			}
		}
		else
		{
			artifact = NULL;
			entry.spell_icon->set_spell(spell);
			entry.button->set_released_image(entry.spell_icon);
		}
		m_frame_windows[i]->set_bitmap(frame, false);
		entry.spell_icon->set_visible(!data.is_artifact);
		entry.artifact_icon->set_visible(data.is_artifact);
		text += replace_keywords(get_spellbook_text(spell), m_creature, spell, m_grail_data, artifact);
		entry.name->set_text(text);

		i32 cost = get_spell_cost(data, *m_creature);
		i32 spell_points = get_spell_points(data, *m_creature);

		cost_text = get_cost_string(data, cost);
		entry.cost->set_text(cost_text);
		if (cost > spell_points)
		{
			entry.cost->set_color(t_pixel_24(170, 0, 0));
			entry.button->enable(false);
		}
		else
		{
			entry.cost->set_color(t_pixel_24(0, 0, 0));
			entry.button->enable(true);
		}
		entry.button->set_help_balloon_text(replace_keywords(name_format, "%spell_name", get_spell_name(spell)));
		entry.button->set_right_click_text(replace_keywords(help_format, "%spell_name", get_spell_name(spell)));
		handler = add_2nd_argument(bound_handler(*this, &t_spellbook_window::cast_spell_click), &data);
		entry.button->set_click_handler(handler);
		entry.information_button->set_click_handler(
			add_2nd_argument(bound_handler(*this, &t_spellbook_window::spell_click), m_first_spell + i));
		entry.window->set_size_from_children();
		entry.window->set_visible(true);
	}
	while (i < k_spells_per_page)
	{
		t_spell_entry& entry = m_spell_entries[i];

		entry.window->set_visible(false);
		i++;
	}
	m_last_button->set_visible(m_first_spell > 0);
	m_next_button->set_visible(m_first_spell + k_spells_per_page < m_spells.size());
}

void t_spellbook_window::spell_click(t_button* button, i32 index)
{
	m_spell_type_icon->set_visible(false);
	m_index_window->set_visible(false);
	m_index_button->set_visible(true);
	m_detail_index = index / 2 * 2;
	m_detail_windows[0]->set_spell(m_spells[m_detail_index]);
	m_detail_windows[0]->set_visible(true);
	m_detail_backgrounds[0]->set_visible(true);
	m_detail_names[0]->set_visible(true);
	if (m_detail_index + 1 >= m_spells.size())
	{
		m_detail_windows[1]->set_visible(false);
		m_detail_backgrounds[1]->set_visible(false);
		m_detail_names[1]->set_visible(false);
	}
	else
	{
		m_detail_windows[1]->set_spell(m_spells[m_detail_index + 1]);
		m_detail_windows[1]->set_visible(true);
		m_detail_backgrounds[1]->set_visible(true);
		m_detail_names[1]->set_visible(true);
	}
	m_last_button->set_visible(m_detail_index > 0);
	m_next_button->set_visible(m_detail_index + 2 < m_spells.size());
}

void t_spellbook_window::summoning_click(t_button* button)
{
	if (button != NULL && !button->is_pressed())
		return;
	add_spells(t_spell_func(is_summoning));
	set_spell_type("summoning");
	m_tab = k_tab_summoning;
}

t_spellbook_detail_window::t_spellbook_detail_window(t_screen_point point, t_abstract_creature const* creature,
                                                     t_window* parent, t_spellbook_window* spellbook,
                                                     t_cached_grail_data_source const& grail_data,
                                                     t_window* name_background, t_text_window* name)
	: t_window(t_screen_rect(point.x, point.y, point.x, point.y), k_invisible, parent), m_grail_data(grail_data)
{
	t_screen_rect rect;
	t_screen_rect icon_rect;

	m_spellbook = spellbook;
	m_bitmaps = k_bitmaps.get();
	m_creature = creature;
	m_frames = k_frame_bitmaps.get();
	m_name_background = name_background;
	m_name = name;

	icon_rect = m_frames->find("spell_icon")->get_rect();
	rect = m_bitmaps->find("spell_details")->get_rect();
	point = rect.top_left();

	rect = m_bitmaps->find("description_text")->get_rect() - point;
	m_help_text = new t_text_window(get_font(20), rect, this, "", t_pixel_24(0, 0, 0), true);
	m_help_text->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	m_text_height = rect.height();
	m_text_width = rect.width();
	m_flavor_text = new t_text_window(k_script_font.get(), rect, this, "", t_pixel_24(0, 0, 0), true);
	m_flavor_text->set_drop_shadow(true, t_pixel_24(200, 200, 200));

	rect = m_bitmaps->find("spell_details_scroll_up")->get_rect() - point;
	m_up_button = new t_button(rect.top_left(), this);
	set_button_layers(m_up_button, k_arrow_button_bitmaps.get(), "up");
	m_up_button->set_click_handler(bound_handler(*this, &t_spellbook_detail_window::scroll_up));
	rect = m_bitmaps->find("spell_details_scroll_down")->get_rect() - point;
	m_down_button = new t_button(rect.top_left(), this);
	set_button_layers(m_down_button, k_arrow_button_bitmaps.get(), "down");
	m_down_button->set_click_handler(bound_handler(*this, &t_spellbook_detail_window::scroll_down));

	rect = m_bitmaps->find("cast_spell_detail")->get_rect() - point;
	m_cast_button = new t_button(k_cast_button.get(), rect.top_left(), this, "");

	rect = m_bitmaps->find("spell_details")->get_rect() - point;
	m_frame = new t_bitmap_layer_window(NULL, rect.top_left(), this, false);
	rect += icon_rect.top_left();
	m_spell_icon = new t_spell_icon_window(k_spell_none, rect, this);
	m_artifact_icon = new t_artifact_icon(rect.top_left()
	                                          + (rect.size() - t_screen_point(k_artifact_icon_size, k_artifact_icon_size)) / 2,
                                       this);
	rect = m_bitmaps->find("icon_silhouette")->get_rect() - point;
	m_icon_window = new t_blended_bitmap_window(NULL, rect.top_left(), this, true, 4);
	m_spell = k_spell_none;
}

// Retail bug: the same spell of an artifact counts as the same. So the page and its button can stay
// with the hero's own spell when that of an artifact is chosen, and the other way round.
void t_spellbook_detail_window::set_spell(t_spellbook_window_data const& data)
{
#if HOMM4_FIX_BUGS
	// The spell of an artifact is another entry than the hero's own, and than that of another
	// artifact.
	if (data.spell == m_spell.spell && data.is_artifact == m_spell.is_artifact && data.slot == m_spell.slot
     && data.backpack_index == m_spell.backpack_index)
		return;
#else
	if (data.spell == m_spell.spell)
		return;
#endif

	std::string help = get_spell_help(data.spell);
	std::string flavor_text = get_spell_flavor_text(data.spell);
	std::string spell_name = get_spell_name(data.spell);

	m_artifact_icon->set_visible(data.is_artifact);
	m_spell_icon->set_visible(!data.is_artifact);
	if (data.is_artifact)
	{
		t_artifact const* artifact;

		if (data.slot != k_artifact_slot_none)
			artifact = &m_creature->get_artifact(data.slot);
		else
			artifact = &m_creature->get_backpack_slot(data.backpack_index);
		m_artifact_icon->set_artifact(*artifact);
		spell_name = artifact->get_name(false);
		help = artifact->get_help_text();
	}
	else
	{
		spell_name = get_spell_name(data.spell);
		m_spell_icon->set_spell(data.spell);
	}
	m_name_background->set_visible(true);
	m_name->set_visible(true);
	m_first_line = 0;
	m_spell = data;

	i32 cost = get_spell_cost(data, *m_creature);
	i32 spell_points = get_spell_points(data, *m_creature);

	help += "\n\n";
	help += get_cost_string(data, cost);

	std::string text = get_spellbook_text(data.spell);

	text = replace_keywords(text, "%spell_name", "");

	if (!text.empty())
		help += "\n" + replace_keywords(text, m_creature, data.spell, m_grail_data, NULL);

	t_cached_ptr<t_font> const& font = m_help_text->get_font();

	font->wrap_text(m_help_lines, help.c_str(), m_text_width);

	t_cached_ptr<t_font> const& flavor_font = m_flavor_text->get_font();

	flavor_font->wrap_text(m_flavor_lines, flavor_text.c_str(), m_text_width);

	i32 height = font->get_height() * m_help_lines.size() + flavor_font->get_height() * m_flavor_lines.size() + 20;

	if (height > m_text_height)
	{
		m_down_button->set_visible(true);
		m_up_button->set_visible(true);
	}
	else
	{
		m_down_button->set_visible(false);
		m_up_button->set_visible(false);
	}
	set_text_windows();

	t_town_type           alignment = get_spell_alignment(data.spell);
	t_bitmap_layer const* frame;

	if (data.is_artifact)
		frame = m_frames->find("generic");
	else
		frame = m_frames->find(k_town_keyword[alignment]);

	t_screen_rect rect = frame->get_rect(); // Unused

	m_frame->set_bitmap(frame, false);
	m_frame->set_visible(true);
	m_name->set_text(spell_name);
	m_icon = get_spell_icon(data.spell, 180);
	m_icon_window->set_bitmap(m_icon, false);

	t_handler_1<t_button*> handler;

	handler = add_2nd_argument(bound_handler(*m_spellbook, &t_spellbook_window::cast_spell_click),
                            static_cast<t_spellbook_window_data const*>(&m_spell));
	m_cast_button->set_click_handler(handler);
	help = get_element_name("spellbook", "cast_spell");
	m_cast_button->set_help_balloon_text(replace_keywords(help, "%spell_name", spell_name));
	help = get_element_help("spellbook", "cast");

	t_help_block const& help_block = get_help_block("spellbook");
	t_item_help const&  item = help_block["cast"];

	m_cast_button->set_right_click_text(item.help);
	m_cast_button->enable(spell_points >= cost);
	set_size_from_children();
}

void t_spellbook_detail_window::scroll_down(t_button* button)
{
	m_first_line++;
	set_text_windows();
}

void t_spellbook_detail_window::scroll_up(t_button* button)
{
	if (m_first_line > 0)
	{
		m_first_line--;
		set_text_windows();
	}
}

// Shows the spell's help text from the first line scrolled to and, 20 pixels below it, as many
// lines of the flavor text as still fit; if not even one fits, the flavor text is hidden.
// Scrolling past the end of the help hides it and takes the gap away, one line of the help font
// at a time.
//
// Retail bug: the flavor text always starts with its own first line. If it has more lines than
// the whole window holds, its end cannot be reached: the down button stays enabled, every click
// only counts, and the up button needs as many clicks before anything moves again.
void t_spellbook_detail_window::set_text_windows()
{
	if (m_first_line < 0)
		m_first_line = 0;

	t_screen_rect               rect = m_help_text->get_screen_rect();
	t_cached_ptr<t_font> const& font = m_help_text->get_font();
	i32                         height;

	if (m_first_line >= m_help_lines.size())
	{
		m_help_text->set_visible(false);
		height = 20 - font->get_height() * (m_first_line - m_help_lines.size());
		if (height < 0)
			height = 0;
	}
	else
	{
		m_help_text->set_visible(true);

		t_string_vector lines;
		std::string*    first = m_help_lines.data() + m_first_line;

		lines.assign(first, m_help_lines.data() + m_help_lines.size());
		m_help_text->set_wrapped_text(lines, m_text_width);

		t_screen_rect text_rect = rect;

		height = m_help_text->get_text_height();
		if (height > m_text_height)
			height = m_text_height;
		text_rect.bottom = text_rect.top + height;
		m_help_text->move_screen_rect(text_rect, true);
		height += 20;
	}

	t_cached_ptr<t_font> const& flavor_font = m_flavor_text->get_font();

	if (height + flavor_font->get_height() > m_text_height)
	{
		m_flavor_text->set_visible(false);
		m_down_button->enable(true);
	}
	else
	{
		m_flavor_text->set_visible(true);

		t_screen_rect text_rect = rect;

		text_rect.top = rect.top + height;
		text_rect.bottom = rect.top + m_text_height;
		m_flavor_text->move_screen_rect(text_rect, true);

		i32 count = text_rect.height() / flavor_font->get_height();

#if HOMM4_FIX_BUGS
		// Once the help text and the gap below it are gone, each further click moves the flavor
		// text by a line, and the button to go down stops at its last one. Without this a flavor
		// text with more lines than the window never shows its end, and the clicks only count.
		i32 line_count = m_flavor_lines.size();
		i32 gap_clicks = (20 + font->get_height() - 1) / font->get_height();
		i32 first_line = m_first_line - static_cast<i32>(m_help_lines.size()) - gap_clicks;

		if (first_line < 0)
			first_line = 0;
		if (first_line > line_count)
			first_line = line_count;
		if (count > line_count - first_line)
			count = line_count - first_line;

		t_string_vector lines;
		t_string_vector::iterator first = m_flavor_lines.begin() + first_line;

		lines.assign(first, first + count);
		m_flavor_text->set_wrapped_text(lines, m_text_width);
		m_down_button->enable(first_line + count < line_count);
#else
		if (count > m_flavor_lines.size())
			count = m_flavor_lines.size();

		t_string_vector lines;
		std::string*    last = m_flavor_lines.data() + count;

		lines.assign(m_flavor_lines.data(), last);
		m_flavor_text->set_wrapped_text(lines, m_text_width);
		m_down_button->enable(count < m_flavor_lines.size());
#endif
	}
	m_up_button->enable(m_first_line > 0);
}
