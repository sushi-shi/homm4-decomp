#include "precompiled.h"

#include "button.h"

#include "adventure_sounds.h"
#include "bitmap_group.h"
#include "bitmap_layer_window.h"
#include "button_bitmaps.h"
#include "font.h"
#include "main_window.h"
#include "mouse_event.h"
#include "override_input_handler.h"
#include "sound.h"
#include "sound_configurations.h"
#include "standard_fonts.h"
#include "text_window.h"

t_button::t_button(t_cached_ptr<t_button_bitmaps> const& bitmaps, t_screen_point point, t_window* parent, std::string const& text)
	: t_window(k_opaque, parent), m_bitmaps(bitmaps)
{
	m_pressed = false;
	m_disabled = false;
	m_highlighted = false;
	m_current_image = NULL;
	if (bitmaps != NULL)
	{
		if (bitmaps->get_up_bitmap() != NULL)
			m_released_image = new t_bitmap_layer_window(bitmaps->get_up_bitmap(), t_screen_point(0, 0), this);
		m_released_rect = bitmaps->get_up_rect();
		if (bitmaps->get_down_bitmap() != NULL)
			m_pressed_image = new t_bitmap_layer_window(bitmaps->get_down_bitmap(), t_screen_point(0, 0), this);
		m_pressed_rect = bitmaps->get_down_rect();
		if (bitmaps->get_highlighted_bitmap() != NULL)
			m_highlighted_image = new t_bitmap_layer_window(bitmaps->get_highlighted_bitmap(), t_screen_point(0, 0), this);
		m_highlighted_rect = bitmaps->get_highlighted_rect();
		if (bitmaps->get_highlighted_pressed_bitmap() != NULL)
			m_highlighted_pressed_image
				= new t_bitmap_layer_window(bitmaps->get_highlighted_pressed_bitmap(), t_screen_point(0, 0), this);
		m_highlighted_pressed_rect = bitmaps->get_highlighted_pressed_rect();
		if (bitmaps->get_disabled_bitmap() != NULL)
			m_disabled_image = new t_bitmap_layer_window(bitmaps->get_disabled_bitmap(), t_screen_point(0, 0), this);
		m_disabled_rect = bitmaps->get_disabled_rect();
	}

	t_screen_rect rect = compute_size();

	update_transparency();
	rect.left = 0;
	rect.top = 0;
	init(rect + point);
	if (!text.empty())
	{
		t_cached_ptr<t_font> font = get_font(rect.height());
		add_text(text, font, t_pixel_24(0, 0, 0), t_pixel_24(0, 0, 0), t_pixel_24(100, 100, 100), true,
           t_pixel_24(200, 200, 200));
	}
	set_image();
}

t_button::t_button(t_screen_point point, t_window* parent)
	: t_window(k_opaque, parent)
{
	m_pressed = false;
	m_disabled = false;
	m_highlighted = false;
	m_current_image = NULL;
	init(t_screen_rect(point.x, point.y, point.x, point.y));
}

bool t_button::is_contained(t_screen_point point) const
{
	if (!is_point_in_rect(point, get_client_rect()))
		return false;
	if (m_transparency == k_opaque)
		return true;
	if (m_current_image == NULL)
		return false;

	t_window_list::const_reverse_iterator child;
	t_screen_point                        screen_point = to_screen(point);

	for (child = get_children_rbegin(); child != get_children_rend(); child++)
	{
		if ((*child)->is_contained((*child)->to_client(screen_point)))
			return true;
	}
	return false;
}

// Prefers a visible child to a hidden one.
t_window* t_button::get_child(t_screen_point point, bool even_if_hidden)
{
	if (!is_visible() && !even_if_hidden)
		return NULL;
	if (!is_contained(point))
		return NULL;

	t_window_list::const_reverse_iterator child;
	t_screen_point                        screen_point = to_screen(point);
	t_window*                             window;

	for (child = get_children_rbegin(); child != get_children_rend(); child++)
	{
		window = (*child)->get_child((*child)->to_client(screen_point), false);
		if (window != NULL)
			return window;
	}
	for (child = get_children_rbegin(); child != get_children_rend(); child++)
	{
		window = (*child)->get_child((*child)->to_client(screen_point), true);
		if (window != NULL)
			return window;
	}
	if (m_transparency == k_invisible)
		return NULL;
	return this;
}

// Retail bug: a button that is hidden still hears its key, unless a window around it is hidden,
// too. See t_adventure_frame::end_turn_click().
bool t_button::key_down(t_key_event event)
{
#if HOMM4_FIX_BUGS
	// A hidden button leaves the key to the others. Where two buttons share a key and one of
	// them shows at a time, the one in sight gets it.
	if (!is_visible())
		return false;
#endif
	if (m_pressed || m_disabled)
		return false;
	if (check_hotkeys(m_hotkeys, event))
	{
		m_pressed = false;
		set_image();
		get_dialog_sound(k_dialog_sound_button)->play(get_sound_volume());
		m_click_handler(this);
		return true;
	}
	return t_window::key_down(event);
}

// Retail bug: calls key_down where key_press is meant. The children of a button are images and
// texts, and none of them listens to either.
bool t_button::key_press(char character)
{
	return t_window::key_down(character);
}

void t_button::left_button_down(t_mouse_event const& event)
{
	if (m_pressed || m_disabled)
		return;
	m_pressed = true;
	set_image();
	get_dialog_sound(k_dialog_sound_button)->play(get_sound_volume());
	m_down_click_handler(this);
}

void t_button::left_button_up(t_mouse_event const& event)
{
	if (!m_pressed)
		return;
	m_pressed = false;
	set_image();
	if (!m_disabled)
		m_click_handler(this);
}

void t_button::right_button_up(t_mouse_event const& event)
{
	if (m_right_click_handler.get() == NULL)
		t_window::right_button_up(event);
	else
		m_right_click_handler(this);
}

void t_button::left_double_click(t_mouse_event const& event)
{
	left_button_down(event);
	m_double_click_handler(this);
}

void t_button::mouse_leaving(t_window* old_window, t_window* new_window, t_mouse_event const& event)
{
	if (is_child(new_window))
		return;
	if (m_pressed || m_highlighted)
	{
		m_pressed = false;
		m_highlighted = false;
		set_image();
		m_leaving_handler(this);
	}
}

void t_button::mouse_move(t_mouse_event const& event)
{
	if (m_disabled || m_highlighted)
		return;
	if (event.screen_point != get_mouse_screen_position())
		return;
	if (get_drag_object() != NULL)
		return;
	m_highlighted = true;
	set_image();
}

t_screen_rect t_button::compute_size()
{
	t_window_list::iterator child = get_children_begin();
	t_screen_rect           rect(0, 0, 0, 0);

	if (child == get_children_end())
		return rect;
	rect = (*child)->get_screen_rect();
	child++;
	while (child != get_children_end())
	{
		rect = get_extent((*child)->get_screen_rect(), rect);
		child++;
	}
	return rect;
}

// The button is opaque if all its images are, and lie in the same place.
void t_button::update_transparency()
{
	t_window_list::iterator child = get_children_begin();

	if (child == get_children_end())
		return;

	t_screen_rect rect = (*child)->get_screen_rect();

	m_transparency = k_opaque;
	while (child != get_children_end())
	{
		if ((*child)->get_screen_rect() != rect || (*child)->get_transparency() != k_opaque)
		{
			m_transparency = k_invisible;
			break;
		}
		child++;
	}
}

void t_button::update_size()
{
	if (!is_open())
		return;

	t_screen_rect rect = compute_size();

	update_transparency();
	rect = get_parent()->to_client(rect);
	move(rect, false);
}

void t_button::set_image()
{
	t_window* old_image = m_current_image;

	m_current_image = NULL;
	if (m_disabled && m_disabled_image != NULL)
		m_current_image = m_disabled_image;
	else if (m_pressed && m_highlighted && m_highlighted_pressed_image != NULL)
		m_current_image = m_highlighted_pressed_image;
	else if (m_pressed && m_pressed_image != NULL)
		m_current_image = m_pressed_image;
	else if (m_highlighted && m_highlighted_image != NULL)
		m_current_image = m_highlighted_image;
	else
		m_current_image = m_released_image;
	if (old_image != m_current_image)
		invalidate();
	if (m_disabled_image != NULL)
		m_disabled_image->set_visible(m_disabled_image == m_current_image);
	if (m_pressed_image != NULL)
		m_pressed_image->set_visible(m_pressed_image == m_current_image);
	if (m_highlighted_image != NULL)
		m_highlighted_image->set_visible(m_highlighted_image == m_current_image);
	if (m_highlighted_pressed_image != NULL)
		m_highlighted_pressed_image->set_visible(m_highlighted_pressed_image == m_current_image);
	if (m_released_image != NULL)
		m_released_image->set_visible(m_released_image == m_current_image);
}

void t_button::set_highlighted(bool highlighted)
{
	if (highlighted == m_highlighted)
		return;
	m_highlighted = highlighted;
	set_image();
}

void t_button::set_pressed(bool pressed)
{
	if (pressed == m_pressed)
		return;
	m_pressed = pressed;
	set_image();
}

// Writes the text, centered, on every picture that the button has: on the disabled one in its
// own color, on the two highlighted ones in the highlighted color, on the released and the
// pressed one in the plain color. A picture whose bitmaps give a rectangle for the text gets
// it there in a font as high as the rectangle. A picture without one takes over the rectangle
// and the font of the picture before it, and the first starts with the whole released picture
// and the font of the caller, which is changed along the way.
void t_button::add_text(std::string const& text, t_cached_ptr<t_font>& font, t_pixel_24 const& color,
                        t_pixel_24 const& highlighted_color, t_pixel_24 const& disabled_color, bool has_drop_shadow,
                        t_pixel_24 const& drop_shadow_color)
{
	t_screen_rect rect;

	assert(m_released_image != NULL);
	rect = m_released_image->get_screen_rect();
	if (m_disabled_image != NULL)
	{
		if (m_disabled_rect.width() > 0)
		{
			rect = m_disabled_image->to_screen(m_disabled_rect);
			font = get_font(rect.height());
		}
		m_disabled_text = new t_text_window(font, m_disabled_image->to_client(rect), m_disabled_image, text.c_str(), disabled_color);
		m_disabled_text->set_drop_shadow(has_drop_shadow, drop_shadow_color);
		m_disabled_text->set_center_vertical();
		m_disabled_text->set_center_horizontal();
	}
	if (m_released_image != NULL)
	{
		if (m_released_rect.width() > 0)
		{
			rect = m_released_image->to_screen(m_released_rect);
			font = get_font(rect.height());
		}
		m_released_text
			= new t_text_window(font, m_released_image->to_client(rect), m_released_image, text.c_str(), color);
		m_released_text->set_drop_shadow(has_drop_shadow, drop_shadow_color);
		m_released_text->set_center_vertical();
		m_released_text->set_center_horizontal();
	}
	if (m_highlighted_image != NULL)
	{
		if (m_highlighted_rect.width() > 0)
		{
			rect = m_highlighted_image->to_screen(m_highlighted_rect);
			font = get_font(rect.height());
		}
		m_highlighted_text = new t_text_window(font, m_highlighted_image->to_client(rect), m_highlighted_image, text.c_str(),
                                         highlighted_color);
		m_highlighted_text->set_drop_shadow(has_drop_shadow, drop_shadow_color);
		m_highlighted_text->set_center_vertical();
		m_highlighted_text->set_center_horizontal();
	}
	if (m_highlighted_pressed_image != NULL)
	{
		if (m_highlighted_pressed_rect.width() > 0)
		{
			rect = m_highlighted_pressed_image->to_screen(m_highlighted_pressed_rect);
			font = get_font(rect.height());
		}
		m_highlighted_pressed_text = new t_text_window(font, m_highlighted_pressed_image->to_client(rect), m_highlighted_pressed_image,
                                                 text.c_str(), highlighted_color);
		m_highlighted_pressed_text->set_drop_shadow(has_drop_shadow, drop_shadow_color);
		m_highlighted_pressed_text->set_center_vertical();
		m_highlighted_pressed_text->set_center_horizontal();
	}
	if (m_pressed_image != NULL)
	{
		if (m_pressed_rect.width() > 0)
		{
			rect = m_pressed_image->to_screen(m_pressed_rect);
			font = get_font(rect.height());
		}
		m_pressed_text
			= new t_text_window(font, m_pressed_image->to_client(rect), m_pressed_image, text.c_str(), color);
		m_pressed_text->set_drop_shadow(has_drop_shadow, drop_shadow_color);
		m_pressed_text->set_center_vertical();
		m_pressed_text->set_center_horizontal();
	}
}

// Never called.
void t_button::set_text(std::string const& text)
{
	assert(m_released_text != NULL);
	assert(m_pressed_text != NULL);
	if (m_disabled_image != NULL)
		m_disabled_text->set_text(text.c_str());
	if (m_released_image != NULL)
		m_released_text->set_text(text.c_str());
	if (m_highlighted_image != NULL)
		m_highlighted_text->set_text(text.c_str());
	if (m_pressed_image != NULL)
		m_pressed_text->set_text(text.c_str());
}

void set_button_layers(t_button* button, t_cached_ptr<t_bitmap_group> group, std::string name)
{
	t_bitmap_layer*        layer;
	t_screen_rect          rect;
	t_screen_point         origin; // of the image on the screen
	t_screen_point         point;
	t_bitmap_layer_window* window;

	layer = group->find(name + "_released");
	if (layer == NULL)
		return;
	rect = layer->get_rect();
	origin = button->get_screen_rect().top_left() - rect.top_left();
	window = new t_bitmap_layer_window(layer, -rect.top_left(), button);
	button->set_released_image(window);
	layer = group->find(name + "_pressed");
	if (layer != NULL)
	{
		point = origin - button->get_screen_rect().top_left();
		window = new t_bitmap_layer_window(layer, point, button);
		button->set_pressed_image(window);
	}
	layer = group->find(name + "_disabled");
	if (layer != NULL)
	{
		point = origin - button->get_screen_rect().top_left();
		window = new t_bitmap_layer_window(layer, point, button);
		button->set_disabled_image(window);
	}
	layer = group->find(name + "_highlighted");
	if (layer != NULL)
	{
		point = origin - button->get_screen_rect().top_left();
		window = new t_bitmap_layer_window(layer, point, button);
		button->set_highlighted_image(window);
	}
	layer = group->find(name + "_highlighted_pressed");
	if (layer != NULL)
	{
		point = origin - button->get_screen_rect().top_left();
		window = new t_bitmap_layer_window(layer, point, button);
		button->set_highlighted_pressed_image(window);
	}
}

t_button* create_button(t_cached_ptr<t_bitmap_group> group, std::string name, t_window* parent, t_screen_point point)
{
	t_bitmap_layer* layer;
	t_screen_rect   rect;
	t_button*       button;

	layer = group->find(name + "_released");
	if (layer == NULL)
		return NULL;
	rect = layer->get_rect();
	button = new t_button(rect.top_left() - point, parent);
	set_button_layers(button, group, name);
	return button;
}
