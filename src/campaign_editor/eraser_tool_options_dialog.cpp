#include "stdafx.h"

#include "eraser_tool_options_dialog.h"

#include "constructor_failure.h"
#include "resource.h"
// Evidence: the original has a copy of k_pi here and none of k_tile_size, which map_window.h
// brings. Another header may have brought it.
#include "screen_point.h"

void t_eraser_tool_options_dialog_client::on_brush_size_changed(t_eraser_tool_options_dialog& dialog, int size)
{
}

BEGIN_MESSAGE_MAP(t_eraser_tool_options_dialog, CDialog)
	ON_BN_CLICKED(IDC_SMALL_BRUSH, on_brush_size_clicked)
	ON_BN_CLICKED(IDC_MEDIUM_BRUSH, on_brush_size_clicked)
	ON_BN_CLICKED(IDC_LARGE_BRUSH, on_brush_size_clicked)
	ON_BN_CLICKED(IDC_EXTRA_LARGE_BRUSH, on_brush_size_clicked)
	ON_WM_DESTROY()
END_MESSAGE_MAP()

VA(0x005bf100, 0x1b1)
t_eraser_tool_options_dialog::t_eraser_tool_options_dialog(CWnd* parent, t_eraser_tool_options_dialog_client& client,
                                                           int brush_size)
	: m_client(client), m_brush_size(brush_size), m_initialized(false)
{
	create_dialog_template(IDD_TERRAIN_TOOL, "terrain_tool", m_dialog_template);
	if (!CreateIndirect(m_dialog_template.get(), parent))
		throw t_constructor_failure<t_eraser_tool_options_dialog>();
}

CSize t_eraser_tool_options_dialog::get_size() const
{
	CRect rect;

	GetWindowRect(&rect);
	return rect.Size();
}

VA(0x005bf4b0, 0x1f)
void t_eraser_tool_options_dialog::set_brush_size(int size)
{
	if (size == m_brush_size)
		return;
	m_brush_size = size;
	if (m_initialized)
		UpdateData(FALSE);
}

VA(0x005bf4d0, 0x3d)
void t_eraser_tool_options_dialog::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_TERRAIN_TYPE_LABEL, m_terrain_type_label);
	DDX_Control(pDX, IDC_TERRAIN_TYPE, m_terrain_type_box);
	DDX_Radio(pDX, IDC_SMALL_BRUSH, m_brush_size);
}

VA(0x005bf510, 0x29)
BOOL t_eraser_tool_options_dialog::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_terrain_type_label.EnableWindow(FALSE);
	m_terrain_type_box.EnableWindow(FALSE);
	m_initialized = true;
	return TRUE;
}

VA(0x005bf540, 0x21)
void t_eraser_tool_options_dialog::on_brush_size_clicked()
{
	int old_size = m_brush_size;

	UpdateData();
	if (m_brush_size != old_size)
		m_client.on_brush_size_changed(*this, m_brush_size);
}

void t_eraser_tool_options_dialog::OnOK()
{
}

void t_eraser_tool_options_dialog::OnCancel()
{
}

VA(0x005bf570, 0x9)
void t_eraser_tool_options_dialog::OnDestroy()
{
	m_initialized = false;
	CDialog::OnDestroy();
}
