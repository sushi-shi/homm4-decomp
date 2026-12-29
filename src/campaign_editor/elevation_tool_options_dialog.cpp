#include "stdafx.h"

#include "elevation_tool_options_dialog.h"

#include "constructor_failure.h"
#include "map_window.h"
#include "resource.h"

void t_elevation_tool_options_dialog_client::on_brush_size_changed(t_elevation_tool_options_dialog& dialog, int size)
{
}

void t_elevation_tool_options_dialog_client::on_maximum_distance_changed(t_elevation_tool_options_dialog& dialog, int distance)
{
}

VA(0x005bd940, 0x7)
t_elevation_tool_options_dialog_client::~t_elevation_tool_options_dialog_client()
{
}

BEGIN_MESSAGE_MAP(t_elevation_tool_options_dialog, CDialog)
	ON_WM_DESTROY()
	ON_WM_HSCROLL()
END_MESSAGE_MAP()

VA(0x005bd980, 0x1c3)
t_elevation_tool_options_dialog::t_elevation_tool_options_dialog(CWnd* parent,
                                                                 t_elevation_tool_options_dialog_client& client,
                                                                 int brush_size, int maximum_distance)
	: m_initialized(false), m_client(client), m_brush_size(brush_size), m_maximum_distance(maximum_distance)
{
	create_dialog_template(IDD_ELEVATION_TOOL, "elevation_tool", m_template);
	if (!CreateIndirect(m_template.get(), parent))
		throw t_constructor_failure<t_elevation_tool_options_dialog>();
}

CSize t_elevation_tool_options_dialog::get_size() const
{
	CRect rect;

	GetWindowRect(&rect);
	return rect.Size();
}

VA(0x005bdd60, 0x36)
void t_elevation_tool_options_dialog::set_brush_size(int size)
{
	if (size == m_brush_size)
		return;
	m_brush_size = size;
	if (m_initialized)
		m_brush_size_slider.SetPos(size);
}

VA(0x005bdda0, 0x33)
void t_elevation_tool_options_dialog::set_maximum_distance(int distance)
{
	if (distance == m_maximum_distance)
		return;
	m_maximum_distance = distance;
	if (m_initialized)
		m_distance_slider.SetPos(distance);
}

VA(0x005bdde0, 0x2e)
void t_elevation_tool_options_dialog::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_ELEVATION_DISTANCE, m_distance_slider);
	DDX_Control(pDX, IDC_ELEVATION_BRUSH_SIZE, m_brush_size_slider);
}

VA(0x005bde10, 0x6e)
void t_elevation_tool_options_dialog::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
	if (static_cast<CWnd*>(pScrollBar) == &m_brush_size_slider)
	{
		int size = m_brush_size_slider.GetPos();

		if (size != m_brush_size)
		{
			m_brush_size = size;
			m_client.on_brush_size_changed(*this, size);
		}
	}
	else
	{
		int distance = m_distance_slider.GetPos();

		if (distance != m_maximum_distance)
		{
			m_maximum_distance = distance;
			m_client.on_maximum_distance_changed(*this, distance);
		}
	}
}

VA(0x005bde80, 0x68)
BOOL t_elevation_tool_options_dialog::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_brush_size_slider.SetRange(0, k_maximum_elevation_brush_size);
	m_brush_size_slider.SetPos(m_brush_size);
	m_distance_slider.SetRange(0, k_unlimited_elevation_distance);
	m_distance_slider.SetPos(m_maximum_distance);
	m_initialized = true;
	return TRUE;
}

void t_elevation_tool_options_dialog::OnOK()
{
}

void t_elevation_tool_options_dialog::OnCancel()
{
}

VA(0x005bdef0, 0xc)
void t_elevation_tool_options_dialog::OnDestroy()
{
	m_initialized = false;
	CDialog::OnDestroy();
}
