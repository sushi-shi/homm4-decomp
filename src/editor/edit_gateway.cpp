#include "precompiled.h"

#include "edit_object.h"

#include "editor_gateway.h"
#include "editor_layout.h"
#include "is_blank.h"
#include "replace_keywords.h"

namespace
{
	using namespace dialogs;

	// The name of a gateway: a random one, which the object keeps as an empty text, or one that the map's maker types.
	class t_gateway : public Dialog
	{
	public:
		explicit t_gateway(t_editor_gateway& object) : Dialog(IDD_GATEWAY_PROPERTIES), m_object(object)
		{
			editor::translate_dialog(*this);
			setText(replace_keywords(text(), "%type_name", object.get_name()));
			onClick(IDC_RANDOM_NAME, &t_gateway::choose_kind);
			onClick(IDC_CUSTOM_NAME, &t_gateway::choose_kind);
			onChange(IDC_NAME, &t_gateway::check_name);
		}

		bool changed = false;

	private:
		t_editor_gateway& m_object;

		bool is_custom() const { return get<Button>(IDC_CUSTOM_NAME).check() != 0; }

		void onInit() override
		{
			auto const& name = m_object.get_custom_name();

			Dialog::onInit();
			get<Button>(name.empty() ? IDC_RANDOM_NAME : IDC_CUSTOM_NAME).setCheck(1);
			control(IDC_NAME).setText(name);
			control(IDC_NAME).enable(!name.empty());
		}

		void choose_kind()
		{
			auto& name = control(IDC_NAME);

			if (is_custom() == name.isEnabled())
				return;
			name.enable(is_custom());
			name.setText("");
			check_name();
			if (is_custom())
				name.focus();
		}

		// A name of the maker's own needs a letter that can be seen.
		void check_name() { control(IDOK).enable(!is_custom() || !is_blank(control(IDC_NAME).text())); }

		void onOK() override
		{
			std::string name = is_custom() ? control(IDC_NAME).text() : "";

			Dialog::onOK();
			changed = name != m_object.get_custom_name();
			m_object.set_custom_name(name);
		}
	};
}

bool editor::edit(t_editor_gateway& gateway, t_edit_adv_object_context const&)
{
	t_gateway dialog(gateway);

	return dialog.run() == IDOK && dialog.changed;
}
