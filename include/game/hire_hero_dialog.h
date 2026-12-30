// The dialog of the tavern, in which a player hires a hero.
#ifndef HIRE_HERO_DIALOG_H
#define HIRE_HERO_DIALOG_H

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "bitmap_layer.h"
#include "button_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "default_heroes.h"
#include "dialog_box.h"
#include "hero_class.h"
#include "text_window.h"

#include <string>
#include <vector>

class t_adventure_map;
class t_bitmap_layer_window;
class t_button;
class t_scrollbar;
class t_skill_icon;
class t_text_edit_window;
class t_text_window;
class t_toggle_button;

class t_hire_hero_dialog : public t_dialog_box, public t_adventure_frame_listener
{
public:
	// The town asks costs[c] for a hero of the class c and has none if that is 0.
	t_hire_hero_dialog(int const* costs, int gold, t_adventure_map const& map, t_window* parent,
	                   t_adventure_frame* frame);

	virtual void          close_dialog();
	t_default_hero const& get_data() const
	{
		return m_data;
	}

protected:
	struct t_hero_data
	{
		t_counted_ptr<t_bitmap_layer_window> window;
		t_cached_ptr<t_bitmap_layer>         portrait;
		std::vector<t_default_hero>          heroes; // from whom the player can choose
		int                                  selected;
		int                                  cost;
		bool                                 is_male;
	}; // SIZE(t_hero_data, 0x28)

	void         change_portrait();
	void         class_selected(t_button* button, t_hero_class hero_class);
	void         create_class_buttons();
	void         name_change(t_text_edit_window* window);
	virtual void on_close();
	void         portrait_change(t_scrollbar* scrollbar, int position);
	void         sex_selected(t_button* button, bool is_male);

	enum
	{
		k_skill_count = 3
	};

	t_counted_ptr<t_text_window>         m_biography_window;
	t_counted_ptr<t_button>              m_buy_button;
	t_counted_ptr<t_text_window>         m_class_window;
	t_counted_ptr<t_text_window>         m_cost_window;
	t_default_hero                       m_data;
	t_counted_ptr<t_toggle_button>       m_female_button;
	int                                  m_gold;
	t_hero_data                          m_hero_data[k_hero_class_basic_count];
	t_cached_ptr<t_bitmap_group>         m_bitmaps;
	t_counted_ptr<t_toggle_button>       m_male_button;
	t_adventure_map const&               m_map;
	t_text_edit_window*                  m_name_window;
	t_counted_ptr<t_scrollbar>           m_scrollbar;
	t_counted_ptr<t_bitmap_layer_window> m_selected_portrait;
	t_screen_point                       m_highlight_offset; // from a portrait to its highlight
	t_counted_ptr<t_bitmap_layer_window> m_magic_highlight;
	t_counted_ptr<t_bitmap_layer_window> m_might_highlight;
	t_button_group                       m_sex_buttons;
	t_counted_ptr<t_skill_icon>          m_skill_icons[k_skill_count];
}; // SIZE(t_hire_hero_dialog, 0x368)

#endif
