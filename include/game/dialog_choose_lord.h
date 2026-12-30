// The dialog that chooses which of the heroes with the skill of nobility governs a town.
#ifndef DIALOG_CHOOSE_LORD_H
#define DIALOG_CHOOSE_LORD_H

#include <list>
#include <vector>

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "bitmap_layer_cache_window.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "scrollbar.h"
#include "text_window.h"
#include "window.h"

class t_abstract_town;
class t_button;
class t_external_string;
class t_hero;
class t_town_window;

class t_dialog_choose_lord : public t_window, public t_adventure_frame_listener
{
public:
	enum t_result // what run_modal() returns; the names are ours
	{
		k_result_cancel,
		k_result_ok
	};

	t_dialog_choose_lord(std::vector<t_hero*> const& heroes, t_abstract_town* town, t_town_window* parent);

	virtual void close_dialog();

private:
	enum
	{
		k_display_count = 4, // the lines of the dialog
		k_no_hero = -1       // in a line; the name is ours
	};

	struct t_hero_display
	{
		int                                                    hero; // its number, or k_no_hero
		t_counted_ptr<t_button>                                button;
		std::list<t_counted_ptr<t_bitmap_layer_cache_window> > portraits;
		t_counted_ptr<t_text_window>                           name;
		t_counted_ptr<t_text_window>                           skill;
		t_counted_ptr<t_text_window>                           town; // that the hero governs
	}; // SIZE(t_hero_display, 0x20)

	void cancel_clicked(t_button* button);
	void hero_clicked(t_button* button, int index);
	void ok_clicked(t_button* button);
	void scrollbar_change(t_scrollbar* scrollbar, int position);
	void update_all_displays();
	void update_display(int index);

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	int                          m_selected_hero;
	t_hero_display               m_displays[k_display_count];
	std::vector<t_hero*>         m_heroes; // the best noble comes first
	t_counted_ptr<t_scrollbar>   m_scrollbar;
	t_abstract_town*             m_town;
}; // SIZE(t_dialog_choose_lord, 0x170)

extern t_external_string const k_choose_lord_title;

#endif
