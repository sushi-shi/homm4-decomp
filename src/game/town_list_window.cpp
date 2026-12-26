#include "precompiled.h"

// Chosen for the match, not proven: the class is named here, in front of the header that uses it.
class t_button;

#include "town_list_window.h"

#include "adventure_map.h"
#include "bitmap_group.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "bitmap_layer_cache.h"
#include "external_string.h"
#include "replace_keywords.h"
#include "town.h"
#include "town_list.h"
#include "town_list_bitmaps.h"

t_bitmap_group_cache g_small_town_list_bitmaps("town.small_list");
DATA_AT(0x00ad01d8)
t_bitmap_layer_cache g_small_town_marker(g_small_town_list_bitmaps, "marker");
t_bitmap_group_cache g_town_list_bitmaps("town.list");
DATA_AT(0x00ad01c0)
t_bitmap_layer_cache g_town_marker(g_town_list_bitmaps, "marker");

namespace
{
	DATA_AT(0x00ad01a8)
	t_external_string k_micro_map_help("location.town");
}

VA(0x008a3970, 0x836)
t_town_list_window::t_town_list_window(t_screen_rect const& rect, t_window* parent, bool is_small)
	: t_window(rect, k_invisible, parent)
{
	if (is_small)
	{
		m_bitmaps = g_small_town_list_bitmaps.get();
		m_marker = g_small_town_marker.get();
	}
	else
	{
		m_bitmaps = g_town_list_bitmaps.get();
		m_marker = g_town_marker.get();
	}
	m_map = 0;
	m_towns = 0;
	m_scrollbar = 0;
	m_first_visible = 0;
	m_selected = -1;
	m_team = -1;

	t_bitmap_layer const* frame = m_bitmaps->find("frame");
	int                   distance = frame->get_height();
	t_bitmap_layer const* highlight = m_bitmaps->find("highlighted");
	t_bitmap_layer const* built = m_bitmaps->find("built");
	t_screen_point        town_point = m_bitmaps->find("town")->get_rect().top_left();
	t_screen_rect         map_rect(m_bitmaps->find("map")->get_rect());
	t_screen_point        map_point = map_rect.top_left();
	int                   height = rect.height();
	t_screen_point        point(0, 0);
	int                   index = 0;

	m_map_size = map_rect.size();
	while (point.y + distance <= height)
	{
		t_item item;

		item.town = 0;
		item.button = new t_button(point + town_point, this);
		item.picture = new t_buffer_window(t_screen_point(0, 0), item.button);
		item.map = new t_micro_map_window(point + map_point, this);
		item.button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_town_list_window::select), index));
		item.button->set_double_click_handler(add_2nd_argument(bound_handler(*this, &t_town_list_window::double_click), index));
		item.frame = new t_bitmap_layer_window(frame, point, this);
		item.highlight = new t_bitmap_layer_window(highlight, point, this);
		item.highlight->set_visible(false);
		if (built)
		{
			item.built = new t_bitmap_layer_window(built, point, this);
			item.built->set_visible(false);
		}
		m_items.push_back(item);
		point.y += distance + 2;
		index++;
	}
}

VA(0x008a4240, 0x234)
t_town_list_window::~t_town_list_window()
{
	if (m_towns != 0)
		m_towns->detach(this);
}

VA(0x008a4480, 0x5f)
void t_town_list_window::attach(t_scrollbar* scrollbar)
{
	m_scrollbar = scrollbar;
	if (scrollbar == 0)
		return;
	scrollbar->set_handler(bound_handler(*this, &t_town_list_window::scroll_list));
	set_scrollbar();
}

VA(0x008a44e0, 0x22)
void t_town_list_window::detach()
{
	m_towns = 0;
}

VA(0x008a4510, 0x1a5)
void t_town_list_window::inserted(int index)
{
	if (index < m_first_visible)
		m_first_visible++;
	if (index < m_selected)
		m_selected++;
	m_images.insert(m_images.begin() + index, t_adv_object_list_image(t_adv_object_list_image::k_mode_small));
	set_scrollbar();
}

VA(0x008a46c0, 0x11a)
void t_town_list_window::removed(int index)
{
	if (index <= m_first_visible && m_first_visible > 0)
		m_first_visible--;
	if (index == m_selected)
		m_selected = -1;
	if (index <= m_selected && m_selected >= 0)
		m_selected--;
	m_images.erase(m_images.begin() + index);
	set_scrollbar();
}

VA(0x008a47e0, 0x245)
void t_town_list_window::set_town_list(t_town_list* towns, int team)
{
	if (towns == m_towns)
		return;
	if (m_towns != 0)
		m_towns->detach(this);
	towns->attach(this);
	m_towns = towns;
	m_team = team;
	m_images.clear();
	m_images.resize(towns->size(), t_adv_object_list_image(t_adv_object_list_image::k_mode_small));
	m_first_visible = 0;
	m_selected = -1;
	set_scrollbar();
	update();
}

VA(0x008a4a30, 0x18b)
void t_town_list_window::select_town(t_town* town)
{
	if (m_towns == 0 || m_towns->empty())
		return;
	if (m_selected >= 0 && (*m_towns)[m_selected].get() == town)
		return;

	int i = m_towns->size();

	while (i-- != 0)
	{
		if ((*m_towns)[i].get() == town)
			break;
	}
	if (i >= 0)
	{
		if (i < m_first_visible)
		{
			m_first_visible = i;
			update();
			set_scrollbar();
		}
		if (i >= m_first_visible + m_items.size())
		{
			m_first_visible = i - m_items.size() + 1;
			update();
			set_scrollbar();
		}
	}
	set_highlight(i);
}

VA(0x008a4bc0, 0xd)
void t_town_list_window::set_map(t_adventure_map const& map)
{
	m_map = &map;
}

VA(0x008a4bd0, 0x497)
void t_town_list_window::update()
{
	int count = 0;
	int i = 0;
	// Chosen for the match, not proven: the debug build has a call of operator[] and 8 bytes here
	// that nothing reads; the names are ours.
	t_item& first_item = m_items[i];
	int     index = 0;

	if (m_towns != 0)
		count = m_towns->size() - m_first_visible;
	if (count > m_items.size())
		count = m_items.size();
	for (i = 0; i < count; i++)
	{
		t_town*                  town = (*m_towns)[i + m_first_visible];
		t_item&                  item = m_items[i];
		t_adv_object_list_image& image = m_images[i + m_first_visible];
		t_level_map_point_2d     position = town->get_position(); // Dead in retail (never used)

		image.set_town(town);
		item.picture->set_bitmap(image.get_bitmap());
		item.map->set_renderer(&image.get_map_renderer(*m_map, m_team, m_map_size, m_marker));
		item.button->set_released_image(item.picture);
		item.button->set_visible(true);
		item.button->set_help_balloon_text(town->get_name());
		item.map->set_help_balloon_text(replace_keywords(k_micro_map_help, "%town_name", town->get_name()));
		item.map->set_visible(true);
		if (item.built)
		{
			if (town->has_built())
				item.built->set_visible(true);
			else
				item.built->set_visible(false);
		}
	}
	while (i < m_items.size())
	{
		t_item& item = m_items[i];

		item.town = 0;
		item.button->set_visible(false);
		item.picture->set_visible(false);
		item.map->set_renderer(0);
		item.map->set_visible(false);
		item.built->set_visible(false);
		i++;
	}
	set_highlight(m_selected);
}

VA(0x008a5070, 0x4d)
void t_town_list_window::double_click(t_button* button, int index)
{
	if (m_towns == 0)
		return;
	if (index + m_first_visible >= m_towns->size())
		return;
	m_double_click_handler((*m_towns)[index + m_first_visible]);
}

VA(0x008a50c0, 0xd3)
void t_town_list_window::select(t_button* button, int index)
{
	if (m_towns == 0)
		return;
	if (index + m_first_visible >= m_towns->size())
		return;
	set_highlight(index + m_first_visible);
	m_select_handler((*m_towns)[m_selected]);
}

VA(0x008a51a0, 0xad)
void t_town_list_window::set_scrollbar()
{
	int maximum;

	if (m_scrollbar == 0)
		return;
	if (m_towns == 0)
		maximum = 0;
	else
	{
		maximum = m_towns->size() - m_items.size();
		if (maximum < 0)
			maximum = 0;
	}
	m_scrollbar->set_limits(0, maximum);
	m_scrollbar->set_position(m_first_visible);
	m_scrollbar->set_visible(is_visible() && maximum > 0);
}

void t_town_list_window::set_highlight(int selected)
{
	int i;

	m_selected = selected;
	selected = m_selected - m_first_visible;
	for (i = 0; i < m_items.size(); i++)
	{
		t_item& item = m_items[i];

		item.frame->set_visible(i != selected);
		item.highlight->set_visible(i == selected);
	}
}

VA(0x008a5250, 0x1c)
void t_town_list_window::scroll_list(t_scrollbar* scrollbar, int position)
{
	if (m_first_visible == position)
		return;
	m_first_visible = position;
	update();
}

// Retail bug: Page Up and Page Down move only the frame in the list. The town itself is not chosen,
// for nothing calls the handler, as move_selection_and_select() does.
VA(0x008a5270, 0xe1)
bool t_town_list_window::key_down(t_key_event event)
{
	if (event.check_key_event(k_key_page_up))
	{
		if (m_towns->size() > 0)
			move_selection(-1, false);
		return true;
	}
	if (event.check_key_event(k_key_page_down))
	{
		if (m_towns->size() > 0)
			move_selection(1, false);
		return true;
	}
	return t_window::key_down(event);
}

VA(0x008a5360, 0xe8)
void t_town_list_window::move_selection_and_select(int distance, bool wrap)
{
	move_selection(distance, wrap);
	select(0, m_selected - m_first_visible);
}

VA(0x008a5450, 0xb9)
t_town* t_town_list_window::move_selection(int distance, bool wrap)
{
	if (!m_towns || m_towns->empty())
		return 0;

	int index = m_selected + distance;

	if (index < 0)
	{
		if (wrap)
			index = m_towns->size() - 1;
		else
			index = 0;
	}
	if (index >= m_towns->size())
	{
		if (wrap)
			index = 0;
		else
			index = m_towns->size() - 1;
	}

	t_town* town = (*m_towns)[index];

	select_town(town);
	return (*m_towns)[m_selected];
}

VA(0x008a5510, 0x7f)
void t_town_list_window::on_visibility_change()
{
	t_window::on_visibility_change();
	if (m_scrollbar != 0)
		m_scrollbar->set_visible(is_visible() && m_towns != 0 && m_towns->size() > m_items.size());
}
