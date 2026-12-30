#include "precompiled.h"

#include "mage_guild_window.h"

// Chosen for the match, not proven: the header of t_adventure_frame, which the constructor names
// and hands on. With it the type information calls no class of this file ambiguous, as in the
// original; but that holds in only 2 of 15 shifts of the compiler's memory, so the mark is no
// evidence for the line.
#include "adventure_frame.h"
#include "army.h"
#include "bitmap_layer_cache_window.h"
#include "bitmap_layer_window.h"
#include "blended_bitmap_window.h"
#include "button.h"
#include "creature_stack.h"
#include "debug_message.h"
#include "elements_of.h"
#include "format_string.h"
#include "hero.h"
#include "interface_help.h"
#include "portrait_size.h"
#include "replace_keywords.h"
#include "screen_resolution.h"
#include "spell_icon.h"
#include "spell_icon_window.h"
#include "spell_properties.h"
#include "standard_fonts.h"
#include "string_insensitive_compare.h"
#include "text_window.h"
#include "town.h"
#include "town_type.h"

#include <algorithm>

// Whose alignment the spells of a column have: the town's own, or that of one of the libraries.
enum t_guild_column
{
	k_guild_column_town,
	k_guild_column_first_library,
	k_guild_column_second_library,
	k_guild_column_count
};

namespace
{
	class t_sort_spells
	{
	public:
		bool operator()(t_spell left, t_spell right) const;
	};
}

DATA_AT(0x00abe008)
static t_bitmap_group_cache const k_book_bitmaps("dialog.mage_guild.book");
DATA_AT(0x00abe000)
extern t_bitmap_group_cache const k_frame_bitmaps("icons.spellbook_frames");

// One for a screen 1024 pixels wide and one for a wider screen, of each type of
// town that has a mage guild.
DATA_AT(0x00abdfb0)
static t_bitmap_group_cache const k_backgrounds[] =
{
	"dialog.mage_guild.life_1024",
	"dialog.mage_guild.life_1280",
	"dialog.mage_guild.order_1024",
	"dialog.mage_guild.order_1280",
	"dialog.mage_guild.death_1024",
	"dialog.mage_guild.death_1280",
	"dialog.mage_guild.chaos_1024",
	"dialog.mage_guild.chaos_1280",
	"dialog.mage_guild.nature_1024",
	"dialog.mage_guild.nature_1280",
};

VA(0x0075f7c0, 0x998)
t_mage_guild_window::t_mage_guild_window(t_town const* town, t_army const* army, t_window* parent, t_adventure_frame* frame)
	: t_window(k_invisible, parent), t_adventure_frame_listener(frame)
{
	t_screen_rect   window_rect;
	t_screen_rect   rect;
	t_bitmap_layer* layer;
	t_window*       window;
	int             i;
	// Chosen for the match, not proven: the debug build has 4 bytes in its frame here that nothing
	// reads; the name is ours.
	t_button*       button;

	m_current_page = 0;
	m_town = town;
	m_army = army;
	m_bitmaps = k_book_bitmaps.get();
	m_frame_bitmaps = k_frame_bitmaps.get();

	t_screen_point origin(0, 0);
	t_screen_point position(0, 0);

	rect = get_parent()->get_client_rect();
	if (rect.width() >= k_medium_resolution_width)
	{
		int index = town->get_type() * 2;

		if (rect.width() > k_medium_resolution_width)
			index++;
		assert(index < ELEMENTS_OF(k_backgrounds));
		m_background_bitmaps = k_backgrounds[index].get();
		window_rect = m_background_bitmaps->get_rect();
		window_rect += (rect.size() - window_rect.size()) / 2;
		layer = m_background_bitmaps->find("top");
		window = new t_bitmap_layer_window(layer, origin, this);
		layer = m_background_bitmaps->find("left");
		window = new t_bitmap_layer_window(layer, origin, this);
		layer = m_background_bitmaps->find("bottom");
		window = new t_bitmap_layer_window(layer, origin, this);
		layer = m_background_bitmaps->find("right");
		window = new t_bitmap_layer_window(layer, origin, this);
		position = m_background_bitmaps->find("book_pages")->get_rect().top_left();
	}
	else
		window_rect = rect;
	init(window_rect);
	layer = m_bitmaps->find("book_pages");
	window = new t_bitmap_layer_window(layer, position, this);

	window_rect = window->get_client_rect();
	m_index_window = new t_window(window_rect, k_invisible, window);
	m_detail_window = new t_window(window_rect, k_invisible, window);
	m_detail_window->set_visible(false);

	std::vector<t_guild_spell> const& spells = m_town->get_spells();

	for (i = 0; i < spells.size(); i++)
	{
		if (spells[i].is_available)
			m_spells.push_back(spells[i].spell);
	}
	std::sort(m_spells.begin(), m_spells.end(), t_sort_spells());
	create_buttons(position);
	create_spell_icons();
	create_labels();
	create_detail_page();
	create_hero_icons();
	m_current_page = 1;
	change_spell_set_visibility(false);
	m_current_page = 0;
	change_spell_set_visibility(true);
	if (m_spell_buttons[1].size() == 0)
	{
		m_last_page_button->set_visible(false);
		m_next_page_button->set_visible(false);
	}
}

void t_mage_guild_window::close_click(t_button* button)
{
	close();
}

// Evidence: folded with t_scenario_info_window::close_dialog.
void t_mage_guild_window::close_dialog()
{
	if (is_open())
		close_click(NULL);
}

DATA_AT(0x00abdfa0)
static t_button_cache k_mage_guild_close_button("button.mage_guild.close");
DATA_AT(0x00abdf90)
static t_button_cache k_last_spell_button("button.mage_guild.last_spell");
DATA_AT(0x00abdf80)
static t_button_cache k_next_spell_button("button.mage_guild.next_spell");
DATA_AT(0x00abdf70)
static t_button_cache k_last_hero_button("button.spellbook.last_hero");
DATA_AT(0x00abdf60)
static t_button_cache k_next_hero_button("button.spellbook.next_hero");
DATA_AT(0x00abdf50)
extern t_button_cache k_spellbook_index_button("button.spellbook.index");

VA(0x00760520, 0xf37)
void t_mage_guild_window::create_buttons(t_screen_point origin)
{
	t_button*           button;
	t_screen_rect       rect;
	t_help_block const& help = get_help_block("mage_guild");
	t_help_block const& shared_help = get_help_block("shared");

	rect = m_bitmaps->find("close_button")->get_rect();
	button = new t_button(k_mage_guild_close_button.get(), rect.top_left() + origin, this, "");
	button->set_click_handler(bound_handler(*this, &t_mage_guild_window::close_click));
	set_help(button, shared_help, "cancel");
	button->add_hotkey(t_key_event(k_key_escape));
	rect = m_bitmaps->find("last_spell_button")->get_rect();
	m_last_spell_button = new t_button(k_last_spell_button.get(), rect.top_left(), m_detail_window, "");
	m_last_spell_button->set_click_handler(bound_handler(*this, &t_mage_guild_window::last_spell_click));
	rect = m_bitmaps->find("next_spell_button")->get_rect();
	m_next_spell_button = new t_button(k_next_spell_button.get(), rect.top_left(), m_detail_window, "");
	m_next_spell_button->set_click_handler(bound_handler(*this, &t_mage_guild_window::next_spell_click));
	rect = m_bitmaps->find("previous_page")->get_rect();
	m_last_page_button = new t_button(k_last_spell_button.get(), rect.top_left(), m_index_window, "");
	m_last_page_button->set_click_handler(bound_handler(*this, &t_mage_guild_window::last_page_click));
	m_last_page_button->set_visible(false);
	rect = m_bitmaps->find("next_page")->get_rect();
	m_next_page_button = new t_button(k_next_spell_button.get(), rect.top_left(), m_index_window, "");
	m_next_page_button->set_click_handler(bound_handler(*this, &t_mage_guild_window::next_page_click));
	m_next_page_button->set_visible(true);
	rect = m_bitmaps->find("last_hero_button")->get_rect();
	m_last_hero_button = new t_button(k_last_hero_button.get(), rect.top_left(), m_detail_window, "");
	rect = m_bitmaps->find("next_hero_button")->get_rect();
	m_next_hero_button = new t_button(k_next_hero_button.get(), rect.top_left(), m_detail_window, "");
	m_last_hero_button->set_click_handler(bound_handler(*this, &t_mage_guild_window::last_hero_click));
	m_next_hero_button->set_click_handler(bound_handler(*this, &t_mage_guild_window::next_hero_click));
	rect = m_bitmaps->find("index_button")->get_rect();
	button = new t_button(k_spellbook_index_button.get(), rect.top_left(), m_detail_window, "");
	button->set_click_handler(bound_handler(*this, &t_mage_guild_window::index_click));
	set_help(button, help, "back_to_index");
	button->add_hotkey(t_key_event(k_key_enter));
}
// Evidence: it is empty in the debug build, too.
void t_mage_guild_window::create_detail_page()
{
}


DATA_AT(0x00abdf38)
extern t_external_string       k_text_hero_list("hero_list.mage_guild");
DATA_AT(0x00abdf20)
static t_external_string const k_text_level_spells("level_x_spells.mage_guild");
DATA_AT(0x00abdf18)
extern t_pointer_cache<t_font> k_script_font("script.18");

VA(0x007617e0, 0xb70)
void t_mage_guild_window::create_labels()
{
	t_screen_point  origin(0, 0);
	t_screen_rect   rect;
	std::string     text;
	t_bitmap_layer* layer;
	t_window*       window;
	t_text_window*  text_window;
	int             level;

	for (level = 1; level <= k_spell_level_count; level++)
	{
		int index = 0;

		index = level;
		if (level == 3)
			index = 1;
		else if (level == 4)
			index = 2;
		layer = m_bitmaps->find(format_string("level_%i_spells_background", index));
		rect = layer->get_rect();
		window = new t_bitmap_layer_window(layer, origin, m_index_window);
		window->set_visible(false);

		int page = 0;

		if (level > 2)
			page = 1;
		m_level_backgrounds[page].push_back(window);
		rect = m_bitmaps->find(format_string("level_%i_spells", level))->get_rect();
		text = replace_keywords(k_text_level_spells, "%level", format_string("%i", level));
		text_window = new t_text_window(get_font(rect.height()), rect, m_index_window, text, t_pixel_24(0, 0, 0));
		text_window->set_center_horizontal();
		text_window->set_center_vertical();
		text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
		text_window->set_visible(false);
		m_level_texts[page].push_back(text_window);
	}
	rect = m_bitmaps->find("spell_name")->get_rect();
	m_spell_name = new t_text_window(get_font(rect.height()), rect, m_detail_window, "", t_pixel_24(0, 0, 0));
	m_spell_name->set_center_horizontal();
	m_spell_name->set_center_vertical();
	m_spell_name->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	rect = m_bitmaps->find("description_text")->get_rect();
	m_description = new t_text_window(get_font(20), rect, m_detail_window, "", t_pixel_24(0, 0, 0));
	m_description->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	m_max_description_height = rect.height();
	m_flavor_text = new t_text_window(k_script_font.get(), rect, m_detail_window, "", t_pixel_24(0, 0, 0));
	m_flavor_text->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	rect = m_bitmaps->find("hero_list")->get_rect();
	text_window = new t_text_window(get_font(rect.height()), rect, m_detail_window, k_text_hero_list, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	text_window->set_center_vertical();
	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
}

VA(0x00762350, 0x559)
void t_mage_guild_window::create_hero_icons()
{
	t_screen_rect   text_rect;
	t_screen_point  origin;
	t_screen_point  portrait_origin;
	t_screen_rect   rect;
	t_bitmap_layer* layer;

	layer = m_frame_bitmaps->find("hero_frame");
	origin = layer->get_rect().top_left();
	rect = m_frame_bitmaps->find("hero_portrait")->get_rect();
	portrait_origin = rect.top_left() - origin;
	text_rect = m_frame_bitmaps->find("hero_text")->get_rect() - origin;
	for (int i = 0; i < k_hero_window_count; i++)
	{
		rect = m_bitmaps->find(format_string("hero_frame_%i", i + 1))->get_rect();
		m_hero_windows[i].portrait = new t_bitmap_layer_cache_window(t_cached_ptr<t_bitmap_layer>(),
		                                                             portrait_origin + rect.top_left(), m_detail_window, false);
		m_hero_windows[i].frame = new t_bitmap_layer_window(layer, rect.top_left(), m_detail_window, false);
		m_hero_windows[i].text = new t_text_window(get_font(16), text_rect + rect.top_left(), m_detail_window, "",
		                                           t_pixel_24(0, 0, 0));
		m_hero_windows[i].text->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	}
}

// The place of a spell on the two pages of the index.
//
//     m_current_page   level   of the town   of its first library   others
//           0            1        1 2 3            4 5               6 7
//                        2        1 2 3            4 5               6 7
//           1            3        1 2              3 4               5 6
//                        4        1 2              3                 4
//                        5        1                2                 3
//
// A number is the one in the name of a layer, level_1_frame_3 for the third spell of the town's own
// alignment at level 1. 0 stands for no place.
DATA_AT(0x0098b480)
static int const k_spell_positions[k_spell_level_count][k_guild_column_count][3] =
{
	{{1, 2, 3}, {4, 5, 0}, {6, 7, 0}},
	{{1, 2, 3}, {4, 5, 0}, {6, 7, 0}},
	{{1, 2, 0}, {3, 4, 0}, {5, 6, 0}},
	{{1, 2, 0}, {3, 0, 0}, {4, 0, 0}},
	{{1, 0, 0}, {2, 0, 0}, {3, 0, 0}},
};

// Evidence: Heroes IV 1.x adds 6 to top and bottom of the name of a spell; Complete still
// adds a point, now (0, 0).
//
// Evidence: the debug build stores the result of one call in front of layer_name;
// m_spells.begin() would fit it and all five releases as well, m_spells.size() does not fit the
// Chinese edition. Its distances from the frame pointer show which locals stand at the top. It
// has eight calls more where layer is 0.
VA(0x007628b0, 0xe87)
void t_mage_guild_window::create_spell_icons()
{
	t_town_type     town_type = m_town->get_type(); // Dead in retail (never read): for the message below
	std::string     layer_name;
	int             column_counts[k_spell_level_count][k_guild_column_count];
	t_screen_rect   rect;
	t_screen_rect   spell_background_rect;
	t_screen_rect   name_rect;
	t_screen_rect   icon_rect;
	t_bitmap_layer* layer;
	t_bitmap_layer* frame;
	t_window*       window;
	t_spell         spell;
	t_town_type     alignment;
	int             level;
	int             column;
	int             index;
	int             position;
	int             i;

	memset(column_counts, 0, sizeof(column_counts));
	rect = m_bitmaps->find("level_1_frame_1")->get_rect();
	spell_background_rect = m_bitmaps->find("spell_background")->get_rect() - rect.top_left();
	name_rect = m_bitmaps->find("level_1_name_1")->get_rect() - rect.top_left();
	icon_rect = m_frame_bitmaps->find("spell_icon")->get_rect();
	for (i = 0; i < m_spells.size(); i++)
	{
		spell = m_spells[i];
		level = get_spell_level(spell);
		alignment = get_spell_alignment(spell);
		if (alignment == m_town->get_type())
			column = k_guild_column_town;
		else if (alignment == m_town->get_library_type(k_building_library_1))
			column = k_guild_column_first_library;
		else
			column = k_guild_column_second_library;
		index = column_counts[level - 1][column]++;
		position = k_spell_positions[level - 1][column][index];

		layer_name = format_string("level_%i_frame_%i", level, position);
		layer = m_bitmaps->find(layer_name);
		if (layer == NULL)
		{
			// Evidence: the debug build has these calls here: one with three constants, as an
			// assertion has, then the message, with room for a name and two keywords, one of
			// them by a local that lies deeper in the frame. The text is a guess.
			assert(false);
			DEBUG_MESSAGE(format_string("Could not find layer %s for a spell of %s in a town of %s\n",
			                            layer_name.c_str(), k_town_keyword[alignment], k_town_keyword[town_type]).c_str());
			continue;
		}
		rect = layer->get_rect();
		frame = m_frame_bitmaps->find(k_town_keyword[alignment]);
		window = new t_bitmap_layer_window(frame, rect.top_left(), m_index_window, false);
		window->set_visible(false);

		int page = 0;

		if (level > 2)
			page = 1;
		m_spell_frames[page].push_back(window);

		t_button* button = new t_button(icon_rect.top_left() + rect.top_left(), m_index_window);

		window = new t_spell_icon_window(spell, icon_rect - icon_rect.top_left(), button);
		button->set_released_image(window);
		button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_mage_guild_window::spell_click), spell));
		button->set_visible(false);
		m_spell_buttons[page].push_back(button);
		layer = m_bitmaps->find("spell_background");

		t_screen_rect window_rect = spell_background_rect + rect.top_left();

		window = new t_bitmap_layer_window(layer, window_rect.top_left(), m_index_window, false);
		window->set_visible(false);
		m_spell_backgrounds[page].push_back(window);

		t_text_window* text_window
			= new t_text_window(get_font(14), name_rect + rect.top_left() + t_screen_point(0, 0), m_index_window,
			                    get_spell_name(spell), t_pixel_24(0, 0, 0));

		text_window->set_center_horizontal();
		text_window->set_center_vertical();
		text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
		text_window->set_visible(false);
		m_spell_names[page].push_back(text_window);
	}
	layer = m_bitmaps->find("spell_name_background");
	rect = layer->get_rect();
	m_spell_name_background = new t_bitmap_layer_window(layer, rect.top_left(), m_detail_window, false);
	m_spell_name_background->set_visible(false);
	layer = m_bitmaps->find("hero_list_background");
	rect = layer->get_rect();
	window = new t_bitmap_layer_window(layer, rect.top_left(), m_detail_window, false);
	rect = m_bitmaps->find("spell_frame")->get_rect();
	m_spell_frame = new t_bitmap_layer_window(NULL, rect.top_left(), m_detail_window);
	m_spell_icon = new t_spell_icon_window(k_spell_none, icon_rect + rect.top_left(), m_detail_window);
	rect = m_bitmaps->find("icon_silhouette")->get_rect();
	m_silhouette_window = new t_blended_bitmap_window(NULL, rect.top_left(), m_detail_window, true, 4);
}

VA(0x00763740, 0x21)
void t_mage_guild_window::index_click(t_button* button)
{
	m_detail_window->set_visible(false);
	m_index_window->set_visible(true);
}

VA(0x00763770, 0x14)
void t_mage_guild_window::last_hero_click(t_button* button)
{
	if (m_first_hero > 0)
		scroll_hero_list(m_first_hero - 1);
}

VA(0x00763790, 0x65)
void t_mage_guild_window::last_page_click(t_button* button)
{
	change_spell_set_visibility(false);
	m_current_page--;
	if (m_current_page < 0)
		m_current_page = 0;
	if (m_current_page == 0)
	{
		m_last_page_button->set_visible(false);
		m_next_page_button->set_visible(true);
	}
	else
	{
		m_last_page_button->set_visible(true);
		m_next_page_button->set_visible(false);
	}
	change_spell_set_visibility(true);
}

static t_spell get_last_spell(t_spell spell, std::vector<t_spell> const& spells)
{
	std::vector<t_spell>::const_iterator position = std::lower_bound(spells.begin(), spells.end(), spell, t_sort_spells());

	if (position == spells.begin())
		return k_spell_none;
	position--;
	return *position;
}

VA(0x00763800, 0x89)
void t_mage_guild_window::last_spell_click(t_button* button)
{
	t_spell spell = get_last_spell(m_current_spell, m_spells);

	if (spell != k_spell_none)
		spell_click(button, spell);
}

VA(0x00763890, 0xc1)
inline bool t_sort_spells::operator()(t_spell left, t_spell right) const
{
	return string_insensitive_compare(get_spell_name(left), get_spell_name(right)) < 0;
}

VA(0x00763960, 0x32)
void t_mage_guild_window::next_hero_click(t_button* button)
{
	if (m_first_hero + k_hero_window_count < m_heroes.size())
		scroll_hero_list(m_first_hero + 1);
}

VA(0x007639a0, 0x6a)
void t_mage_guild_window::next_page_click(t_button* button)
{
	change_spell_set_visibility(false);
	m_current_page++;
	if (m_current_page > k_page_count - 1)
		m_current_page = k_page_count - 1;
	if (m_current_page == 0)
	{
		m_last_page_button->set_visible(false);
		m_next_page_button->set_visible(true);
	}
	else
	{
		m_last_page_button->set_visible(true);
		m_next_page_button->set_visible(false);
	}
	change_spell_set_visibility(true);
}

static t_spell get_next_spell(t_spell spell, std::vector<t_spell> const& spells)
{
	std::vector<t_spell>::const_iterator position = std::lower_bound(spells.begin(), spells.end(), spell, t_sort_spells());

	if (position == spells.end())
		return k_spell_none;
	position++;
	if (position == spells.end())
		return k_spell_none;
	return *position;
}

VA(0x00763a10, 0x91)
void t_mage_guild_window::next_spell_click(t_button* button)
{
	t_spell spell = get_next_spell(m_current_spell, m_spells);

	if (spell != k_spell_none)
		spell_click(button, spell);
}

DATA_AT(0x00abdf00)
extern t_external_string k_text_cost("Cost.mage_guild");

VA(0x00763bc0, 0x598)
void t_mage_guild_window::spell_click(t_button* button, t_spell spell)
{
	std::string text = get_spell_help(spell);

	text += "\n\n" + k_text_cost.get() + ": " + format_string("%i", get_spell_cost(spell));
	m_index_window->set_visible(false);
	m_detail_window->set_visible(true);
	m_spell_name->set_text(get_spell_name(spell));
	m_description->set_text(text);

	t_screen_rect rect = m_description->get_screen_rect();
	int           height = m_description->get_text_height();

	if (height > m_max_description_height)
		height = m_max_description_height;
	rect.bottom = rect.top + height;
	m_description->move_screen_rect(rect, true);

	t_screen_rect flavor_rect = rect;

	flavor_rect.top = rect.bottom + 20;
	flavor_rect.bottom = rect.top + m_max_description_height;
	if (flavor_rect.bottom < flavor_rect.top)
		m_flavor_text->set_visible(false);
	else
	{
		m_flavor_text->set_visible(true);
		m_flavor_text->move_screen_rect(flavor_rect, true);
		m_flavor_text->set_text(get_spell_flavor_text(spell));
	}
	m_spell_icon->set_spell(spell);

	t_town_type     alignment = get_spell_alignment(spell);
	t_bitmap_layer* layer = m_frame_bitmaps->find(k_town_keyword[alignment]);

	m_spell_frame->set_bitmap(layer, false);
	m_current_spell = spell;
	m_spell_bitmap = get_spell_icon(spell, 180);
	m_silhouette_window->set_bitmap(m_spell_bitmap, false);
	m_spell_name_background->set_visible(true);
	m_last_spell_button->set_visible(get_last_spell(spell, m_spells) != k_spell_none);
	m_next_spell_button->set_visible(get_next_spell(spell, m_spells) != k_spell_none);
	m_heroes.clear();
	set_hero_list(m_town->get_garrison());
	if (m_army != NULL)
		set_hero_list(m_army->get_creatures());
	scroll_hero_list(0);
}

void t_mage_guild_window::set_hero_list(t_creature_array const& creatures)
{
	int i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = creatures[i].get_hero();

		if (hero == NULL)
			continue;
		if (hero->knows_spell(m_current_spell))
			m_heroes.push_back(hero);
	}
}

DATA_AT(0x00abdee8)
static t_external_string const k_text_no_knowledge("no_knowledge.mage_guild");

VA(0x00764270, 0x3f6)
void t_mage_guild_window::scroll_hero_list(int index)
{
	std::string name = get_spell_name(m_current_spell);
	std::string text;
	int         i;

	m_first_hero = index;
	text = get_mage_guild_text(m_current_spell);
	for (i = 0; i < k_hero_window_count && m_first_hero + i < m_heroes.size(); i++)
	{
		t_hero const* hero = m_heroes[index + i];

		m_hero_windows[i].frame->set_visible(true);
		m_hero_windows[i].portrait->set_visible(true);
		m_hero_windows[i].text->set_visible(true);
		m_hero_windows[i].portrait->set_bitmap(hero->get_portrait(k_small_portrait_size, false), false);
		m_hero_windows[i].text->set_text(replace_keywords(text, hero, m_current_spell, m_town->get_grail_data(), NULL));
	}
	while (i < k_hero_window_count)
	{
		m_hero_windows[i].frame->set_visible(false);
		m_hero_windows[i].portrait->set_visible(false);
		m_hero_windows[i].text->set_visible(false);
		i++;
	}
	m_last_hero_button->set_visible(index > 0);
	m_next_hero_button->set_visible(index + k_hero_window_count < m_heroes.size());
	if (m_heroes.size() == 0)
	{
		m_hero_windows[0].text->set_text(replace_keywords(k_text_no_knowledge, "%spell_name", name));
		m_hero_windows[0].text->set_visible(true);
	}
}

VA(0x00764670, 0x19d)
void t_mage_guild_window::change_spell_set_visibility(bool visible)
{
	t_window_list::iterator window;
	int                     i;
	int                     max_level = 0;

	if (visible)
	{
		int j;

		for (j = 0; j < m_spells.size(); j++)
		{
			int level = get_spell_level(m_spells[j]);

			if (level > max_level)
				max_level = level;
		}
	}
	for (window = m_spell_buttons[m_current_page].begin(); window != m_spell_buttons[m_current_page].end(); ++window)
		(*window)->set_visible(visible);
	for (window = m_spell_names[m_current_page].begin(); window != m_spell_names[m_current_page].end(); ++window)
		(*window)->set_visible(visible);
	i = 0;
	// Retail bug: the second page begins with the texts of level 3, but they are
	// counted from 0 here too.
	for (window = m_level_texts[m_current_page].begin(); window != m_level_texts[m_current_page].end(); ++window, i++)
	{
		if (visible && i >= max_level)
			continue;
		(*window)->set_visible(visible);
	}
	i = 0;
	for (window = m_level_backgrounds[m_current_page].begin(); window != m_level_backgrounds[m_current_page].end(); ++window, i++)
	{
		if (visible && i >= max_level)
			continue;
		(*window)->set_visible(visible);
	}
	for (window = m_spell_backgrounds[m_current_page].begin(); window != m_spell_backgrounds[m_current_page].end(); ++window)
		(*window)->set_visible(visible);
	for (window = m_spell_frames[m_current_page].begin(); window != m_spell_frames[m_current_page].end(); ++window)
		(*window)->set_visible(visible);
}
