#include "stdafx.h"

#include "edit_sign.h"

#include "convert_newlines.h"
#include "dialog_template_data.h"
#include "edit_adv_object_context.h"
#include "editor_sign.h"
#include "owned_ptr.h"
#include "replace_keywords.h"
#include "resource.h"

namespace
{
	// The text of a sign or of an ocean bottle.
	//
	// Evidence: the class's name stands in the type information. The names of the members are ours.
	class t_sign_properties_dialog : public CDialog
	{
	public:
		t_sign_properties_dialog(CWnd* parent, t_editor_sign& object);

		bool is_changed() const
		{
			return m_changed;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual void OnOK();
		DECLARE_MESSAGE_MAP()

	private:
		CString                  m_text;
		t_owned_ptr<DLGTEMPLATE> m_template;
		t_editor_sign&           m_object;
		bool                     m_changed;
	};
}

inline t_sign_properties_dialog::t_sign_properties_dialog(CWnd* parent, t_editor_sign& object)
	: m_object(object)
{
	std::string text = add_carriage_returns(object.get_text());

	m_text = text.c_str();
	m_changed = false;

	t_dialog_template_data data(IDD_SIGN_PROPERTIES);

	translate(data, "sign_properties");
	data.set_title(replace_keywords(data.get_title(), "%type_name", object.get_name()));
	data.create_template(m_template);
	InitModalIndirect(m_template.get(), parent);
}

VA(0x00532cf0, 0x16)
void t_sign_properties_dialog::DoDataExchange(CDataExchange* pDX)
{
	DDX_Text(pDX, IDC_MESSAGE, m_text);
}

BEGIN_MESSAGE_MAP(t_sign_properties_dialog, CDialog)
END_MESSAGE_MAP()

VA(0x00532d20, 0x13c)
void t_sign_properties_dialog::OnOK()
{
	CDialog::OnOK();

	std::string text = remove_carriage_returns(static_cast<char const*>(m_text));

	if (m_object.get_text() != text)
	{
		m_object.set_text(text);
		m_changed = true;
	}
}

VA(0x00532e60, 0x28b)
bool edit_sign(CWnd* parent, t_editor_sign& object, t_edit_adv_object_context const& context)
{
	t_sign_properties_dialog dialog(parent, object);

	return dialog.DoModal() == IDOK && dialog.is_changed();
}
