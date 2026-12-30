// A list whose items the user makes, deletes and orders, in place of Objective Toolkit's SECListBoxEditor:
//
//     Palettes:
//     [New] [Delete] [Up] [Down]     also Insert, Delete, Alt+Up and Alt+Down
//     +------------------------+
//     | Towns                  |     an item can be dragged to another place
//     | Mines                  |
//     +------------------------+
//
// A new item asks for its text in a dialog of its own, where the original has an edit in the list.
#ifndef EDITOR_LIST_BOX_EDITOR_H
#define EDITOR_LIST_BOX_EDITOR_H

#include <string>

#include "dialogs/Dialog.h"

namespace editor
{
	enum : i32
	{
		k_list_box = 1,
		k_list_box_new,
		k_list_box_delete,
		k_list_box_up,
		k_list_box_down
	};

	class t_list_box_editor : public dialogs::Dialog
	{
	public:
		t_list_box_editor();

		// Takes the place of a list of the template.
		void                 Initialize(dialogs::Dialog& parent, i32 id);
		void                 SetWindowText(std::string const& text);
		dialogs::List*       GetListBoxPtr() const { return &get<dialogs::List>(k_list_box); }
		void                 on_select(std::function<void()> handler);

		virtual void EditNew();
		virtual bool DeleteItem(i32 nItem);
		void         MoveItem(i32 nOldIndex, i32 nNewIndex);

		// What a class that is made of this one can do with it.
		virtual void OnItemAdded(i32 nIndexNewItem);
		virtual void OnItemMoved(i32 nOldIndex, i32 nNewIndex, bool WasDragged);
		virtual bool OnItemDelete(i32 nIndexToBeDeleted);
		// A double click, or a letter.
		virtual bool StartEditing() { return false; }

		// The buttons that make sense for the selected item. The list has been filled or selects something else.
		void update();

	private:
		void on_delete();
		void on_up();
		void on_down();
		bool on_key(dialogs::KeyPress press);
		void on_dragged(i32 from, i32 to);

		std::function<void()> m_select_handler;
	};
}

#endif
