#include "precompiled.h"

#include "creature_info_window.h"

#include "bitmap_layer.h"
#include "creature_rings.h"
#include "creature_stack.h"
#include "creature_traits.h"
#include "font.h"
#include "format_string.h"
#include "hero.h"
#include "portrait_size.h"
#include "standard_fonts.h"

#include <string>

namespace
{
	// The picture of a creature. A click selects the creature.
	class t_portrait_window : public t_window
	{
	public:
		t_portrait_window(t_screen_rect const& rect, t_creature_info_window* window, int slot);

		virtual void left_button_down(t_mouse_event const& event);
		virtual void left_button_up(t_mouse_event const& event);
		virtual void left_double_click(t_mouse_event const& event);
		virtual void mouse_leaving(t_window* old_window, t_window* new_window, t_mouse_event const& event);
		virtual void mouse_move(t_mouse_event const& event);

	protected:
		void select();

		t_creature_info_window* m_window;
		int                     m_slot;
	}; // SIZE(t_portrait_window, 0xcc)
}

DATA_AT(0x00a64810)
static char const* k_ring_names[k_ring_rows][k_ring_columns] = {
	{"top_left",    "top",    "top_right"   },
	{"left",        "middle", "right"       },
	{"bottom_left", "bottom", "bottom_right"}
};

// Which ring stands around the creatures of an army, for each layout.
DATA_AT(0x009850a0)
static t_ring_place const k_layouts[][t_creature_array::k_size] = {
	{{1, 0}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {1, 2}},
	{{0, 0}, {0, 1}, {0, 1}, {0, 1}, {0, 1}, {0, 1}, {0, 2}},
	{{2, 0}, {2, 1}, {2, 1}, {2, 1}, {2, 1}, {2, 1}, {2, 2}},
	{{0, 0}, {2, 0}, {0, 1}, {2, 1}, {0, 1}, {2, 2}, {1, 2}}
};

t_portrait_window::t_portrait_window(t_screen_rect const& rect, t_creature_info_window* window, int slot)
	: t_window(rect, k_transparent, window)
{
	m_window = window;
	m_slot = slot;
}

VA(0x0064e3b0, 0x91)
void t_portrait_window::left_button_down(t_mouse_event const& event)
{
	select();
}

// Evidence: folded with left_button_down.
void t_portrait_window::left_button_up(t_mouse_event const& event)
{
	select();
}

// Nothing of the mouse goes on to the window behind. This one, mouse_move and
// mouse_leaving are folded with other empty functions.
void t_portrait_window::left_double_click(t_mouse_event const& event)
{
}

void t_portrait_window::select()
{
	t_creature_array const* army = m_window->get_army();

	if (army != NULL)
	{
		if ((*army)[m_slot].get_number() == 0)
			return;
		m_window->select_creature(m_slot);
	}
}

void t_portrait_window::mouse_move(t_mouse_event const& event)
{
}

void t_portrait_window::mouse_leaving(t_window* old_window, t_window* new_window, t_mouse_event const& event)
{
}

// Builds the seven portraits of an army, each in a ring picture chosen by layout and slot from the
// three by three set of ring pieces. The slots stand side by side, except in the double layout:
// there they fill columns of two from the top, and the seventh stands alone in a fourth column. The
// window takes its size from what was placed.
VA(0x0064e450, 0xcc8)
t_creature_info_window::t_creature_info_window(t_screen_point const& point, t_creature_array const* army,
                                               t_skill_mastery scouting_level, t_layout layout, t_window* parent)
	: t_window(t_screen_rect(point.x, point.y, point.x, point.y), k_invisible, parent), m_army(army)
{
	m_ring_bitmaps = g_creature_rings.get();
	m_selected_slot = t_creature_array::k_no_slot;
	m_scouting_level = scouting_level;

	t_bitmap_layer const* ring_images[k_ring_rows][k_ring_columns];
	t_bitmap_layer const* highlighted_rings[k_ring_rows][k_ring_columns];
	t_screen_point        portrait_position;
	std::string           ring_name;
	int                   row;
	int                   column;

	for (row = 0; row < k_ring_rows; row++)
	{
		for (column = 0; column < k_ring_columns; column++)
		{
			ring_name = k_ring_names[row][column];
			ring_images[row][column] = m_ring_bitmaps->find(ring_name);
			ring_name += "_highlight";
			highlighted_rings[row][column] = m_ring_bitmaps->find(ring_name);
		}
	}

	t_screen_rect         portrait_rect = m_ring_bitmaps->find("portrait")->get_rect();
	t_screen_point        ring_point;
	t_bitmap_layer const* inset = m_ring_bitmaps->find("inset");
	t_bitmap_layer const* inset_text = m_ring_bitmaps->find("inset_text");
	t_screen_point        inset_origin = inset->get_rect().top_left();
	t_screen_rect         inset_rect = inset_text->get_rect() - inset_origin;
	t_cached_ptr<t_font>  font = get_font(inset_rect.height());
	t_screen_rect         number_rect = m_ring_bitmaps->find("number_text")->get_rect();
	int                   i;

	portrait_position.x = 0;
	portrait_position.y = 0;
	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_window*                   window = NULL;
		t_creature_portrait_window& portrait = m_portraits[i];
		t_bitmap_layer const*       ring;

		row = k_layouts[layout][i].row;
		column = k_layouts[layout][i].column;
		ring = ring_images[row][column];

		ring_point = -ring->get_rect().top_left();
		window = new t_portrait_window(portrait_rect + portrait_position + ring_point, this, i);

		portrait.m_portrait =
			new t_bitmap_layer_cache_window(t_cached_ptr<t_bitmap_layer>(), t_screen_point(0, 0), window, true);
		portrait.m_ring = new t_bitmap_layer_window(ring, portrait_position + ring_point, this);
		portrait.m_highlighted_ring =
			new t_bitmap_layer_window(highlighted_rings[row][column], portrait_position + ring_point, this);
		portrait.m_highlighted_ring->set_visible(false);
		portrait.m_inset_text =
			new t_text_window(font, inset_rect, this, "", t_pixel_24(0, 0, 0));
		portrait.m_inset_text->set_center_horizontal();
		portrait.m_inset_text->set_drop_shadow(true, t_pixel_24(200, 200, 200));
		portrait.m_number_text = new t_text_window(get_font(number_rect.height()), number_rect + portrait_position + ring_point,
		                                           this, "", t_pixel_24(0, 0, 0));
		portrait.m_number_text->set_center_horizontal();
		portrait.m_number_text->set_drop_shadow(true, t_pixel_24(200, 200, 200));
		if (layout != k_layout_double)
			portrait_position.x += ring->get_width();
		else if (row == 0)
			portrait_position.y += ring->get_rect().height();
		else
		{
			portrait_position.x += m_portraits[i - 1].m_ring->get_width();
			portrait_position.y -= ring_images[0][0]->get_rect().height();
		}
	}
	set_size_from_children();
	update();
}

// Dead in retail (never called): nothing makes the frame any more.
int t_creature_info_window::get_frame_height() const
{
	return m_frame->get_height();
}

VA(0x0064f380, 0x3a)
t_creature_stack const* t_creature_info_window::get_selected_army()
{
	if (m_selected_slot >= 0 && (*m_army)[m_selected_slot].get_number() != 0)
		return &(*m_army)[m_selected_slot];
	return NULL;
}

VA(0x0064f3c0, 0x70b)
void t_creature_info_window::update()
{
	std::string name;
	int         i;

	if (m_army == NULL)
	{
		for (i = 0; i < t_creature_array::k_size; i++)
		{
			t_creature_portrait_window& portrait = m_portraits[i];

			portrait.m_portrait->set_bitmap(t_cached_ptr<t_bitmap_layer>(), false);
			portrait.m_portrait->set_help_balloon_text("");
		}
		set_cursor(get_cursor(false));
		select_creature(t_creature_array::k_no_slot);
		return;
	}
	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_screen_point              position; // Dead in retail (never read)
		t_creature_portrait_window& portrait = m_portraits[i];
		t_creature_stack const&     stack = (*m_army)[i];
		t_hero const*               hero = stack.get_hero();
		std::string                 help_text = stack.get_right_click_text();

		portrait.m_portrait->set_bitmap(stack.get_portrait(k_small_portrait_size, false), false);
		position = portrait.m_portrait->get_screen_rect().top_left();
		if (hero != NULL)
		{
			portrait.m_number_text->set_text("");
			name = stack.get_name(false);
			portrait.m_portrait->set_help_balloon_text(name);
			portrait.m_portrait->set_right_click_text(help_text);
		}
		else if (stack.get_number() == 0)
		{
			portrait.m_portrait->set_help_balloon_text("");
			portrait.m_portrait->set_right_click_text(help_text);
			portrait.m_number_text->set_text("");
		}
		else
		{
			if (stack.get_creature() == NULL)
			{
				name = stack.get_name(false);
				portrait.m_inset_text->set_visible(false);
			}
			else if (m_scouting_level >= k_mastery_advanced)
			{
				name = stack.get_name(false);
				portrait.m_number_text->set_text(format_string("%i ", stack.get_number()));
			}
			else
			{
				// The font stays: a number that comes later is written in it too.
				name = stack.get_name(false, 2);
				portrait.m_number_text->set_font(get_font(12));
				portrait.m_number_text->set_text(get_army_size_name(stack.get_number(), k_article_none));
			}
			portrait.m_portrait->set_help_balloon_text(name);
			portrait.m_portrait->set_right_click_text(help_text);
		}
	}
	if (m_selected_slot >= 0)
	{
		if ((*m_army)[m_selected_slot].get_number() == 0)
			select_creature(t_creature_array::k_no_slot);
	}
}

VA(0x0064fad0, 0x2d)
void t_creature_info_window::set_highlight(int slot, bool highlight)
{
	t_creature_portrait_window& portrait = m_portraits[slot];

	portrait.m_ring->set_visible(!highlight);
	portrait.m_highlighted_ring->set_visible(highlight);
}

VA(0x0064fb00, 0xae)
void t_creature_info_window::set_army(t_creature_array const* army)
{
	if (army == m_army)
		return;
	m_army = army;
	select_first();
	update();
}

VA(0x0064fbb0, 0x1c)
void t_creature_info_window::set_scouting_level(t_skill_mastery level)
{
	if (m_scouting_level == level)
		return;
	m_scouting_level = level;
	update();
}

VA(0x0064fbd0, 0x98)
void t_creature_info_window::select_first()
{
	int i;

	if (m_army == NULL)
		return;
	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if ((*m_army)[i].get_number() > 0)
			break;
	}
	if (i == t_creature_array::k_size)
		i = t_creature_array::k_no_slot;
	select_creature(i);
}

VA(0x0064fc70, 0x60)
void t_creature_info_window::select_creature(int slot)
{
	for (int i = 0; i < t_creature_array::k_size; i++)
		set_highlight(i, i == slot);
	m_selected_slot = slot;
	m_select_handler(this, slot);
}
