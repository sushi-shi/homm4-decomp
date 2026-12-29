// A window that shows a film and then, if there is one, a second film again and again.
//
// Evidence: the constructor (0x0058ca10) and on_idle (0x0058cfe0) have the members; the names
// of the members are ours.
#ifndef BINK_WINDOW_H
#define BINK_WINDOW_H

#include <string>

#include "bink_wrapper.h"
#include "handler.h"
#include "idle_processor.h"
#include "screen_point.h"
#include "window.h"

int const k_full_volume = 100; // in percent

class t_bink_window : public t_idle_processor, public t_window
{
public:
	t_bink_window(t_screen_point origin, std::string name, std::string loop_name, t_window* parent, int volume,
	              bool loops, bool selects_sound_track, int sound_track);
	virtual ~t_bink_window();

	t_bink_wrapper* get_bink_wrapper()
	{
		return &m_bink_wrapper;
	}
	void         cleanup();
	virtual void on_close();
	bool         open(std::string resource_name, t_screen_point const& origin, int volume, bool loops, bool selects_sound_track,
	                  int sound_track);
	virtual void paint(t_paint_surface& surface);
	// The handler is called at the end of the film.
	void set_end_handler(t_handler_1<t_window*> handler)
	{
		m_end_handler = handler;
	}

protected:
	virtual void on_animation_end();
	virtual void on_idle();

	t_bink_wrapper         m_bink_wrapper;
	bool                   m_loops;
	t_handler_1<t_window*> m_end_handler;
	std::string            m_name;
	std::string            m_loop_name;
	int                    m_unknown_160; // Dead in retail (never used): neither the debug build nor Complete names it
	t_screen_point         m_origin;
	int                    m_volume;
	bool                   m_is_first_film;
}; // SIZE(t_bink_window, 0x174)

// False if no resource file and no folder has the film.
bool bink_exists(std::string name);

#endif
