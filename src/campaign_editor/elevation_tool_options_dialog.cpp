#include "stdafx.h"

#include "elevation_tool_options_dialog.h"

#include "constructor_failure.h"
#include "resource.h"

void t_elevation_tool_options_dialog_client::on_brush_size_changed(t_elevation_tool_options_dialog& dialog, i32 size)
{
}

void t_elevation_tool_options_dialog_client::on_max_distance_changed(t_elevation_tool_options_dialog& dialog, i32 distance)
{
}

t_elevation_tool_options_dialog_client::~t_elevation_tool_options_dialog_client()
{
}

BEGIN_MESSAGE_MAP(t_elevation_tool_options_dialog, CDialog)
	ON_WM_DESTROY()
	ON_WM_HSCROLL()
END_MESSAGE_MAP()

t_elevation_tool_options_dialog::t_elevation_tool_options_dialog(CWnd* parent,
                                                                 t_elevation_tool_options_dialog_client& client,
                                                                 i32 brush_size, i32 max_distance)
	: m_initialized(false), m_client(client), m_brush_size(brush_size), m_max_distance(max_distance)
{
	create_dialog_template(IDD_ELEVATION_TOOL, "elevation_tool", m_dialog_template);
	if (!CreateIndirect(m_dialog_template.get(), parent))
		throw t_constructor_failure<t_elevation_tool_options_dialog>();
}

CSize t_elevation_tool_options_dialog::get_size() const
{
	CRect rect;

	GetWindowRect(&rect);
	return rect.Size();
}

void t_elevation_tool_options_dialog::set_brush_size(i32 size)
{
	if (size == m_brush_size)
		return;
	m_brush_size = size;
	if (m_initialized)
		m_brush_size_slider.SetPos(size);
}

void t_elevation_tool_options_dialog::set_max_distance(i32 distance)
{
	if (distance == m_max_distance)
		return;
	m_max_distance = distance;
	if (m_initialized)
		m_distance_slider.SetPos(distance);
}

void t_elevation_tool_options_dialog::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_ELEVATION_DISTANCE, m_distance_slider);
	DDX_Control(pDX, IDC_ELEVATION_BRUSH_SIZE, m_brush_size_slider);
}

void t_elevation_tool_options_dialog::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
	if (static_cast<CWnd*>(pScrollBar) == &m_brush_size_slider)
	{
		i32 size = m_brush_size_slider.GetPos();

		if (size != m_brush_size)
		{
			m_brush_size = size;
			m_client.on_brush_size_changed(*this, size);
		}
	}
	else
	{
		i32 distance = m_distance_slider.GetPos();

		if (distance != m_max_distance)
		{
			m_max_distance = distance;
			m_client.on_max_distance_changed(*this, distance);
		}
	}
}

BOOL t_elevation_tool_options_dialog::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_brush_size_slider.SetRange(0, k_max_elevation_brush_size);
	m_brush_size_slider.SetPos(m_brush_size);
	m_distance_slider.SetRange(0, k_unlimited_elevation_distance);
	m_distance_slider.SetPos(m_max_distance);
	m_initialized = true;
	return TRUE;
}

void t_elevation_tool_options_dialog::OnOK()
{
}

void t_elevation_tool_options_dialog::OnCancel()
{
}

void t_elevation_tool_options_dialog::OnDestroy()
{
	m_initialized = false;
	CDialog::OnDestroy();
}
