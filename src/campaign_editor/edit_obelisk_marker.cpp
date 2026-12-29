#include "stdafx.h"

#include "edit_obelisk_marker.h"

#include <limits.h>
#include <stdlib.h>

#include "dialog_template_data.h"
#include "editor_obelisk_marker.h"
#include "replace_keywords.h"
#include "resource.h"

namespace
{
	// Evidence: the class's name stands in the type information. The names of the members are ours.
	class t_marker_properties_dialog : public CDialog
	{
	public:
		t_marker_properties_dialog(CWnd* parent, t_editor_obelisk_marker& object);

		bool is_modified() const
		{
			return m_modified;
		}

	protected:
		virtual void DoDataExchange(CDataExchange* pDX);
		virtual void OnOK();
		afx_msg void on_radius_change();
		DECLARE_MESSAGE_MAP()

	private:
		t_dialog_template        m_dialog_template;
		CButton                  m_ok_button;
		CEdit                    m_radius_edit;
		CString                  m_radius_text;
		bool                     m_modified;
		t_editor_obelisk_marker& m_object;
	};

	BEGIN_MESSAGE_MAP(t_marker_properties_dialog, CDialog)
		ON_EN_CHANGE(IDC_OBELISK_MARKER_RADIUS, on_radius_change)
	END_MESSAGE_MAP()
}

// Retail bug: m_modified is not set, so that the editor can take a marker for changed whose radius
// is the one it had.
VA(0x00527f70, 0x27b)
t_marker_properties_dialog::t_marker_properties_dialog(CWnd* parent, t_editor_obelisk_marker& object)
	: m_object(object)
{
	_itoa(object.get_radius(), m_radius_text.GetBuffer(30), 10);

	t_dialog_template_data data(IDD_OBELISK_MARKER_PROPERTIES);

	translate(data, "obelisk_marker_properties");
	data.set_title(replace_keywords(data.get_title(), "%type_name", object.get_name()));
	data.create_template(m_dialog_template);
	InitModalIndirect(m_dialog_template.get(), parent);
}

VA(0x00528290, 0x3d)
void t_marker_properties_dialog::DoDataExchange(CDataExchange* pDX)
{
	DDX_Text(pDX, IDC_OBELISK_MARKER_RADIUS, m_radius_text);
	DDX_Control(pDX, IDC_OBELISK_MARKER_RADIUS, m_radius_edit);
	DDX_Control(pDX, IDOK, m_ok_button);
}

// Evidence: the test of the range stands in front of the choice of the bound, as in
// limit_window_int and the quantity of a stack of creatures. A single if / else if puts
// the negative case first.
VA(0x005282d0, 0x48)
void t_marker_properties_dialog::OnOK()
{
	CDialog::OnOK();

	int radius = atol(m_radius_text);

	if (radius < 0 || radius > USHRT_MAX)
	{
		if (radius < 0)
			radius = 0;
		else
			radius = USHRT_MAX;
	}

	if (radius != m_object.get_radius())
		m_modified = true;
	m_object.set_radius(radius);
}

VA(0x00528320, 0x3c)
void t_marker_properties_dialog::on_radius_change()
{
	UpdateData(true);

	int radius = atol(m_radius_text);

	if (radius >= 0 && radius <= USHRT_MAX)
		m_ok_button.EnableWindow(true);
	else
		m_ok_button.EnableWindow(false);
}

VA(0x00528360, 0xc0)
bool edit_obelisk_marker(CWnd* parent, t_editor_obelisk_marker& object, t_edit_adv_object_context const& context)
{
	t_marker_properties_dialog dialog(parent, object);

	return dialog.DoModal() == IDOK && dialog.is_modified();
}
