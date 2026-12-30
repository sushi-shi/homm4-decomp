#ifndef EDITOR_LINKED_OBJECT_LINK_PANE_H
#define EDITOR_LINKED_OBJECT_LINK_PANE_H

#include "dialogs/Dialog.h"

class t_edit_adv_object_context;
class t_editor_linked_object;

namespace editor
{
	// The part of a dialog that ties a random object to a player, to a town with a name, or to nothing.
	//
	//     +-Link object type to:----+
	//     | (o) Nothing             |
	//     | ( ) The town named:     |
	//     |     [Axeoth          v] |
	//     | ( ) Player:             |
	//     |     [red             v] |
	//     +-------------------------+
	class t_linked_object_link_pane : public dialogs::Dialog
	{
	public:
		t_linked_object_link_pane(t_editor_linked_object& object, t_edit_adv_object_context const& context);

		// Gives the object what the controls show. True if that changes it.
		bool apply();
		// To the button that is on.
		void set_focus();

	protected:
		void onInit() override;
		void on_link_none_clicked();
		void on_link_player_clicked();
		void on_link_town_clicked();

	private:
		t_edit_adv_object_context const& m_context;
		dialogs::Button& m_none_button;
		dialogs::Combo& m_town_box;
		dialogs::Button& m_town_button;
		dialogs::Combo& m_player_box;
		dialogs::Button& m_player_button;
		t_editor_linked_object& m_object;
	};
}

#endif
