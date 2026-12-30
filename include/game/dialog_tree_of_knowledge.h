// The dialog of the tree of knowledge, which sells a level to each hero that the player selects.
#ifndef DIALOG_TREE_OF_KNOWLEDGE_H
#define DIALOG_TREE_OF_KNOWLEDGE_H

#include <string>
#include <vector>

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "window.h"

class t_adventure_frame;
class t_army;
class t_button;
class t_creature_select_window;
class t_creature_stack;
class t_hero;
class t_player;
class t_single_use_object;
class t_text_window;

// What the tree wants for a level.
//
// Evidence: init_dialog takes an int, by its name in the debug build.
enum t_tree_of_knowledge_price
{
	k_tree_of_knowledge_price_gold,
	k_tree_of_knowledge_price_gems
};

class t_dialog_tree_of_knowledge : public t_window, public t_adventure_frame_listener
{
public:
	enum t_result // what run_modal() returns; the names are ours
	{
		k_result_close,
		k_result_buy
	};

	t_dialog_tree_of_knowledge(t_adventure_frame* frame);

	std::vector<int>     get_gained_experience(); // of the heroes below, in their order
	std::vector<t_hero*> get_selected_heroes();
	// The tree takes gems if the kind of its price is not 0, else gold. The last text is
	// the help for a hero who cannot learn here. Without a result type in the original
	// too, so that it returns int.
	init_dialog(std::vector<t_hero*> const& heroes, std::string const& title, std::string const& text,
	            std::string const& disabled_help, t_single_use_object const& object, t_army* army, int price_type);

	virtual void close_dialog();

protected:
	void buy_clicked(t_button* button);
	void close_clicked(t_button* button);
	void selection_change(t_creature_select_window* window, t_creature_stack* creature);

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	std::vector<t_hero*>         m_selected_heroes;
	std::vector<int>             m_gained_experience;
	t_creature_select_window*    m_hero_window;
	t_button*                    m_buy_button;
	t_text_window*               m_price_window;
	int                          m_price;
	t_player*                    m_player;
	int                          m_player_funds; // what the player has of the material
	int                          m_price_type; // a t_tree_of_knowledge_price
	t_single_use_object const*   m_object;
}; // SIZE(t_dialog_tree_of_knowledge, 0x114)

#endif
