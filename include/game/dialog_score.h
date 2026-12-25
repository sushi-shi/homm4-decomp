// The result at the end of a single map: what the player reached, the points for it and the rank.
#ifndef DIALOG_SCORE_H
#define DIALOG_SCORE_H

#include <string>

#include "bitmap_group.h"
#include "bitmap_layer_window.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "score_computer.h"

class t_adventure_map;
class t_button;
class t_text_edit_window;
class t_text_window;

class t_score_dialog : public t_bitmap_layer_window
{
public:
	t_score_dialog(t_window* parent, t_adventure_map const& map, int team);

protected:
	// The font is as high as the rectangle divided by the number of lines, or the number
	// is the size of the font.
	t_text_window* add_text(std::string const& text, std::string const& name, int line_count, bool is_font_size, bool center);
	void           create_buttons();
	void           create_icons();
	void           create_text();
	void           initialize();
	void           name_change(t_text_edit_window* window);
	void           name_finished(t_text_edit_window* window);
	void           ok_clicked(t_button* button);

	t_counted_ptr<t_text_edit_window> m_name_window; // 0 for a cheater
	t_cached_ptr<t_bitmap_group>      m_bitmaps;
	t_cached_ptr<t_bitmap_group>      m_difficulty_icons;
	t_adventure_map const*            m_map;
	t_window*                         m_owner; // the parent of the dialog, and of the table of the best results
	t_counted_ptr<t_window>           m_unknown_e4[2]; // Dead in retail (never read): the constructor clears them, nothing names them
	t_final_scores                    m_scores;
	int                               m_team;
}; // SIZE(t_score_dialog, 0x16c)

#endif
