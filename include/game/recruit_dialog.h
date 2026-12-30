// Choosing how many creatures of a kind to hire.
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

#include <string>
#include <vector>

class t_adventure_frame;
class t_button;
class t_combat_model_window;
struct t_creature_traits;

class t_recruit_dialog : public t_bitmap_layer_window, public t_adventure_frame_listener
{
public:
	enum t_result // what run_modal() returns; the names are ours
	{
		k_result_cancel,
		k_result_buy
	};

	// The price in gold is that of the creature if cost is negative.
	t_recruit_dialog(t_window* parent, t_adventure_frame* frame, t_creature_type type, int available,
	                 t_material_array const& funds, int cost);

	int get_amount() const
	{
		return m_amount;
	}
	t_creature_type get_creature_type() const
	{
		return m_creature_type;
	}
	t_material_array get_total_cost() const
	{
		return m_cost * m_amount;
	}

	virtual void close_dialog();

protected:
	enum
	{
		k_ability_icon_count = 4
	};

	t_recruit_dialog(t_window* parent, t_adventure_frame* frame, t_creature_type type, int available,
	                 t_material_array const& funds, t_cached_ptr<t_bitmap_group> bitmaps, int cost);

	void           add_ability_icons();
	void           add_cost_icons(std::string const& name, t_window_list& icons, std::vector<t_text_window*>& texts,
	                              std::string const& keyword);
	t_text_window* add_text(std::string const& text, std::string const& name, int lines, int line);
	t_text_window* add_text(std::string const& text, std::string const& name, int lines);
	t_text_window* add_text(int number, std::string const& name, int lines);
	void           cancel_clicked(t_button* button);
	void           create_buttons();
	void           create_icons();
	void           create_text();
	void           initialize(t_creature_type type, int available, t_material_array const& funds,
	                          t_cached_ptr<t_bitmap_group> bitmaps, int cost);
	void           maximum_clicked(t_button* button);
	void           purchase_clicked(t_button* button);
	void           set_ability_icons();
	void           set_cost_windows(std::vector<t_text_window*>& texts, t_material_array const& cost);
	void           set_creature(t_creature_type type, int available, int cost);
	void           set_stats();
	void           slider_change(t_scrollbar* scrollbar, int position);

	t_counted_ptr<t_skill_icon>  m_ability_icons[k_ability_icon_count];
	int                          m_amount;
	int                          m_available;
	t_counted_ptr<t_text_window> m_available_text;
	t_material_array             m_funds;
	t_material_array             m_cost; // of one creature
	t_window_list                m_cost_icons;
	std::vector<t_text_window*>  m_cost_texts;
	t_combat_model_window*       m_model_window;
	t_creature_type              m_creature_type;
	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_cached_ptr<t_bitmap_group> m_material_icons;
	int                          m_maximum; // that are there and can be paid
	t_button*                    m_purchase_button;
	t_counted_ptr<t_text_window> m_recruit_text;
	t_counted_ptr<t_scrollbar>   m_scrollbar;
	t_text_window*               m_title;
	t_window_list                m_total_cost_icons;
	std::vector<t_text_window*>  m_total_cost_texts;
	t_creature_traits const*     m_traits;
	t_text_window*               m_damage_text;
	t_text_window*               m_hit_points_text;
	t_text_window*               m_movement_text;
	t_text_window*               m_attack_text;
	t_text_window*               m_defense_text;
	int                          m_unknown_1a0[3]; // Dead in retail (never used): neither the debug build nor Complete names them
	t_text_window*               m_speed_text;
	t_counted_ptr<t_window>      m_unknown_1b0[4]; // Dead in retail (never used): the constructor shows them, nothing names them
}; // SIZE(t_recruit_dialog, 0x1c0)

#endif
