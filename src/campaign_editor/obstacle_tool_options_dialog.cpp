#include "stdafx.h"

#include "obstacle_tool_options_dialog.h"

#include "campaign_editor.h"
#include "campaign_editor_strings.h"
#include "constructor_failure.h"
#include "elements_of.h"
#include "expansion_version.h"
#include "installed_expansion.h"
#include "main_frame.h"
#include "map_window.h"
#include "obstacle_paint_brush_list.h"
#include "resource.h"

namespace
{
	t_external_string const* k_brush_size_names[] = {&k_brush_size_small_str, &k_brush_size_medium_str,
	                                                 &k_brush_size_large_str, &k_brush_size_extra_large_str};

	bool can_paint_obstacles()
	{
		if (g_obstacle_paint_brushes.size() == 0)
			return false;

		t_main_frame* main_frame = g_app.get_main_frame();

		if (main_frame == NULL)
			return false;
		return main_frame->can_paint_obstacles();
	}
}

VA(0x0060de80, 0x1e7)
t_obstacle_tool_options_dialog::t_obstacle_tool_options_dialog(CWnd* parent)
	: m_document(NULL)
{
	create_dialog_template(IDD_OBSTACLE_TOOL, "obstacle_tool", m_dialog_template);
	if (!CreateIndirect(m_dialog_template.get(), parent))
		throw t_constructor_failure<t_obstacle_tool_options_dialog>();
}

VA(0x0060e1f0, 0x14c)
t_obstacle_tool_options_dialog::~t_obstacle_tool_options_dialog()
{
	clear_document();
	if (m_hWnd != NULL)
		DestroyWindow();
}

CSize t_obstacle_tool_options_dialog::get_size() const
{
	CRect rect;

	GetWindowRect(&rect);
	return rect.Size();
}

VA(0x0060e340, 0x76)
void t_obstacle_tool_options_dialog::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_ERASE_OBSTACLE_AREA, m_erase_button);
	DDX_Control(pDX, IDC_PAINT_OBSTACLE_AREA, m_paint_button);
	DDX_Control(pDX, IDC_OBSTACLE_BRUSH, m_brush_box);
	DDX_Control(pDX, IDC_OBSTACLE_BRUSH_SIZE, m_brush_size_box);
	DDX_Control(pDX, IDC_FILL_OBSTACLE_AREA, m_fill_button);
	DDX_Control(pDX, IDC_OBSTACLE_BRUSH_INFO, m_info_button);
}

BEGIN_MESSAGE_MAP(t_obstacle_tool_options_dialog, CDialog)
	ON_CBN_SELCHANGE(IDC_OBSTACLE_BRUSH, on_brush_selected)
	ON_CBN_SELCHANGE(IDC_OBSTACLE_BRUSH_SIZE, on_brush_size_selected)
	ON_BN_CLICKED(IDC_PAINT_OBSTACLE_AREA, on_paint_clicked)
	ON_BN_CLICKED(IDC_ERASE_OBSTACLE_AREA, on_erase_clicked)
	ON_BN_CLICKED(IDC_OBSTACLE_BRUSH_INFO, on_info_clicked)
	ON_BN_CLICKED(IDC_FILL_OBSTACLE_AREA, on_fill_clicked)
	ON_WM_DESTROY()
END_MESSAGE_MAP()

VA(0x0060e3d0, 0x29)
void t_obstacle_tool_options_dialog::OnDestroy()
{
	DestroyIcon(m_fill_button.SetIcon(NULL));
	CDialog::OnDestroy();
}

VA(0x0060e400, 0x1df)
BOOL t_obstacle_tool_options_dialog::OnInitDialog()
{
	CDialog::OnInitDialog();

	CBitmap bitmap;

	m_fill_button.SetIcon(static_cast<HICON>(
		LoadImage(g_app.m_hInstance, MAKEINTRESOURCE(IDI_FILL_OBSTACLE_AREA), IMAGE_ICON, 0, 0, LR_DEFAULTCOLOR)));
	bitmap.LoadMappedBitmap(IDB_ERASE_OBSTACLE_AREA);
	m_erase_button.SetBitmap(bitmap);
	bitmap.Detach();
	bitmap.LoadMappedBitmap(IDB_OBSTACLE_BRUSH_INFO);
	m_info_button.SetBitmap(bitmap);
	bitmap.Detach();
	bitmap.LoadMappedBitmap(IDB_PAINT_OBSTACLE_AREA);
	m_paint_button.SetBitmap(bitmap);
	bitmap.Detach();
	for (int i = 0; i < ELEMENTS_OF(k_brush_size_names); i++)
		m_brush_size_box.AddString(k_brush_size_names[i]->c_str());
	m_brush_size_box.SetCurSel(1);
	m_paint_button.SetState(TRUE);
	fill_brush_box();
	return TRUE;
}

inline t_obstacle_paint_brush const* t_obstacle_tool_options_dialog::get_selected_brush() const
{
	int index = m_brush_box.GetCurSel();

	if (index >= 0)
	{
		t_obstacle_paint_brush_list::iterator brush = g_obstacle_paint_brushes.begin();

		std::advance(brush, index);
		return &*brush;
	}
	return NULL;
}

// Evidence: both this handler and its expansion in refresh_brushes have separate jumps to
// set_obstacle_brush. Calling get_selected_brush first merges the jumps.
VA(0x0060e5e0, 0x48)
void t_obstacle_tool_options_dialog::on_brush_selected()
{
	int index = m_brush_box.GetCurSel();

	if (index >= 0)
	{
		t_obstacle_paint_brush_list::iterator brush = g_obstacle_paint_brushes.begin();

		std::advance(brush, index);
		t_map_window::set_obstacle_brush(&*brush);
	}
	else
		t_map_window::set_obstacle_brush(NULL);
}

VA(0x0060e630, 0x38)
void t_obstacle_tool_options_dialog::on_paint_clicked()
{
	t_map_window::set_obstacle_brush_erases(false);
	m_paint_button.SetState(TRUE);
	m_erase_button.SetState(FALSE);
}

VA(0x0060e670, 0x38)
void t_obstacle_tool_options_dialog::on_erase_clicked()
{
	t_map_window::set_obstacle_brush_erases(true);
	m_paint_button.SetState(FALSE);
	m_erase_button.SetState(TRUE);
}

VA(0x0060e6b0, 0x68)
void t_obstacle_tool_options_dialog::on_info_clicked()
{
	t_obstacle_paint_brush const* brush = get_selected_brush();

	if (brush != NULL)
		MessageBox(brush->get_description().c_str(), brush->get_name().c_str());
}

VA(0x0060e720, 0x1a)
void t_obstacle_tool_options_dialog::on_brush_size_selected()
{
	t_map_window::set_brush_size(m_brush_size_box.GetCurSel());
}

inline void t_obstacle_tool_options_dialog::update_fill_button()
{
	if (m_fill_button.m_hWnd != NULL)
		m_fill_button.EnableWindow(can_paint_obstacles());
}

VA(0x0060e740, 0x299)
void t_obstacle_tool_options_dialog::fill_brush_box()
{
	if (m_brush_box.m_hWnd == NULL)
		return;
	if (g_obstacle_paint_brushes.size() == 0 || get_installed_expansion() < k_winds_of_war)
	{
		m_brush_box.SetCurSel(m_brush_box.AddString(k_no_obstacle_brushes_str.c_str()));
		m_brush_box.EnableWindow(FALSE);
		m_brush_size_box.EnableWindow(FALSE);
		m_paint_button.EnableWindow(FALSE);
		m_erase_button.EnableWindow(FALSE);
		m_info_button.EnableWindow(FALSE);
	}
	else
	{
		CString old_name;
		int     old_index = m_brush_box.GetCurSel();

		if (old_index >= 0)
			m_brush_box.GetLBText(old_index, old_name);
		m_brush_box.ResetContent();

		bool is_found = false;

		for (t_obstacle_paint_brush_list::iterator brush = g_obstacle_paint_brushes.begin();
		     brush != g_obstacle_paint_brushes.end(); ++brush)
		{
			int index = m_brush_box.AddString(brush->get_name().c_str());

			if (brush->get_name() == static_cast<char const*>(old_name))
			{
				m_brush_box.SetCurSel(index);
				is_found = true;
			}
		}
		if (!is_found)
			m_brush_box.SetCurSel(0);
		m_brush_box.EnableWindow();
		m_brush_size_box.EnableWindow();
		m_paint_button.EnableWindow();
		m_erase_button.EnableWindow();
		m_info_button.EnableWindow();
	}
	update_fill_button();
}

// Retail bug: after the last brush is deleted the combo box selects a placeholder.
// on_brush_selected treats it as a brush and passes the address of the list terminator's value.
VA(0x0060e9e0, 0x51)
void t_obstacle_tool_options_dialog::refresh_brushes()
{
	fill_brush_box();
	on_brush_selected();
}

VA(0x0060ea40, 0xb)
void t_obstacle_tool_options_dialog::on_fill_clicked()
{
	g_app.get_main_frame()->paint_obstacles();
}

VA(0x0060ea50, 0x19)
void t_obstacle_tool_options_dialog::set_brush_size(int size)
{
	m_brush_size_box.SetCurSel(size);
}

VA(0x0060ea70, 0x77)
void t_obstacle_tool_options_dialog::clear_document()
{
	if (m_document != NULL)
	{
		m_document->get_body().remove_viewer(*this);
		m_document = NULL;
	}
	update_fill_button();
}

VA(0x0060eaf0, 0xd8)
void t_obstacle_tool_options_dialog::set_document(t_campaign_doc& document)
{
	clear_document();
	m_document = &document;
	m_document->get_body().add_viewer(*this);
	update_fill_button();
}

VA(0x0060ebd0, 0x78)
void t_obstacle_tool_options_dialog::on_closing()
{
	clear_document();
}

VA(0x0060ec50, 0x43)
void t_obstacle_tool_options_dialog::on_obstacle_area_changed(int map_id)
{
	update_fill_button();
}

VA(0x0060eca0, 0x41)
void t_obstacle_tool_options_dialog::on_redo()
{
	update_fill_button();
}

// Evidence: folded with the equal function of on_redo.
void t_obstacle_tool_options_dialog::on_undo()
{
	update_fill_button();
}
