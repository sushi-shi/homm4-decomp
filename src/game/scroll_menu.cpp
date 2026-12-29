#include "precompiled.h"

#include "scroll_menu.h"

#include <assert.h>
#include <string.h>

#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "blend_window.h"
#include "button.h"
#include "font.h"
#include "idle_processor.h"
#include "mouse_event.h"
#include "standard_fonts.h"
#include "text_window.h"

DATA_AT(0x00ac3b28)
static t_bitmap_group_cache const k_scroll_menu_bitmaps("scroll_menu");

int const k_animation_step = 40; // the height that each frame of the animation adds

namespace
{
	class t_animator : public t_idle_processor
	{
	public:
		t_animator(t_scroll_menu* menu);

		virtual void on_idle();

	protected:
		t_scroll_menu* m_menu;
	}; // SIZE(t_animator, 0x20)
}

t_animator::t_animator(t_scroll_menu* menu)
	: t_idle_processor(0, k_minimum_idle_delay), m_menu(menu)
{
}

VA(0x008380f0, 0x8)
void t_animator::on_idle()
{
	m_menu->animate();
}

VA(0x00838100, 0x39e)
t_scroll_menu::t_scroll_menu(t_window* parent)
	: t_window(k_invisible, parent), m_position(0, 0)
{
	m_animator = NULL;
	m_is_passing_event = false;
	m_bitmaps = k_scroll_menu_bitmaps.get();
	m_text_rect = m_bitmaps->find("text_size")->get_rect();
	m_background = m_bitmaps->find("background");
	m_item_window = new t_window(t_screen_rect(0, 0, 0, 0), k_invisible, this);
	m_top_bar = new t_bitmap_layer_window(m_bitmaps->find("top_bar"), t_screen_point(0, 0), this);
	m_position.x = m_text_rect.left;
	for (int i = 0; i < m_bitmaps->size(); i++)
	{
		if (strnicmp((*m_bitmaps)[i].get_name().c_str(), "frame", 5) == 0)
			m_frames.push_back(&(*m_bitmaps)[i]);
	}
}

VA(0x008384c0, 0x168)
t_scroll_menu::~t_scroll_menu()
{
	if (m_animator != NULL)
		delete m_animator;
}

VA(0x00838630, 0x50f)
void t_scroll_menu::add_item(std::string const& text, t_handler handler, std::string const& help_text)
{
	t_button*            button = new t_button(m_position, m_item_window);
	t_cached_ptr<t_font> font = get_font(20);
	int                  height = font->get_wrapped_height(text.c_str(), m_text_rect.width());
	t_screen_rect        rect(0, 0, m_text_rect.width(), height + 12);
	t_screen_rect        text_rect(0, 0, rect.right, rect.height());
	t_text_window*       text_window
		= new t_text_window(font, text_rect, button, text.c_str(), t_pixel_24(0, 0, 0));

	text_window->set_center_vertical();
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	t_blend_window* highlighted_window = new t_blend_window(t_pixel_24(0, 0, 200), k_selection_opacity, rect, button);
	t_text_window*  highlighted_text_window
		= new t_text_window(font, text_rect, highlighted_window, text.c_str(), t_pixel_24(255, 255, 255));

	highlighted_text_window->set_center_vertical();
	button->set_released_image(text_window);
	button->set_highlighted_image(highlighted_window);
	m_position.y += rect.height();
	button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_scroll_menu::button_click), handler));
	button->set_help_balloon_text(help_text);
}

VA(0x00838b40, 0x9d)
void t_scroll_menu::button_click(t_button* button, t_handler handler)
{
	t_counted_ptr<t_scroll_menu> self = this;

	close();
	m_is_passing_event = false;
	handler();
}

VA(0x00838be0, 0x153)
void t_scroll_menu::animate()
{
	if (!is_open())
		return;

	t_screen_rect rect = m_item_window->get_screen_rect();

	if (rect.height() >= m_height)
		return;
	rect.bottom += k_animation_step;
	if (rect.height() > m_height)
		rect.bottom = rect.top + m_height;
	rect = to_client(rect);
	m_item_window->move(rect);
	m_frame++;
	assert(m_frame < m_frames.size());
	m_roll->set_bitmap(m_frames[m_frame], false);

	t_screen_rect roll_rect = m_frames[m_frame]->get_rect();

	roll_rect += t_screen_point(0, rect.bottom - m_background->get_rect().bottom);
	m_roll->move(roll_rect);
}

VA(0x00838d40, 0x17d)
void t_scroll_menu::left_button_down(t_mouse_event const& event)
{
	if (m_is_passing_event)
		return;

	t_screen_point point = m_item_window->to_client(event.screen_point);

	if (!m_item_window->is_contained(point))
	{
		release_mouse();
		close();

		t_mouse_event           new_event = event;
		t_counted_ptr<t_window> window = get_mouse_window(event.screen_point);

		if (window != NULL)
		{
			new_event.point = window->to_client(event.screen_point);
			window->left_button_down(new_event);
		}
	}
	else
	{
		t_window* item = m_item_window->get_child(point, false);

		if (item != NULL)
		{
			t_mouse_event new_event = event;

			m_is_passing_event = true;
			new_event.point = item->to_client(event.screen_point);
			item->left_button_down(new_event);
			m_is_passing_event = false;
		}
	}
}

VA(0x00838ec0, 0x97)
void t_scroll_menu::left_button_up(t_mouse_event const& event)
{
	if (m_is_passing_event)
		return;

	t_screen_point point = get_modal_window()->to_client(event.screen_point);
	t_window*      item = get_modal_window()->get_child(point, false);

	if (item != NULL)
	{
		t_mouse_event new_event = event;

		m_is_passing_event = true;
		new_event.point = item->to_client(event.screen_point);
		item->left_button_up(new_event);
		m_is_passing_event = false;
	}
}

// Retail bug: an item gets the event with the point in the menu. The point in the item
// is computed for nothing.
VA(0x00838f60, 0x16d)
void t_scroll_menu::mouse_move(t_mouse_event const& event)
{
	if (m_is_passing_event)
		return;
	m_is_passing_event = true;

	t_screen_point          point = get_modal_window()->to_client(event.screen_point);
	t_counted_ptr<t_window> item = get_modal_window()->get_child(point, false);

	if (item != m_mouse_item && m_mouse_item != NULL)
	{
		t_mouse_event new_event = event;

		new_event.point = m_mouse_item->to_client(event.screen_point);
		m_mouse_item->mouse_leaving(m_mouse_item, item, new_event);
	}
	m_mouse_item = item;
	if (item != NULL)
	{
		t_mouse_event new_event = event;

		new_event.point = item->to_client(event.screen_point);
		item->mouse_move(event);
	}
	m_is_passing_event = false;
}

VA(0x008390d0, 0x7c3)
void t_scroll_menu::open(t_screen_point point)
{
	t_screen_point         position;
	t_bitmap_layer_window* layer_window; // the parent keeps each of them
	t_bitmap_layer const*  layer = m_bitmaps->find("parchment");

	position.x = 0;
	position.y = m_position.y - layer->get_rect().top;
	layer_window = new t_bitmap_layer_window(layer, position, m_item_window);
	layer = m_bitmaps->find("bottom_border");
	position.y = m_position.y - layer->get_rect().top;
	layer_window = new t_bitmap_layer_window(layer, position, m_item_window);
	m_height = m_position.y + m_bitmaps->find("bottom_border_size")->get_rect().height();

	// Each further picture of the roll adds 40, so a high menu is partly open from the start: with
	// 10 pictures one of 400 begins at 40, and one of 500 at 140.
	int height = m_height - m_frames.size() * k_animation_step + k_animation_step;

	if (height < 0)
		height = 0;

	int steps = (m_height - height + k_animation_step - 1) / k_animation_step;

	m_frame = m_frames.size() - steps - 1;
	assert(m_frame >= 0);

	t_bitmap_layer const* left = m_bitmaps->find("left");
	t_bitmap_layer const* right = m_bitmaps->find("right");
	int                   width = right->get_rect().right;
	t_screen_rect         window_rect(0, 0, width, m_position.y);
	t_window*             window = new t_window(window_rect, k_invisible, m_item_window);
	t_screen_rect         rect = m_background->get_rect();
	t_screen_point        offset(0, -rect.top);

	position.x = 0;
	position.y = 0;
	window->move_to_back();
	while (position.y < m_height)
	{
		layer_window = new t_bitmap_layer_window(left, position + offset, window);
		layer_window = new t_bitmap_layer_window(right, position + offset, window);
		layer_window = new t_bitmap_layer_window(m_background, position + offset, window);
		position.y += rect.height();
	}
	rect.left = 0;
	rect.right = width;
	rect.bottom = rect.top + height;
	m_item_window->move(rect);
	m_roll = new t_bitmap_layer_window(m_frames[m_frame], t_screen_point(0, 0), this, false);

	t_screen_rect roll_rect = m_frames[m_frame]->get_rect();

	roll_rect += t_screen_point(0, rect.bottom - m_background->get_rect().bottom);
	m_roll->move(roll_rect);

	t_screen_rect extent = m_top_bar->get_screen_rect();

	extent = get_extent(extent, rect);
	position.x = 0;
	position.y = rect.top + m_height - m_background->get_rect().bottom;
	extent = get_extent(extent, m_frames.back()->get_rect() + position);
	extent -= extent.top_left();
	extent -= t_screen_point(m_top_bar->get_width(), 0);
	extent += point;
	init(extent);
	fit_to_parent_rect();
	capture_mouse();
	m_animator = new t_animator(this);
}
