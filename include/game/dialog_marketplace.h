// The dialog in which a player changes one material for another.
#ifndef DIALOG_MARKETPLACE_H
#define DIALOG_MARKETPLACE_H

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "material.h"
#include "window.h"

#include <string>
#include <vector>

class t_adventure_frame;
class t_bitmap_layer_window;
class t_button;
class t_player;
class t_scrollbar;
class t_text_window;

class t_dialog_marketplace : public t_window, public t_adventure_frame_listener
{
public:
	enum t_result // what run_modal() returns; the names are ours
	{
		k_result_close
	};

	t_dialog_marketplace(t_window* parent, t_adventure_frame* frame);

	void init_dialog(t_window* parent, std::string const& title, std::string const& text, int exchange_rate);

	virtual void close_dialog();
	virtual void on_materials_changed();

protected:
	void buy_clicked(t_button* button);
	bool can_buy()
	{
		return m_player_selected && m_market_selected && m_player_material != m_market_material;
	}
	void close_click(t_button* button);
	void market_material_clicked(t_button* button, int material);
	void max_clicked(t_button* button);
	void player_material_clicked(t_button* button, int material);
	void reset_market_rate_text();
	void scrollbar_move(t_scrollbar* scrollbar, int position);
	void show_exchange_items();
	void show_exchange_rates();
	void show_player_material_amount();

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_button*                    m_buy_button;
	int                          m_market_rate; // so many units come for m_player_rate units
	int                          m_player_rate;
	int                          m_exchange_rate; // how many times its value a material costs
	t_button*                    m_market_buttons[k_material_count];
	t_text_window*               m_rate_texts[k_material_count];
	t_bitmap_layer_window*       m_market_frame;
	std::vector<t_screen_point>  m_market_positions; // for the frame
	int                          m_market_material;
	t_window*                    m_market_icon;
	bool                         m_market_selected;
	int                          m_market_amount;
	t_text_window*               m_market_text;
	int                          m_maximum;
	t_button*                    m_max_button;
	t_button*                    m_player_buttons[k_material_count];
	t_text_window*               m_player_texts[k_material_count]; // what the player has
	t_bitmap_layer_window*       m_player_frame;
	std::vector<t_screen_point>  m_player_positions; // for the frame
	int                          m_player_material;
	t_window*                    m_player_icon;
	bool                         m_player_selected;
	int                          m_player_amount;
	t_text_window*               m_player_text;
	t_player*                    m_player;
	int                          m_gold; // Dead in retail (never read)
	t_scrollbar*                 m_scrollbar;
}; // SIZE(t_dialog_marketplace, 0x1b8)

#endif
