#include "stdafx.h"

#include "enter_string.h"

#include <stdlib.h>

#include "campaign_editor_strings.h"
#include "dialog_template_data.h"
#include "replace_keywords.h"
#include "resource.h"

namespace
{
	// Evidence: the class's name stands in the type information. The names of the members are ours.
	class t_enter_string_dialog : public CDialog
	{
	public:
		t_enter_string_dialog(CWnd* parent, std::string const& title, std::string const& prompt,
		                      std::string const& text, bool can_be_empty);
		t_enter_string_dialog(CWnd* parent, std::string const& title, std::string const& prompt, int value,
		                      int minimum, int maximum);

		std::string get_text() const;

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual BOOL OnInitDialog();
		virtual void OnOK();
		afx_msg void on_text_changed();
		DECLARE_MESSAGE_MAP()

	private:
		CButton            m_ok_button;
		CString            m_prompt;
		CString            m_text;
		CEdit              m_text_edit;
		bool               m_can_be_empty;
		t_dialog_template  m_dialog_template;
		std::string const& m_title;
		bool               m_is_number;
		int                m_maximum; // of a number
		int                m_minimum;
	};
}

VA(0x005bdf60, 0x197)
t_enter_string_dialog::t_enter_string_dialog(CWnd* parent, std::string const& title, std::string const& prompt,
                                             std::string const& text, bool can_be_empty)
	: m_can_be_empty(can_be_empty), m_title(title), m_is_number(false)
{
	m_prompt = prompt.c_str();
	m_text = text.c_str();
	create_dialog_template(IDD_ENTER_STRING, "enter_string", m_dialog_template);
	InitModalIndirect(m_dialog_template.get(), parent);
}

VA(0x005be1b0, 0x1d3)
t_enter_string_dialog::t_enter_string_dialog(CWnd* parent, std::string const& title, std::string const& prompt,
                                             int value, int minimum, int maximum)
	: m_can_be_empty(false), m_title(title), m_is_number(true), m_maximum(maximum), m_minimum(minimum)
{
	int const k_value_buffer_size = 100;
	char      buffer[k_value_buffer_size];

	m_prompt = prompt.c_str();
	m_text = _itoa(value, buffer, 10);
	create_dialog_template(IDD_ENTER_STRING, "enter_string", m_dialog_template);
	InitModalIndirect(m_dialog_template.get(), parent);
}

VA(0x005be390, 0x4f)
void t_enter_string_dialog::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDOK, m_ok_button);
	DDX_Text(pDX, IDC_ENTER_STRING_PROMPT, m_prompt);
	DDX_Text(pDX, IDC_ENTER_STRING_TEXT, m_text);
	DDX_Control(pDX, IDC_ENTER_STRING_TEXT, m_text_edit);
}

BEGIN_MESSAGE_MAP(t_enter_string_dialog, CDialog)
	ON_EN_CHANGE(IDC_ENTER_STRING_TEXT, on_text_changed)
END_MESSAGE_MAP()

VA(0x005be3f0, 0xcd)
std::string t_enter_string_dialog::get_text() const
{
	return static_cast<char const*>(m_text);
}

VA(0x005be4c0, 0x87)
BOOL t_enter_string_dialog::OnInitDialog()
{
	CDialog::OnInitDialog();
	SetWindowText(m_title.c_str());
	if (m_is_number)
		m_text_edit.ModifyStyle(0, ES_NUMBER);
	on_text_changed();
	return TRUE;
}

VA(0x005be550, 0x30c)
void t_enter_string_dialog::OnOK()
{
	UpdateData();
	if (m_is_number)
	{
		int value = atoi(m_text);

		if (value < m_minimum || value > m_maximum)
		{
			int const k_limit_buffer_size = 50;
			char      minimum[k_limit_buffer_size];
			char      maximum[k_limit_buffer_size];

			_itoa(m_minimum, minimum, 10);
			_itoa(m_maximum, maximum, 10);

			std::string message =
			    replace_keywords(k_enter_string_min_max_error, "%min", minimum, "%max", maximum);

			MessageBox(message.c_str(), NULL, MB_ICONERROR);
			return;
		}
	}
	EndDialog(IDOK);
}

VA(0x005be860, 0x3e)
void t_enter_string_dialog::on_text_changed()
{
	UpdateData();
	m_ok_button.EnableWindow(m_can_be_empty || !m_text.IsEmpty());
}

VA(0x005be8a0, 0x1bb)
bool enter_string(CWnd* parent, std::string& text, std::string const& title, std::string const& prompt,
                  bool can_be_empty)
{
	t_enter_string_dialog dialog(parent, title, prompt, text, can_be_empty);

	if (dialog.DoModal() == IDOK)
	{
		text = dialog.get_text();
		return true;
	}
	return false;
}

VA(0x005bea60, 0x1c4)
bool enter_number(CWnd* parent, int& value, std::string const& title, std::string const& prompt, int minimum,
                  int maximum)
{
	t_enter_string_dialog dialog(parent, title, prompt, value, minimum, maximum);

	if (dialog.DoModal() == IDOK)
	{
		value = atoi(dialog.get_text().c_str());
		return true;
	}
	return false;
}
