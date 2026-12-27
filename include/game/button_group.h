// Buttons of which one at a time is pressed.
#ifndef BUTTON_GROUP_H
#define BUTTON_GROUP_H

#include "fixed_ints.h"
#include "counted_ptr.h"
#include "handler.h"
#include "toggle_button.h"

#include <vector>

class t_button;

class t_button_group
{
public:
	void add(t_toggle_button* button);
	void clear()
	{
		m_buttons.clear();
	}
	void enable(bool enabled);
	void enable(i32 index, bool enabled);
	void select(i32 index);
	void set_visible(bool visible);
	void set_visible(i32 index, bool visible);

protected:
	void clicked(t_button* button, t_handler_1<t_button*> handler);

	std::vector<t_counted_ptr<t_toggle_button> > m_buttons;
};

#endif
