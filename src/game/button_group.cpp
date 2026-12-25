#include "precompiled.h"

#include "button_group.h"

#include "va.h"

VA(0x005a29a0, 0x149)
void t_button_group::add(t_toggle_button* button)
{
	t_handler_1<t_button*> handler = button->get_click_handler();

	button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_button_group::clicked), handler));
	m_buttons.push_back(button);
}

// Releases the other buttons, then calls the handler that the button had before
// it was in the group.
VA(0x005a2af0, 0x94)
void t_button_group::clicked(t_button* button, t_handler_1<t_button*> handler)
{
	if (button->is_pressed())
	{
		std::vector<t_counted_ptr<t_toggle_button> >::iterator current;

		for (current = m_buttons.begin(); current != m_buttons.end(); current++)
			(*current)->set_pressed(current->get() == button);
	}
	handler(button);
}

VA(0x005a2b90, 0x3d)
void t_button_group::enable(bool enabled)
{
	std::vector<t_counted_ptr<t_toggle_button> >::iterator current;

	for (current = m_buttons.begin(); current != m_buttons.end(); current++)
		(*current)->enable(enabled);
}

VA(0x005a2bd0, 0x29)
void t_button_group::enable(int index, bool enabled)
{
	m_buttons[index]->enable(enabled);
}

VA(0x005a2c00, 0x28)
void t_button_group::select(int index)
{
	if (index < 0 || index >= m_buttons.size())
		return;
	m_buttons[index]->set_pressed(true);
}

VA(0x005a2c30, 0x2b)
void t_button_group::set_visible(bool visible)
{
	std::vector<t_counted_ptr<t_toggle_button> >::iterator current;

	for (current = m_buttons.begin(); current != m_buttons.end(); current++)
		(*current)->set_visible(visible);
}

// Dead in retail (never called): shows or hides one button.
void t_button_group::set_visible(int index, bool visible)
{
	m_buttons[index]->set_visible(visible);
}
