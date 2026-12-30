// The result at the end of a campaign: a line for each of its maps and the average.
#ifndef DIALOG_CAMPAIGN_SCORE_H
#define DIALOG_CAMPAIGN_SCORE_H

#include "fixed_ints.h"
#include "bitmap_group.h"
#include "bitmap_layer_window.h"
#include "cached_ptr.h"
#include "creature_type.h"
#include "text_window.h"

class t_adventure_map;
class t_button;
class t_scrollbar;

class t_dialog_campaign_score : public t_bitmap_layer_window
{
public:
	t_dialog_campaign_score(t_adventure_map* map, std::string const& player_name, t_window* parent);

	void close_click(t_button* button);
	void create_buttons();
	void create_title();
	void gather_data(t_adventure_map const* map);
	void scroll(t_scrollbar* scrollbar, i32 position);

private:
	struct t_line_data
	{
		std::string name;
		std::string score;
	};
	struct t_line_display
	{
		t_window*      window;
		t_text_window* name;
		t_text_window* score;
	};

	t_creature_type              m_creature; // that stands for the score
	i32                          m_days;
	std::string                  m_campaign_name;
	i32                          m_score;
	std::vector<t_line_data>     m_lines;
	t_cached_ptr<t_bitmap_group> m_bitmaps;
	std::vector<t_line_display>  m_displays;
	t_button*                    m_close_button;
	std::string                  m_player_name;
	t_scrollbar*                 m_scrollbar; // NULL if all lines fit
	i32                          m_average;
	i32                          m_position;  // the first line that is shown
};

#endif
