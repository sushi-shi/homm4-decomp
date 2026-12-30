#include "precompiled.h"

#include "edit_object.h"

#include <string>

#include "control_items.h"
#include "edit_adv_object_context.h"
#include "editor_layout.h"
#include "editor_placed_event_trigger.h"

namespace
{
	using namespace dialogs;

	// The placed event that the object triggers: any of those that the map has, or a name that has none yet.
	class t_placed_event_trigger_properties_dialog : public Dialog
	{
	public:
		t_placed_event_trigger_properties_dialog(t_editor_placed_event_trigger& object, t_edit_adv_object_context const& context);

		bool is_modified() const { return m_modified; }

	protected:
		void onInit() override;
		void onOK() override;

	private:
		t_editor_placed_event_trigger& m_object;
		t_edit_adv_object_context const& m_context;
		bool m_modified;
		Combo& m_name_box;
	};
}

t_placed_event_trigger_properties_dialog::t_placed_event_trigger_properties_dialog(t_editor_placed_event_trigger& object,
                                                                                   t_edit_adv_object_context const& context)
	: Dialog(IDD_PLACED_EVENT_TRIGGER_PROPERTIES), m_object(object), m_context(context), m_modified(false),
	  m_name_box(get<Combo>(IDC_EVENT_NAME))
{
	editor::translate_dialog(*this);
}

void t_placed_event_trigger_properties_dialog::onInit()
{
	m_modified = false;
	Dialog::onInit();

	t_editor_name_set const& names = m_context.get_placed_event_names();
	t_editor_name_set::const_iterator end = names.end();

	for (t_editor_name_set::const_iterator i = names.begin(); i != end; ++i)
		editor::insert_item(m_name_box, *i, 0);
	m_name_box.setText(m_object.get_event_name());
}

void t_placed_event_trigger_properties_dialog::onOK()
{
	Dialog::onOK();

	std::string name = m_name_box.text();

	if (name != m_object.get_event_name())
	{
		m_modified = true;
		m_object.set_event_name(name);
	}
}

bool editor::edit(t_editor_placed_event_trigger& object, t_edit_adv_object_context const& context)
{
	t_placed_event_trigger_properties_dialog dialog(object, context);

	return dialog.run() == IDOK && dialog.is_modified();
}
