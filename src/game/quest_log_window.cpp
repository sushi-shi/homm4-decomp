#include "precompiled.h"

// Chosen for the match, not proven: the class is named here, in front of the header that uses it.
class t_adventure_map;

#include "quest_log_window.h"

#include "adv_keymaster_tent.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "center_map_window.h"
#include "external_string.h"
#include "format_string.h"
#include "interface_help.h"
#include "player.h"
#include "quest_origin_site.h"
#include "scrollbar.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "tile_size.h"

namespace
{
	DATA_AT(0x00ac1638)
	t_bitmap_group_cache k_quest_log_bitmaps("dialog.quest_log");
}

DATA_AT(0x00ac1620)
static t_external_string const k_text_quest_log("quest_log_title.misc");

static int const k_visible_quests = 3;

VA(0x007eaf50, 0x809)
t_quest_log_window::t_quest_log_window(t_window* parent, t_adventure_frame* frame)
	: t_window(k_invisible, parent), t_adventure_frame_listener(frame)
{
	t_bitmap_layer const* layer;
	t_window*             window; // the parent keeps each of them
	t_button*             button;
	t_text_window*        text_window;
	// Chosen for the match, not proven: the debug build has 4 bytes in its frame here that nothing
	// reads; the name is ours.
	int                   i;

	m_map = frame->get_map();
	m_bitmaps = k_quest_log_bitmaps.get();

	t_screen_rect  rect;
	t_screen_point point(0, 0);

	layer = m_bitmaps->find("background");
	window = new t_bitmap_layer_window(layer, point, this);
	layer = m_bitmaps->find("title_scroll");
	window = new t_bitmap_layer_window(layer, point, this);

	t_screen_rect parent_rect;

	parent_rect = get_parent()->get_client_rect();
	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);

	t_help_block const& help = get_help_block("shared");

	rect = m_bitmaps->find("close_button")->get_rect();
	button = new t_button(g_ok_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_quest_log_window::close_clicked));
	set_help(button, help, "ok");
	button->add_hotkey(t_key_event(k_key_enter));

	rect = m_bitmaps->find("title")->get_rect();
	text_window = new t_text_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0));
	text_window->set_text(k_text_quest_log);
	text_window->set_justification(k_justify_center);

	gather_data();
	create_quests_windows();
	show_quests(0);
}

// The name of the tent comes as a copy that dies at once. The pointer stays good because the copy
// shares its letters with the table of the texts.
VA(0x007eb8f0, 0x397)
void t_quest_log_window::gather_data()
{
	t_player&                                               player = m_map->get_local_player();
	std::vector<t_counted_ptr<t_quest_origin_site> > const& sites = player.get_quest_origin_sites();
	int                                                     i;

	for (i = 0; i < sites.size(); i++)
	{
		t_quest_entry entry;

		entry.text = sites[i]->get_quest_log_entry().c_str();
		entry.position = sites[i]->get_position();
		m_quests.push_back(entry);
	}
	// The keys that the player has: each tent of such a color.
	//
	// Evidence: the debug build has the object as a local, a variable of this loop's own and
	// the assertion; its words are ours.
	for (int number = m_map->get_first_object_id(); number != -1; number = m_map->get_next_object_id(number))
	{
		t_adventure_object* object = &m_map->get_adv_object(number);
		assert(object != 0);

		t_adv_keymaster_tent* tent = dynamic_cast<t_adv_keymaster_tent*>(object);

		if (tent != 0 && player.has_key(tent->get_guard_color()))
		{
			t_quest_entry entry;

			entry.text = tent->get_name().c_str();
			entry.position = tent->get_position();
			m_quests.push_back(entry);
		}
	}
}

VA(0x007ebc90, 0x100f)
void t_quest_log_window::create_quests_windows()
{
	t_screen_rect           rect;
	t_screen_point          background_offset;
	t_screen_point          text_offset;
	t_screen_point          frame_offset;
	t_screen_point          map_offset;
	t_screen_point          point(0, 0);
	t_screen_point          position;
	t_counted_ptr<t_window> window;
	t_bitmap_layer*         marker;
	t_bitmap_layer const*   background;
	t_bitmap_layer const*   layer;
	t_text_window*          text_window;
	int                     i;

	marker = m_bitmaps->find("marker");

	std::string name;

	rect = marker->get_rect();
	marker->offset(-rect.top_left());

	// The first quest is the pattern for the others.
	background = m_bitmaps->find("text_background");
	background_offset = background->get_rect().top_left() - m_bitmaps->find("quest_1")->get_rect().top_left();
	background_offset -= m_bitmaps->find("text_background")->get_rect().top_left();
	text_offset = m_bitmaps->find("quest_text")->get_rect().top_left() - m_bitmaps->find("quest_1")->get_rect().top_left();
	layer = m_bitmaps->find("frame");
	m_frame_window = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);
	m_frame_window->set_visible(false);
	frame_offset = layer->get_rect().top_left() - m_bitmaps->find("quest_1")->get_rect().top_left();
	map_offset = m_bitmaps->find("mini_map")->get_rect().top_left() - m_bitmaps->find("quest_1")->get_rect().top_left();

	i = 0;
	while (i < m_quests.size() && i < k_visible_quests)
	{
		i++;
		name = format_string("quest_%i", i);
		point = m_bitmaps->find(name)->get_rect().top_left();
		position = point + background_offset;
		window = new t_bitmap_layer_window(background, position, this);

		position = point + text_offset;
		rect = m_bitmaps->find("quest_text")->get_rect();
		rect -= m_bitmaps->find("quest_text")->get_rect().top_left();
		rect += position;
		text_window = new t_text_window(get_font(20), rect, this, "", t_pixel_24(0, 0, 0));
		text_window->set_justification(k_justify_center);
		m_text_windows.push_back(text_window);

		t_screen_point map_point = point + map_offset;
		t_screen_point frame_point = point + frame_offset;

		t_button* button = new t_button(map_point, this);

		rect = m_bitmaps->find("mini_map")->get_rect();
		rect -= rect.top_left();

		t_center_map_window* map_window = new t_center_map_window(*m_map, rect, m_frame->get_map_window(), button);

		button->enable(true);
		button->update_size();
		button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_quest_log_window::mini_map_clicked), i - 1));
		m_buttons.push_back(button);
		m_maps.push_back(map_window);

		layer = m_bitmaps->find("frame");
		window = new t_bitmap_layer_window(layer, frame_point - layer->get_rect().top_left(), this);
		window = new t_bitmap_layer_window(marker, t_screen_point(0, 0), map_window);
		m_markers.push_back(window);
	}
	if (m_quests.size() > k_visible_quests)
	{
		int maximum = 0;

		maximum = m_quests.size() - k_visible_quests;
		rect = m_bitmaps->find("scrollbar")->get_rect();
		m_scrollbar = new t_scrollbar(rect.top_left(), rect.height(), this, 0, 0, true);
		m_scrollbar->set_position(0);
		m_scrollbar->set_handler(bound_handler(*this, &t_quest_log_window::scrollbar_move));
		m_scrollbar->set_limits(0, maximum);
	}
	m_first_quest = 0;
}

VA(0x007ecca0, 0x1c1)
void t_quest_log_window::show_quests(int first)
{
	int           i = 0;
	int           quest = first;
	t_screen_rect rect;

	if (m_quests.size() == 0)
		return;

	t_center_map_window* map_window = m_maps[0];

	while (quest < m_quests.size() && i < k_visible_quests)
	{
		m_text_windows[i]->set_text(m_quests[quest].text);
		m_maps[i]->set_view_level(m_quests[quest].position.level);
		rect = map_window->get_tile_rect(m_quests[quest].position);
		m_markers[i]->move(rect.top_left());
		i++;
		quest++;
	}
}

VA(0x007ece70, 0x13)
void t_quest_log_window::scrollbar_move(t_scrollbar* scrollbar, int position)
{
	m_first_quest = position;
	show_quests(position);
}

VA(0x007ece90, 0x58)
void t_quest_log_window::mini_map_clicked(t_button* button, int index)
{
	t_screen_point point = m_map->get_screen_point(m_quests[m_first_quest + index].position);

	t_adventure_map_window* map_window = m_map->get_map_window();

	map_window->center_view(point);
}

void t_quest_log_window::close_clicked(t_button* button)
{
	close();
}

// Evidence: folded with the ordinary functions at 0x00840b10, so this one is no inline function.
void t_quest_log_window::close_dialog()
{
	if (is_open())
		close();
}
