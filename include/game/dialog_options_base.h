// What the options dialogs have in common: a picture as large as the dialog, an "ok" and a "cancel"
// button, and the scrollbars for the volume of the sounds, the volume of the music and the speed of
// the animations in combat.
#ifndef DIALOG_OPTIONS_BASE_H
#define DIALOG_OPTIONS_BASE_H

#include "fixed_ints.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "handler.h"
#include "window.h"

#include <string>

class t_button;
class t_help_block;
class t_scrollbar;
class t_text_window;
class t_toggle_button;

class t_dialog_options_base : public t_window
{
public:
	enum t_result : i32 // what run_modal() returns
	{
		k_result_cancel,
		k_result_ok
	};

	t_dialog_options_base(t_window* parent, t_cached_ptr<t_bitmap_group> bitmaps);

	// Whether the scrollbar was moved, even if it stands where it was: the two
	// numbers have different units.
	bool sound_volume_changed() const
	{
		return m_old_sound_volume != m_sound_volume;
	}

protected:
	// The ends of the scrollbars for the speeds: 50 and 800 percent.
	enum
	{
		k_min_speed_position = -2,
		k_max_speed_position = 6
	};

	virtual void cancel(t_button* button);
	virtual void ok_clicked(t_button* button);

	// The rectangles have the names of the option with "_checkbox" and "_text" behind it.
	t_toggle_button* add_checkbox(std::string const& name, t_handler_1<t_button*> handler, bool pressed,
                               std::string const& text, t_help_block const* help = NULL);
	void             combat_speed_change(t_scrollbar* scrollbar, i32 position);
	// A speed is a percentage, and each step of the scrollbar multiplies it by the square root of
	// two. "Linear" is the percentage here, not the position of the scrollbar.
	//
	//     position    -2   -1    0    1    2    3    4    5    6
	//     percent     50   71  100  141  200  283  400  566  800
	i32            convert_speed_from_linear(i32 speed);
	i32            convert_speed_to_linear(i32 position);
	void           create_scrollbars();
	// Takes every value for a speed. For the volumes set_text_value() replaces the text at once.
	void           create_text(char const* name, std::string text);
	t_text_window* create_text_with_value(char const* name, std::string text, i32 value);
	void           music_change(t_scrollbar* scrollbar, i32 position);
	void           set_text_value(t_text_window* window, i32 value);
	void           sound_change(t_scrollbar* scrollbar, i32 position);

	t_window*                    m_background;
	t_cached_ptr<t_bitmap_group> m_bitmaps;
	i32                          m_combat_speed;
	t_text_window*               m_combat_speed_text;
	t_text_window*               m_music_text;
	t_text_window*               m_sound_text;
	i32                          m_old_music_volume; // for "cancel"
	i32                          m_old_sound_volume; // in hundredths of a decibel
	i32                          m_sound_volume;     // the same until the scrollbar moves, then its position, 0 to 100
};

#endif
