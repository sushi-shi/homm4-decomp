#include "stdafx.h"

#include "bad_type_dialog.h"

#include "adv_object_type.h"
#include "adv_object_type_properties.h"
#include "campaign_editor_strings.h"
#include "dialog_template_data.h"
#include "external_string.h"
#include "keyword_replacer.h"
#include "resource.h"

namespace
{
	// Evidence: the class's name stands in the type information. The names of the members are ours.
	class t_bad_type_in_file_dialog : public CDialog
	{
	public:
		t_bad_type_in_file_dialog(t_qualified_adv_object_type const& file_type, t_qualified_adv_object_type const& model_type,
		                          std::string const& model_name, t_adv_object_source source);

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		afx_msg void on_no_clicked();
		afx_msg void on_yes_all_clicked();
		afx_msg void on_yes_clicked();
		DECLARE_MESSAGE_MAP()

	private:
		CStatic                            m_icon;
		t_dialog_template                  m_dialog_template;
		t_qualified_adv_object_type const& m_in_file_type;
		t_qualified_adv_object_type const& m_in_model_type;
		CStatic                            m_message;
		std::string const&                 m_model_name;
		t_adv_object_source                m_source;
	};

	VA(0x00454ac0, 0x307)
	std::string replace_type_keywords(std::string const& text, std::string const& file_type, std::string const& model_type,
	                                  std::string const& model_name)
	{
		t_keyword_replacer replacer;

		replacer.add_keyword("%in_file_type", file_type);
		replacer.add_keyword("%in_model_type", model_type);
		replacer.add_keyword("%model_name", model_name);
		return replacer(text);
	}

	// The keywords of the type and of its subtypes: "town.academy".
	VA(0x00454df0, 0x1ce)
	std::string get_type_name(t_qualified_adv_object_type const& type)
	{
		t_adv_object_type_properties const& properties = get_adv_object_type_properties(type.get());
		std::string                         result = properties.get_keyword();

		if (properties.get_subtype_count() > 0)
		{
			t_adv_object_major_subtype_properties const& subtype = properties.get_subtype_properties(type.major_subtype());

			result += "." + subtype.get_keyword();
			if (subtype.get_subtype_count() > 0)
				result += "." + subtype.get_subtype_properties(type.minor_subtype()).get_keyword();
		}
		return result;
	}

	BEGIN_MESSAGE_MAP(t_bad_type_in_file_dialog, CDialog)
		ON_BN_CLICKED(IDCANCEL, on_no_clicked)
		ON_BN_CLICKED(IDC_YES_ALL, on_yes_all_clicked)
		ON_BN_CLICKED(IDYES, on_yes_clicked)
	END_MESSAGE_MAP()
}

VA(0x00454fd0, 0x17b)
t_bad_type_in_file_dialog::t_bad_type_in_file_dialog(t_qualified_adv_object_type const& file_type,
                                                     t_qualified_adv_object_type const& model_type,
                                                     std::string const& model_name, t_adv_object_source source)
	: m_in_file_type(file_type), m_in_model_type(model_type), m_model_name(model_name), m_source(source)
{
	t_dialog_template_data data(IDD_BAD_TYPE);

	translate(data, "bad_type_dialog");
	data.create_template(m_dialog_template);
	InitModalIndirect(m_dialog_template.get());
}

VA(0x00455200, 0x2e)
void t_bad_type_in_file_dialog::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_BAD_TYPE_ICON, m_icon);
	DDX_Control(pDX, IDC_BAD_TYPE_MESSAGE, m_message);
}

VA(0x00455230, 0x8)
void t_bad_type_in_file_dialog::on_no_clicked()
{
	EndDialog(IDNO);
}

VA(0x00455240, 0xb)
void t_bad_type_in_file_dialog::on_yes_all_clicked()
{
	EndDialog(IDC_YES_ALL);
}

VA(0x00455250, 0x8)
void t_bad_type_in_file_dialog::on_yes_clicked()
{
	EndDialog(IDYES);
}

VA(0x00455260, 0x1fc)
BOOL t_bad_type_in_file_dialog::OnInitDialog()
{
	CDialog::OnInitDialog();

	std::string file_type = get_type_name(m_in_file_type);
	std::string model_type = get_type_name(m_in_model_type);
	std::string message;

	if (m_source == k_adv_object_source_file)
		message = k_bad_type_load_from_file_message_str;
	else if (m_source == k_adv_object_source_brush_import)
		message = k_bad_type_load_from_brush_import_message_str;
	else
		message = k_bad_type_paste_message_str;

	std::string text = replace_type_keywords(message, file_type, model_type, m_model_name);

	m_message.SetWindowText(text.c_str());
	m_icon.SetIcon(LoadIcon(NULL, IDI_ERROR));
	return TRUE;
}

VA(0x00455460, 0x320)
t_bad_type_answer ask_bad_type(t_qualified_adv_object_type const& file_type, t_qualified_adv_object_type const& model_type,
                               std::string const& model_name, t_adv_object_source source)
{
	switch (source)
	{
		case k_adv_object_source_file:
		case k_adv_object_source_brush_import:
		case k_adv_object_source_paste:
		{
			t_bad_type_in_file_dialog dialog(file_type, model_type, model_name, source);

			switch (dialog.DoModal())
			{
				case IDYES:
					return k_bad_type_change;
				case IDC_YES_ALL:
					return k_bad_type_change_all;
				default:
					return k_bad_type_skip;
			}
		}
		case k_adv_object_source_palette:
		case k_adv_object_source_brush:
		{
			std::string file_type_name = get_type_name(file_type);
			std::string model_type_name = get_type_name(model_type);
			std::string message;

			if (source == k_adv_object_source_palette)
				message = k_bad_type_load_from_aop_message_str;
			else
				message = k_bad_type_load_from_brush_message_str;

			std::string text = replace_type_keywords(message, file_type_name, model_type_name, model_name);

			AfxMessageBox(text.c_str(), MB_ICONEXCLAMATION);
			return k_bad_type_change_all;
		}
		case k_adv_object_source_paste_test:
			return k_bad_type_change_all;
	}
	return k_bad_type_skip;
}
