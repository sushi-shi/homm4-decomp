// A line of text that does something when the user clicks it.
//
// Evidence: only what the units matched so far use is declared.
#ifndef CLICKABLE_TEXT_H
#define CLICKABLE_TEXT_H

#include "handler.h"
#include "text_window.h"

class t_clickable_text : public t_text_window
{
public:
	virtual void left_button_down(t_mouse_event const& event);
	virtual void set_click_handler(t_handler handler);

protected:
	t_handler m_click_handler;
};

#endif
