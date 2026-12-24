// The dialog of a tree of knowledge: the player selects the heroes who buy a level. Only what the units matched so far use.
//
// Evidence: t_adv_tree_of_knowledge::select_heroes_dialog has the size, 0x114; the destructors have the bases.
#ifndef DIALOG_TREE_OF_KNOWLEDGE_H
#define DIALOG_TREE_OF_KNOWLEDGE_H

#include <string>
#include <vector>

#include "adventure_frame_listener.h"
#include "window.h"

class t_army;
class t_hero;
class t_single_use_object;

class t_dialog_tree_of_knowledge : public t_window, public t_adventure_frame_listener
{
public:
	t_dialog_tree_of_knowledge(t_adventure_frame* frame);

	std::vector<int>     get_gained_experience();
	std::vector<t_hero*> get_selected_heroes();
	int                  init_dialog(std::vector<t_hero*> const& heroes, std::string const& title, std::string const& rejected_help,
	                                 std::string const& text, t_single_use_object const& tree, t_army* army, int cost_type);

protected:
	virtual ~t_dialog_tree_of_knowledge();

private:
	char m_unknown_cc[0x48];
};

#endif
