// The dialog in which a player pays for the return of dead heroes.
#ifndef DIALOG_RESURRECT_H
#define DIALOG_RESURRECT_H

#include <vector>

#include "fixed_ints.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "window.h"

class t_button;
class t_creature_select_window;
class t_creature_stack;
class t_hero;
class t_player;
class t_text_window;

class t_dialog_resurrect : public t_window
{
public:
	t_dialog_resurrect(t_window* parent, std::vector<t_hero*>& heroes, t_player* player);

protected:
	void buy_clicked(t_button* button);
	void close_clicked(t_button* button);
	void selection_change(t_creature_select_window* window, t_creature_stack* creature);

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_cached_ptr<t_bitmap_group> m_materials;
	t_button*                    m_buy_button;
	t_text_window*               m_price_window;
	i32                          m_price;
	t_creature_select_window*    m_hero_window;
	t_player*                    m_player;
};

#endif
