// The window for the films before and after a campaign: a frame, the film in it, and
// a text that moves below.
#ifndef DIALOG_CINEMATIC_H
#define DIALOG_CINEMATIC_H

#include <string>

#include "bink_window.h"
#include "counted_ptr.h"
#include "override_input_handler.h"
#include "owned_ptr.h"
#include "pixel_24.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "window.h"

class t_scrolling_text_window;

// The frame around the film.
//
// Evidence: the names are those of the images.
enum t_cinematic_frame
{
	k_cinematic_frame_prologue,
	k_cinematic_frame_logo,
	k_cinematic_frame_gathering_storm
};

// Any key or mouse button ends it.
class t_cinematic_window : public t_window
{
public:
	enum t_result // what run_modal() returns; the names are ours
	{
		k_result_cancel, // by a key or a mouse button
		k_result_end
	};

	t_cinematic_window(t_window* parent);

	void cancel();
	void end(t_window* window);
	void init_bink(t_window* parent, std::string name, std::string loop_name, std::string text, t_cinematic_frame frame,
	               bool selects_sound_track, int sound_track);
	// The time is that of the whole text, in milliseconds.
	void init_text_only(std::string const& text, t_screen_rect const& rect, int time, t_pixel_24 const& color,
	                    bool has_drop_shadow, t_pixel_24 const& drop_shadow_color);

private:
	t_owned_ptr<t_override_input> m_input;
	t_counted_ptr<t_bink_window>  m_bink_window;
	t_screen_point                m_bink_origin;
	t_scrolling_text_window*      m_text_window; // unset if init_bink got no text
}; // SIZE(t_cinematic_window, 0xd8)

bool cinematic_exists(std::string name);

#endif
