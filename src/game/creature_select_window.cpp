#include "precompiled.h"

// Chosen for the match, not proven: the class is named here, in front of the header that uses it.
class t_creature_stack;

#include "creature_select_window.h"

#include "create_creature_button.h"
#include "creature_stack.h"
#include "format_string.h"
#include "portrait_size.h"
#include "screen_rect.h"
#include "toggle_button.h"

DATA_AT(0x00ab0c08)
t_bitmap_group_cache const k_creature_select_bitmaps("control.creature_select");

VA(0x0064fe00, 0x19c)
t_creature_select_window::t_creature_select_window(t_screen_point point, bool select_one, t_window* parent)
	: t_window(k_invisible, parent)
{
	t_screen_rect rect;

	m_bitmaps = k_creature_select_bitmaps.get();
	m_select_one = select_one;
	rect = m_bitmaps->get_rect() + point;
	rect.right += 10;
	rect.bottom += 10;
	init(rect);
}

VA(0x00650150, 0x3be)
void t_creature_select_window::add(t_creature_stack const* creature, bool released_only, bool as_living)
{
	t_handler_1<t_button*>       handler;
	t_screen_point               point;
	t_creature_stack*            stack = const_cast<t_creature_stack*>(creature);
	t_cached_ptr<t_bitmap_layer> portrait = stack->get_portrait(k_small_portrait_size, as_living);
	std::string                  text;
	t_toggle_button*             button = new t_toggle_button(t_screen_point(0, 0), this, m_select_one);

	if (stack->get_creature() != 0)
		text = format_string("%i", stack->get_number());
	create_creature_button(button, m_bitmaps.get(), portrait, text, released_only, 0);
	handler = add_2nd_argument(bound_handler(*this, &t_creature_select_window::button_click), stack);
	button->set_click_handler(handler);
	m_buttons.push_back(button);
	if (m_select_one)
		m_button_group.add(button);
	m_creatures.push_back(stack);

	std::string name;

	for (int i = 0; i < m_buttons.size(); i++)
	{
		name = format_string("hero_%i_of_%i", i + 1, m_buttons.size());
		point = m_bitmaps->find(name)->get_rect().top_left();
		m_buttons[i]->move(point);
	}
}

VA(0x00650510, 0x61)
void t_creature_select_window::enable(int index, bool enabled)
{
	if (index < 0 || index >= m_buttons.size())
		return;
	m_buttons[index]->enable(enabled);
	if (!enabled)
		m_buttons[index]->set_pressed(false);
}

VA(0x00650580, 0x3b)
bool t_creature_select_window::is_enabled(int index) const
{
	if (index < 0 || index >= m_buttons.size())
		return false;
	return m_buttons[index]->is_enabled();
}

VA(0x006505c0, 0x34)
bool t_creature_select_window::is_selected(int index) const
{
	if (index < 0 || index >= m_buttons.size())
		return false;
	return m_buttons[index]->is_pressed();
}

VA(0x00650600, 0x20b)
void t_creature_select_window::set_help_text(int index, std::string const& text)
{
	if (index < 0 || index >= m_buttons.size())
		return;
	m_buttons[index]->set_right_click_text(text);
	m_buttons[index]->set_help_balloon_text(text);
}

VA(0x00650810, 0x38)
void t_creature_select_window::button_click(t_button* button, t_creature_stack* creature)
{
	if (m_select_one && !button->is_pressed())
		return;
	m_handler(this, creature);
}

VA(0x00650850, 0x21)
void t_creature_select_window::select(int index)
{
	if (m_buttons[index]->is_enabled())
		m_buttons[index]->set_pressed(true);
}

VA(0x00650880, 0x46)
void t_creature_select_window::select_first()
{
	for (int i = 0; i < m_buttons.size(); i++)
	{
		if (m_buttons[i]->is_enabled())
		{
			m_buttons[i]->set_pressed(true);
			break;
		}
	}
}

VA(0x006508d0, 0x3b)
void t_creature_select_window::select_all()
{
	for (int i = 0; i < m_buttons.size(); i++)
	{
		if (m_buttons[i]->is_enabled())
			m_buttons[i]->set_pressed(true);
	}
}

VA(0x00650910, 0x3b)
void t_creature_select_window::select_none()
{
	for (int i = 0; i < m_buttons.size(); i++)
	{
		if (m_buttons[i]->is_enabled())
			m_buttons[i]->set_pressed(false);
	}
}

VA(0x00650950, 0x27)
t_creature_toggle_window::t_creature_toggle_window(t_screen_point point, t_window* parent)
	: t_creature_select_window(point, true, parent)
{
}

// Dead in retail (never called): add() binds the function of the base class, and the button
// group releases the others.
//
// Evidence: the body follows from the length of the function in the debug build (0xdc) and from
// the distances of its calls.
void t_creature_toggle_window::button_click(t_button* button, t_creature_stack* creature)
{
	for (int i = 0; i < m_buttons.size(); i++)
	{
		if (m_buttons[i]->is_pressed() && m_buttons[i] != button)
			m_buttons[i]->set_pressed(false);
	}
	if (m_select_one && !button->is_pressed())
		return;
	m_handler(this, creature);
}
