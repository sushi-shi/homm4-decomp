#include "precompiled.h"

#include "memory_window.h"

#include "format_string.h"
#include "idle_processor.h"
#include "memory_manager.h"
#include "options.h"
#include "standard_fonts.h"
#include "text_window.h"

namespace
{
	class t_memory_window : public t_text_window, public t_idle_processor
	{
	public:
		t_memory_window();

		virtual void on_idle();

	protected:
		int m_megabytes;
	}; // SIZE(t_memory_window, 0x140)

	t_counted_ptr<t_memory_window> g_memory_window;
}

VA(0x00794770, 0x16a)
t_memory_window::t_memory_window()
	: t_text_window(::get_font(30), t_screen_rect(0, 0, 100, 30), NULL, "0 MB", t_pixel_24(255, 255, 255)),
	  t_idle_processor(0, 1000)
{
	m_megabytes = 0;
}

VA(0x00794a50, 0x97)
void t_memory_window::on_idle()
{
	int megabytes = get_allocated_memory() >> 20;

	if (megabytes == m_megabytes)
		return;
	m_megabytes = megabytes;
	set_text(format_string("%i Mb", m_megabytes));
}

VA(0x00794af0, 0x35)
void close_memory_window()
{
	if (g_memory_window == NULL)
		return;
	g_memory_window->close();
	g_memory_window = NULL;
}

VA(0x00794b30, 0x10)
void move_memory_window_to_front()
{
	if (g_memory_window == NULL)
		return;
	g_memory_window->move_to_front();
}

VA(0x00794b40, 0xad)
void show_memory_window()
{
	if (g_memory_window != NULL && g_memory_window->is_open())
	{
		move_memory_window_to_front();
		return;
	}
	if (!show_cheat_menus())
		return;
	g_memory_window = new t_memory_window;
}

VA(0x00794bf0, 0x19)
bool memory_window_is_open()
{
	return g_memory_window != NULL && g_memory_window->is_open();
}
