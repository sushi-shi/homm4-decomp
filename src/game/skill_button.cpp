#include "precompiled.h"

#include "skill_button.h"

#include "bitmap_layer_window.h"
#include "button.h"
#include "screen_rect.h"
#include "skill_icon.h"

#include "va.h"

DATA(0x00ac3d38)
t_bitmap_group_cache const k_skill_frames("button.skill_frame");

VA(0x0084d7a0, 0x3f5)
void create_skill_button(t_button* button, t_skill const& skill, t_cached_ptr<t_bitmap_group> const& frames, bool is_empty)
{
	t_cached_ptr<t_bitmap_group> icons; // Dead in retail (never used)
	t_screen_rect                rect;
	t_screen_rect                icon_rect;
	t_bitmap_layer const*        frame;
	t_window*                    window;
	t_skill_icon*                icon; // the parent keeps each of them
	t_bitmap_layer_window*       image; // the parent keeps each of them

	icon_rect = frames->find("icon")->get_rect();
	rect = t_screen_rect(0, 0, 0, 0);

	frame = frames->find("released");
	window = new t_window(rect, t_window::k_invisible, button);
	if (!is_empty)
		icon = new t_skill_icon(skill, icon_rect, window);
	image = new t_bitmap_layer_window(frame, t_screen_point(0, 0), window);
	window->set_size_from_children();
	button->set_released_image(window);

	frame = frames->find("pressed");
	window = new t_window(rect, t_window::k_invisible, button);
	if (!is_empty)
		icon = new t_skill_icon(skill, icon_rect, window);
	image = new t_bitmap_layer_window(frame, t_screen_point(0, 0), window);
	window->set_size_from_children();
	button->set_pressed_image(window);
}

// Retail bug: the image for a highlighted button takes the place of the one for a pressed button.
// So the choice in the window of a treasure chest shines like a button under the mouse, and a
// button under the mouse does not change.
VA(0x0084dba0, 0x5ef)
void create_frame_button(t_button* button, t_cached_ptr<t_bitmap_group> const& frames,
                         t_cached_ptr<t_bitmap_group> const& icons, std::string const& name)
{
	t_screen_rect          rect;
	t_screen_rect          icon_rect;
	t_screen_point         origin;
	t_bitmap_layer const*  layer;
	t_window*              window;
	t_bitmap_layer_window* image; // the parent keeps each of them

	icon_rect = frames->find("icon")->get_rect();
	rect = t_screen_rect(0, 0, 0, 0);

	window = new t_window(rect, t_window::k_invisible, button);
	layer = icons->find(name + "_released");
	origin = -layer->get_rect().top_left();
	image = new t_bitmap_layer_window(layer, icon_rect.top_left() + origin, window);
	layer = frames->find("released");
	image = new t_bitmap_layer_window(layer, t_screen_point(0, 0), window);
	window->set_size_from_children();
	button->set_released_image(window);

	window = new t_window(rect, t_window::k_invisible, button);
	layer = icons->find(name + "_pressed");
	origin = -layer->get_rect().top_left();
	image = new t_bitmap_layer_window(layer, icon_rect.top_left() + origin, window);
	layer = frames->find("pressed");
	image = new t_bitmap_layer_window(layer, t_screen_point(0, 0), window);
	window->set_size_from_children();
	button->set_pressed_image(window);

	window = new t_window(rect, t_window::k_invisible, button);
	layer = icons->find(name + "_highlighted");
	origin = -layer->get_rect().top_left();
	image = new t_bitmap_layer_window(layer, icon_rect.top_left() + origin, window);
	layer = frames->find("highlighted");
	image = new t_bitmap_layer_window(layer, t_screen_point(0, 0), window);
	window->set_size_from_children();
	button->set_pressed_image(window);
}

VA(0x0084e190, 0x215)
void create_framed_skill(t_skill const& skill, t_screen_point const& point, t_cached_ptr<t_bitmap_group> const& frames,
                         t_window* parent)
{
	t_screen_rect          icon_rect;
	t_bitmap_layer const*  frame;
	t_skill_icon*          icon; // the parent keeps it
	t_bitmap_layer_window* image; // the parent keeps it

	icon_rect = frames->find("icon")->get_rect();
	frame = frames->find("released");
	icon = new t_skill_icon(skill, icon_rect + point - icon_rect.top_left(), parent);
	image = new t_bitmap_layer_window(frame, point - icon_rect.top_left(), parent);
}
