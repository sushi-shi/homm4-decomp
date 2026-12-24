// Choosing how many creatures of a kind to hire.
//
// Evidence: partial. The constructors (0x007f5b00, 0x007f5cf0), the destructor and slider_change (0x007fae00) have the
// members.
#ifndef RECRUIT_DIALOG_H
#define RECRUIT_DIALOG_H

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "bitmap_layer_window.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "creature_type.h"
#include "material_array.h"
#include "scrollbar.h"
#include "skill_icon.h"
#include "text_window.h"
#include "window_rect.h"

#include <vector>

class t_adventure_frame;
class t_button;
class t_combat_model_window;
struct t_creature_traits;

class t_recruit_dialog : public t_bitmap_layer_window, public t_adventure_frame_listener
{
public:
	t_recruit_dialog(t_window* parent, t_adventure_frame* frame, t_creature_type type, int available,
	                 t_material_array const& funds, int cost);

	int get_amount() const
	{
		return m_count;
	}
	t_material_array get_total_cost() const
	{
		return m_cost * m_count;
	}

	virtual void close_dialog();

protected:
	t_recruit_dialog(t_window* parent, t_adventure_frame* frame, t_creature_type type, int available,
	                 t_material_array const& funds, t_cached_ptr<t_bitmap_group> bitmaps, int cost);

	void purchase_clicked(t_button* button);
	void set_creature(t_creature_type type, int available, int cost);
	void slider_change(t_scrollbar* scrollbar, int position);

	t_counted_ptr<t_skill_icon>  m_ability_icons[4];
	int                          m_count;
	int                          m_available;
	t_counted_ptr<t_window>      m_unknown_e8;
	t_material_array             m_funds;
	t_material_array             m_cost;
	t_window_list                m_unknown_124;
	std::vector<t_text_window*>  m_unknown_130;
	t_combat_model_window*       m_model_window;
	int                          m_unknown_144;
	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_cached_ptr<t_bitmap_group> m_material_icons;
	int                          m_unknown_158;
	t_button*                    m_purchase_button;
	t_counted_ptr<t_text_window> m_count_text;
	t_counted_ptr<t_scrollbar>   m_scrollbar;
	t_text_window*               m_title;
	t_window_list                m_unknown_16c;
	std::vector<t_text_window*>  m_total_cost_texts;
	t_creature_traits const*     m_traits;
	int                          m_unknown_18c[9];
	t_counted_ptr<t_window>      m_unknown_1b0[4];
};

#endif
