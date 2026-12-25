#include "precompiled.h"

#include "create_creature_button.h"

#include "bitmap_group.h"
#include "bitmap_layer_cache_window.h"
#include "button.h"
#include "font.h"
#include "screen_rect.h"
#include "standard_fonts.h"
#include "text_window.h"

#include "va.h"

VA(0x0063c620, 0x910)
void create_creature_button(t_button* button, t_bitmap_group* ring, t_cached_ptr<t_bitmap_layer> portrait,
                            std::string const& text, bool released_only,
                            std::list<t_counted_ptr<t_bitmap_layer_cache_window> >* portrait_windows)
{
	t_screen_rect                rect;
	t_screen_point               origin;
	t_screen_point               point;
	t_bitmap_layer const*        layer;
	t_window*                    window;
	t_bitmap_layer_cache_window* portrait_window;
	t_bitmap_layer_window*       ring_window; // the parent keeps each of them

	layer = ring->find("ring_released");
	origin = layer->get_rect().top_left();
	point = ring->find("hero_icon")->get_rect().top_left() - origin;
	rect = t_screen_rect(0, 0, 0, 0);

	window = new t_window(rect, t_window::k_invisible, button);
	portrait_window = new t_bitmap_layer_cache_window(portrait, point, window, false);
	ring_window = new t_bitmap_layer_window(layer, -origin, window, true);
	window->set_size_from_children();
	button->set_released_image(window);
	if (portrait_windows != 0)
		portrait_windows->push_back(portrait_window);

	if (!released_only)
	{
		layer = ring->find("ring_pressed");
		window = new t_window(rect, t_window::k_invisible, button);
		portrait_window = new t_bitmap_layer_cache_window(portrait, point, window, false);
		ring_window = new t_bitmap_layer_window(layer, -origin, window, true);
		window->set_size_from_children();
		button->set_pressed_image(window);
		if (portrait_windows != 0)
			portrait_windows->push_back(portrait_window);

		layer = ring->find("ring_disabled");
		window = new t_window(rect, t_window::k_invisible, button);
		portrait_window = new t_bitmap_layer_cache_window(portrait, point, window, false);
		ring_window = new t_bitmap_layer_window(layer, -origin, window, true);
		window->set_size_from_children();
		button->set_disabled_image(window);
		if (portrait_windows != 0)
			portrait_windows->push_back(portrait_window);
	}

	if (text.empty())
		return;

	layer = ring->find("inset");
	ring_window = new t_bitmap_layer_window(layer, -origin, button, true);
	rect = ring->find("inset_text")->get_rect() - origin;

	t_text_window* text_window =
	    new t_text_window(get_font(rect.height()), rect, button, text, t_pixel_24(0, 0, 0), false, false);

	text_window->set_center_horizontal(true);
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
}
