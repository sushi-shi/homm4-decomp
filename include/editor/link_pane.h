// The panel that ties a random object to a town or to a player: the game takes its alignment from there.
#ifndef EDITOR_LINK_PANE_H
#define EDITOR_LINK_PANE_H

#include "dialogs/Dialog.h"

class t_edit_adv_object_context;
class t_editor_linked_object;

namespace editor
{
	//     +-Link object type to:----+
	//     | (o) Nothing             |
	//     | ( ) The town named:     |
	//     |     [Axeoth          v] |
	//     | ( ) Player:             |
	//     |     [red             v] |
	//     +-------------------------+
	class t_link_pane : public dialogs::Dialog
	{
	public:
		// The context has to last until the panel is placed.
		t_link_pane(t_editor_linked_object& object, t_edit_adv_object_context const& context);

		// Gives the object what the buttons say. True if that makes it another one.
		bool apply();
		// Some dialogs begin with the focus on the button that is on.
		void focus_choice();

	private:
		void onInit() override;
		void choose();

		t_editor_linked_object& m_object;
		t_edit_adv_object_context const& m_context;
	};
}

#endif
