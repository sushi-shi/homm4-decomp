#include "precompiled.h"

#include "edit_object.h"

#include <string>

#include "editor_gateway.h"
#include "editor_layout.h"
#include "is_blank.h"
#include "replace_keywords.h"

namespace
{
	using namespace dialogs;

	// The name of a gateway: a random one, which the object keeps as an empty text, or one that the map's maker types.
	class t_gateway_properties_dialog : public Dialog
	{
	public:
		explicit t_gateway_properties_dialog(t_editor_gateway& object);

		bool is_modified() const { return m_modified; }

	protected:
		void on_name_change();
		void on_name_type_clicked();
		void onInit() override;
		void onOK() override;

	private:
		t_editor_gateway& m_object;
		bool m_modified;
		bool m_is_custom = false;
		bool m_ok_enabled = true;
		Button& m_ok_button;
		Button& m_random_button;
		Button& m_custom_button;
		Edit& m_name_edit;
	};
}

t_gateway_properties_dialog::t_gateway_properties_dialog(t_editor_gateway& object)
	: Dialog(IDD_GATEWAY_PROPERTIES), m_object(object), m_modified(false), m_ok_button(get<Button>(IDOK)),
	  m_random_button(get<Button>(IDC_RANDOM_NAME)), m_custom_button(get<Button>(IDC_CUSTOM_NAME)),
	  m_name_edit(get<Edit>(IDC_NAME))
{
	editor::translate_dialog(*this);
	setText(replace_keywords(text(), "%type_name", object.get_name()));
	onChange(IDC_NAME, &t_gateway_properties_dialog::on_name_change);
	onClick(IDC_RANDOM_NAME, &t_gateway_properties_dialog::on_name_type_clicked);
	onClick(IDC_CUSTOM_NAME, &t_gateway_properties_dialog::on_name_type_clicked);
}

void t_gateway_properties_dialog::onInit()
{
	m_modified = false;
	m_is_custom = false;
	Dialog::onInit();

	std::string const& name = m_object.get_custom_name();
	bool is_custom = !name.empty();

	(is_custom ? m_custom_button : m_random_button).setCheck(1);
	if (is_custom)
	{
		m_ok_enabled = true;
		m_name_edit.setText(name);
	}
	else
		m_name_edit.enable(false);
	m_is_custom = is_custom;
}

void t_gateway_properties_dialog::onOK()
{
	Dialog::onOK();

	std::string name;

	if (m_is_custom)
		name = m_name_edit.text();
	if (name != m_object.get_custom_name())
	{
		m_modified = true;
		m_object.set_custom_name(name);
	}
}

// A name of the maker's own needs a letter that can be seen.
void t_gateway_properties_dialog::on_name_change()
{
	if (m_is_custom)
	{
		bool enable = !is_blank(m_name_edit.text());

		if (enable != m_ok_enabled)
		{
			m_ok_button.enable(enable);
			m_ok_enabled = enable;
		}
	}
}

void t_gateway_properties_dialog::on_name_type_clicked()
{
	if (m_custom_button.check())
	{
		if (!m_is_custom)
		{
			m_name_edit.enable();
			m_ok_enabled = false;
			m_ok_button.enable(false);
			m_is_custom = true;
			m_name_edit.focus();
		}
	}
	else if (m_is_custom)
	{
		m_is_custom = false;
		if (!m_ok_enabled)
			m_ok_button.enable();
		m_name_edit.setText("");
		m_name_edit.enable(false);
	}
}

bool editor::edit(t_editor_gateway& object, t_edit_adv_object_context const&)
{
	t_gateway_properties_dialog dialog(object);

	return dialog.run() == IDOK && dialog.is_modified();
}
