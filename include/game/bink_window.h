// A window that shows a film, with an own sound if it has one.
//
// Partial: the functions that other units call and the size, from the constructor (0x0058ca10).
#ifndef BINK_WINDOW_H
#define BINK_WINDOW_H

#include <string>

#include "bink_wrapper.h"
#include "handler.h"
#include "idle_processor.h"
#include "screen_point.h"
#include "window.h"

class t_bink_window : public t_idle_processor, public t_window, public t_bink_wrapper
{
public:
	t_bink_window(t_screen_point origin, std::string name, std::string sound_name, t_window* parent, int unknown_1,
	              bool has_sound, bool unknown_2, int unknown_3);
	virtual ~t_bink_window();

	t_bink_wrapper* get_bink_wrapper()
	{
		return this;
	}
	// The handler is called at the end of the film.
	void set_end_handler(t_handler_1<t_window*> handler);

protected:
	virtual void on_animation_end();
	virtual void on_close();
	virtual void on_idle();
	virtual void paint(t_paint_surface& surface);

	bool                   m_unknown_138;
	t_handler_1<t_window*> m_end_handler;
	std::string            m_name;
	std::string            m_sound_name;
	int                    m_unknown_160;
	t_screen_point         m_origin;
	int                    m_unknown_16c;
	bool                   m_unknown_170;
};

// False if no resource file and no folder has the film.
bool bink_exists(std::string name);

#endif
