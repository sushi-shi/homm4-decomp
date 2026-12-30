// The dialog in which a player gives materials to an ally.
#ifndef DIALOG_KINGDOM_TRADE_H
#define DIALOG_KINGDOM_TRADE_H

#include "fixed_ints.h"
#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "material.h"
#include "player_color.h"
#include "window.h"

#include <string>
#include <vector>

class t_bitmap_layer_window;
class t_button;
class t_player;
class t_scrollbar;
class t_text_window;

class t_dialog_kingdom_trade : public t_window, public t_adventure_frame_listener
{
public:
	enum t_result : i32 // what run_modal() returns
	{
		k_result_close
	};

	t_dialog_kingdom_trade(t_window* parent);

	void init_dialog(std::string const& title, std::string const& text);

	virtual void close_dialog();
	virtual void on_materials_changed();

protected:
	void close_click(t_button* button);
	void flag_clicked(t_button* button, i32 number);
	void give_clicked(t_button* button);
	void material_clicked(t_button* button, i32 material);
	void max_clicked(t_button* button);
	void scrollbar_move(t_scrollbar* scrollbar, i32 position);
	void show_material_amount();

	enum
	{
		k_flag_count = k_max_players - 1,
		k_no_flag = -1 // chosen
	};

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_button*                    m_give_button;
	t_bitmap_layer_window*       m_give_icon;
	i32                          m_maximum;
	t_button*                    m_max_button;
	t_text_window*               m_material_texts[k_material_count]; // what the player has
	t_bitmap_layer_window*       m_flag_highlight;
	std::vector<t_screen_point>  m_material_positions; // for the frame
	i32                          m_amount;
	t_text_window*               m_amount_text;
	t_button*                    m_material_buttons[k_material_count];
	t_bitmap_layer_window*       m_material_frame;
	i32                          m_material;
	t_button*                    m_flag_buttons[k_flag_count];
	t_player_color               m_flag_colors[k_flag_count];
	std::vector<t_screen_point>  m_flag_positions; // for the highlight
	t_player*                    m_player;
	i32                          m_gold; // Never read
	i32                          m_selected_flag;
	t_player*                    m_receiver;
	i32                          m_unknown_188; // Unused
	t_scrollbar*                 m_scrollbar;
};

#endif
