// The dialog for a random object that has nothing to set but its link.
#include "precompiled.h"

#include "edit_object.h"

#include "editor_layout.h"
#include "editor_random_temple.h"
#include "inventory.h"
#include "link_pane.h"
#include "replace_keywords.h"

namespace
{
	using namespace dialogs;

	class t_linked_object : public Dialog
	{
	public:
		t_linked_object(t_editor_linked_object& object, t_edit_adv_object_context const& context)
			: Dialog(IDD_LINKED_OBJECT_PROPERTIES), m_link(object, context)
		{
			editor::translate_dialog(*this);
			setText(replace_keywords(text(), "%type_name", object.get_linked_object_name()));
		}

		bool changed = false;

	private:
		editor::t_link_pane m_link;

		void onInit() override
		{
			editor::place_panel(*this, IDC_PANE, m_link);
			m_link.focus_choice();
		}

		void onOK() override
		{
			Dialog::onOK();
			changed = m_link.apply();
		}
	};
}

bool editor::edit(t_editor_random_temple& temple, t_edit_adv_object_context const& context)
{
	t_linked_object dialog(temple, context);

	return dialog.run() == IDOK && dialog.changed;
}
