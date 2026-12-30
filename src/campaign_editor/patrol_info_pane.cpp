#include "stdafx.h"

#include "patrol_info_pane.h"

#include "campaign_editor_strings.h"
#include "constructor_failure.h"
#include "editor_patroller.h"
#include "format_string.h"
#include "mfc_control_item_insert_failure.h"
#include "patrol_radius.h"
#include "resource.h"

namespace
{
	inline int get_max_radius(int type)
	{
		return type == t_editor_patrol_info::k_type_guard ? k_max_guard_radius : k_unlimited_patrol_radius;
	}

	// The slider has one place more than there are radii, for the one without a limit.
	inline int get_slider_position(int radius)
	{
		return radius == k_unlimited_patrol_radius ? k_max_wander_radius + 1 : radius;
	}

	inline int get_radius(int slider_position)
	{
		if (slider_position >= k_min_patrol_radius && slider_position <= k_max_wander_radius)
			return slider_position;
		return k_unlimited_patrol_radius;
	}

	VA(0x00615c50, 0x161)
	std::string get_radius_text(int radius)
	{
		if (radius == k_unlimited_patrol_radius)
			return k_unlimited_str;
		return format_string("%i", radius);
	}
}

BEGIN_MESSAGE_MAP(t_patrol_info_pane, CDialog)
	ON_BN_CLICKED(IDC_CUSTOM_PATROL, on_custom_patrol_clicked)
	ON_BN_CLICKED(IDC_PATROL_GUARD, on_type_clicked)
	ON_BN_CLICKED(IDC_PATROL_WANDER, on_type_clicked)
	ON_WM_HSCROLL()
END_MESSAGE_MAP()

VA(0x00615dd0, 0x254)
t_patrol_info_pane::t_patrol_info_pane(CWnd* parent, t_editor_patroller& patroller)
	: m_patroller(patroller)
{
	create_dialog_template(IDD_PATROL_INFO, "patrol_info_pane", m_dialog_template);
	if (!CreateIndirect(m_dialog_template.get(), parent))
		throw t_constructor_failure<t_patrol_info_pane>();
}

inline void t_patrol_info_pane::enable_controls(bool enable)
{
	m_type_label.EnableWindow(enable);
	m_guard_button.EnableWindow(enable);
	m_wander_button.EnableWindow(enable);
	m_radius_label.EnableWindow(enable);
	m_radius_slider.EnableWindow(enable);
	m_radius_text.EnableWindow(enable);
	m_min_radius_text.EnableWindow(enable);
	m_max_radius_text.EnableWindow(enable);
}

inline void t_patrol_info_pane::show_radius(bool show)
{
	int command = show ? SW_SHOW : SW_HIDE;

	m_radius_label.ShowWindow(command);
	m_radius_slider.ShowWindow(command);
	m_radius_text.ShowWindow(command);
	m_max_radius_text.ShowWindow(command);
	m_min_radius_text.ShowWindow(command);
}

VA(0x00616290, 0xb2)
bool t_patrol_info_pane::apply()
{
	bool                                changed = false;
	std::auto_ptr<t_editor_patrol_info> new_info = get_patrol_info();
	t_editor_patrol_info const*         info = new_info.get();
	t_editor_patrol_info const*         old_info = m_patroller.get_patrol_info();

	if ((info != NULL) != (old_info != NULL) ||
	    (info != NULL && (info->get_type() != old_info->get_type() || info->get_radius() != old_info->get_radius())))
	{
		changed = true;
		m_patroller.set_patrol_info(new_info);
	}
	return changed;
}

VA(0x00616350, 0xbe)
void t_patrol_info_pane::DoDataExchange(CDataExchange* pDX)
{
	DDX_Control(pDX, IDC_CUSTOM_PATROL, m_custom_button);
	DDX_Control(pDX, IDC_PATROL_TYPE_LABEL, m_type_label);
	DDX_Radio(pDX, IDC_PATROL_GUARD, m_type);
	DDX_Control(pDX, IDC_PATROL_GUARD, m_guard_button);
	DDX_Control(pDX, IDC_PATROL_WANDER, m_wander_button);
	DDX_Control(pDX, IDC_PATROL_RADIUS_LABEL, m_radius_label);
	DDX_Control(pDX, IDC_PATROL_RADIUS_SLIDER, m_radius_slider);
	DDX_Control(pDX, IDC_PATROL_RADIUS, m_radius_text);
	DDX_Control(pDX, IDC_PATROL_MAX_RADIUS, m_max_radius_text);
	DDX_Control(pDX, IDC_PATROL_MIN_RADIUS, m_min_radius_text);
}

VA(0x00616410, 0x40)
BOOL t_patrol_info_pane::OnInitDialog()
{
	t_editor_patrol_info const* info = m_patroller.get_patrol_info();

	if (info != NULL)
	{
		m_is_custom = true;
		m_type = info->get_type();
	}
	else
	{
		m_is_custom = false;
		m_type = k_no_type;
	}

	BOOL result = CDialog::OnInitDialog();

	update_controls();
	return result;
}

VA(0x00616450, 0x27c)
void t_patrol_info_pane::on_custom_patrol_clicked()
{
	m_is_custom = !m_is_custom;
	m_custom_button.SetCheck(m_is_custom);
	if (m_is_custom)
	{
		enable_controls(true);
		m_type = t_editor_patrol_info::k_type_guard;
		set_window_text(m_radius_text, get_radius_text(k_max_guard_radius));
	}
	else
	{
		m_type = k_no_type;
		m_radius_slider.SetRange(k_min_patrol_radius, k_max_guard_radius);
		m_radius_slider.SetPos(k_max_guard_radius);
		m_radius_slider.Invalidate();
		set_window_text(m_radius_text, std::string());
		set_window_text(m_max_radius_text, get_radius_text(k_max_guard_radius));
		enable_controls(false);
		show_radius(false);
	}
	UpdateData(FALSE);
}

VA(0x006166d0, 0x132)
void t_patrol_info_pane::on_type_clicked()
{
	UpdateData();

	int max_radius = get_max_radius(m_type);
	int position = get_slider_position(max_radius);

	m_radius_slider.SetRange(k_min_patrol_radius, position);
	m_radius_slider.SetPos(position);
	m_radius_slider.Invalidate();

	std::string text = get_radius_text(max_radius);

	set_window_text(m_radius_text, text);
	set_window_text(m_max_radius_text, text);

	show_radius(m_type != t_editor_patrol_info::k_type_guard);
}

VA(0x00616810, 0xa4)
void t_patrol_info_pane::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
	int radius = get_radius(m_radius_slider.GetPos());

	set_window_text(m_radius_text, get_radius_text(radius));
}

VA(0x006168c0, 0xac)
std::auto_ptr<t_editor_patrol_info> t_patrol_info_pane::get_patrol_info() const
{
	std::auto_ptr<t_editor_patrol_info> result;

	if (m_is_custom)
	{
		int radius = get_radius(m_radius_slider.GetPos());

		result = std::auto_ptr<t_editor_patrol_info>(
		    new t_editor_patrol_info(static_cast<t_editor_patrol_info::t_type>(m_type), radius));
	}
	return result;
}

VA(0x00616970, 0x282)
void t_patrol_info_pane::update_controls()
{
	m_custom_button.SetCheck(m_is_custom);

	t_editor_patrol_info::t_type type;
	int                          radius;

	if (m_is_custom)
	{
		t_editor_patrol_info const* info = m_patroller.get_patrol_info();

		type = info->get_type();
		radius = info->get_radius();
	}
	else
	{
		type = t_editor_patrol_info::k_type_guard;
		radius = k_max_wander_radius;
	}

	int max_radius = get_max_radius(type);

	m_radius_slider.SetRange(k_min_patrol_radius, get_slider_position(max_radius));
	set_window_text(m_min_radius_text, get_radius_text(k_min_patrol_radius));
	set_window_text(m_max_radius_text, get_radius_text(max_radius));
	m_radius_slider.SetPos(get_slider_position(radius));
	m_radius_slider.Invalidate();
	if (m_is_custom)
		set_window_text(m_radius_text, get_radius_text(radius));
	else
	{
		set_window_text(m_radius_text, std::string());
		enable_controls(false);
	}
	if (type == t_editor_patrol_info::k_type_guard)
		show_radius(false);
}
