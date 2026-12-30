#include "precompiled.h"

#include "edit_object.h"

#include "editor_layout.h"
#include "editor_random_temple.h"
#include "inventory.h"
#include "linked_object_link_pane.h"
#include "replace_keywords.h"

namespace
{
	using namespace dialogs;

	// The link of a random object that has nothing else to set.
	class t_linked_object_properties_dialog : public Dialog
	{
	public:
		t_linked_object_properties_dialog(t_editor_linked_object& object, t_edit_adv_object_context const& context);

		bool is_modified() const { return m_modified; }

	protected:
		void onInit() override;
		void onOK() override;

	private:
		bool m_modified;
		editor::t_linked_object_link_pane m_link_pane;
	};
}

t_linked_object_properties_dialog::t_linked_object_properties_dialog(t_editor_linked_object& object,
                                                                     t_edit_adv_object_context const& context)
	: Dialog(IDD_LINKED_OBJECT_PROPERTIES), m_modified(false), m_link_pane(object, context)
{
	editor::translate_dialog(*this);
	setText(replace_keywords(text(), "%type_name", object.get_linked_object_name()));
}

void t_linked_object_properties_dialog::onInit()
{
	Dialog::onInit();
	editor::place_panel(*this, IDC_PANE, m_link_pane);
	m_link_pane.set_focus();
}

void t_linked_object_properties_dialog::onOK()
{
	Dialog::onOK();
	m_modified = m_link_pane.apply();
}

bool editor::edit(t_editor_random_temple& object, t_edit_adv_object_context const& context)
{
	t_linked_object_properties_dialog dialog(object, context);

	return dialog.run() == IDOK && dialog.is_modified();
}
