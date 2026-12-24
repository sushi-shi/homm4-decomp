#include "precompiled.h"

#include "progress_bar_dialog.h"

#include "progress_bar.h"

#include "va.h"

VA(0x007e8810, 0x9d)
t_progress_bar_dialog::t_progress_bar_dialog(t_window* parent, std::string const& text)
	: t_basic_dialog(parent)
{
	m_progress_bar = new t_progress_bar(t_screen_point(0, 0), this, "bar");
	add_display_window(m_progress_bar, text);
	open(false);
}

VA(0x007e8ad0, 0x13)
t_progress_handler* t_progress_bar_dialog::get_handler()
{
	return m_progress_bar;
}
