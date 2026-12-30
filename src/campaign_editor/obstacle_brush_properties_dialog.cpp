#include "stdafx.h"

#include "obstacle_brush_properties_dialog.h"

#include <iterator>
#include <limits.h>
#include <stdlib.h>
#include <string>

#include "adv_object_palette_metagroup_window.h"
#include "campaign_editor.h"
#include "campaign_editor_strings.h"
#include "constructor_failure.h"
#include "enter_string.h"
#include "format_string.h"
#include "main_frame.h"
#include "mfc_control_item_insert_failure.h"
#include "obstacle_brush_layer_window.h"
#include "replace_keywords.h"
#include "resource.h"

namespace
{

typedef t_obstacle_paint_brush::t_layer_list t_layer_list;

inline t_layer_list::iterator get_position(t_layer_list& layers, int index)
{
	t_layer_list::iterator result = layers.begin();

	std::advance(result, index);
	return result;
}

}

VA(0x006082a0, 0x2f3)
t_obstacle_brush_properties_dialog::t_obstacle_brush_properties_dialog(CWnd* parent, t_obstacle_paint_brush& brush)
	: m_layer(NULL), m_brush(brush), m_copy(brush)
{
	m_name = m_copy.get_name().c_str();
	m_description = m_copy.get_description().c_str();
	create_dialog_template(IDD_OBSTACLE_BRUSH_PROPERTIES, "obstacle_brush_properties_dialog", m_dialog_template);
	if (!InitModalIndirect(m_dialog_template.get(), parent))
		throw t_constructor_failure<t_obstacle_brush_properties_dialog>();
}

VA(0x00608720, 0x1c3)
t_obstacle_brush_properties_dialog::~t_obstacle_brush_properties_dialog()
{
}

VA(0x006088f0, 0xee)
void t_obstacle_brush_properties_dialog::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_MOVE_LAYER, m_move_button);
	DDX_Control(pDX, IDC_OBSTACLE_BRUSH_LAYERS, m_layer_list);
	DDX_Control(pDX, IDC_EXTEND_PAST_OUTER, m_extend_past_outer_button);
	DDX_Control(pDX, IDC_OUTER_EXTENSION, m_outer_extension_edit);
	DDX_Control(pDX, IDC_OUTER_EXTENSION_SPIN, m_outer_extension_spin);
	DDX_Control(pDX, IDC_DELETE_LAYER, m_delete_button);
	DDX_Control(pDX, IDC_LAYER_FILL_FACTOR_SPIN, m_fill_factor_spin);
	DDX_Control(pDX, IDC_LAYER_WIDTH_SPIN, m_width_spin);
	DDX_Control(pDX, IDC_LAYER_WIDTH, m_width_edit);
	DDX_Text(pDX, IDC_OBSTACLE_BRUSH_NAME, m_name);
	DDX_Text(pDX, IDC_OBSTACLE_BRUSH_DESCRIPTION, m_description);
	DDX_Text(pDX, IDC_LAYER_FILL_FACTOR, m_fill_factor);
	DDX_Text(pDX, IDC_LAYER_WIDTH, m_width);
}

BEGIN_MESSAGE_MAP(t_obstacle_brush_properties_dialog, CDialog)
	ON_CBN_SELCHANGE(IDC_OBSTACLE_BRUSH_LAYERS, on_layer_selected)
	ON_BN_CLICKED(IDC_EXTEND_PAST_OUTER, on_extend_past_outer_clicked)
	ON_BN_CLICKED(IDC_DELETE_LAYER, on_delete_layer_clicked)
	ON_BN_CLICKED(IDC_ADD_LAYER, on_add_layer_clicked)
	ON_BN_CLICKED(IDC_MOVE_LAYER, on_move_layer_clicked)
END_MESSAGE_MAP()

VA(0x006089f0, 0x26b)
BOOL t_obstacle_brush_properties_dialog::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_fill_factor_spin.SetRange32(0, 100);
	m_width_spin.SetRange32(1, SHRT_MAX);
	m_outer_extension_spin.SetRange32(1, UCHAR_MAX);
	fill_layer_list();
	select_item(m_layer_list, 0);
	m_layer = &m_copy.get_layers().front();
	m_layer_index = 0;
	show_layer();

	t_adv_object_palette_metagroup& metagroup = g_app.get_main_frame()->get_adv_object_palette_metagroup();

	m_palettes_window.reset(new t_adv_object_palette_metagroup_window(this, metagroup));
	replace_dlg_item(*this, IDC_PALETTES_PANE, *m_palettes_window);
	enable_controls();
	return TRUE;
}

VA(0x00608c60, 0x286)
void t_obstacle_brush_properties_dialog::OnOK()
{
	if (!save_layer())
		return;
	UpdateData();

	CString name = m_name;

	name.TrimLeft();
	name.TrimRight();
	if (name.IsEmpty())
	{
		MessageBox(k_brush_not_named_error.c_str(), NULL, MB_ICONERROR);
		return;
	}
	m_copy.set_name(std::string(m_name));
	m_copy.set_description(std::string(m_description));
	m_brush = m_copy;
	EndDialog(IDOK);
}

VA(0x00608ef0, 0x91)
void t_obstacle_brush_properties_dialog::on_layer_selected()
{
	int index = m_layer_list.GetItemData(m_layer_list.GetCurSel());

	if (index == m_layer_index)
		return;
	if (!save_layer())
	{
		select_item(m_layer_list, m_layer_index);
		return;
	}
	m_layer_index = index;
	m_layer = &*get_position(m_copy.get_layers(), m_layer_index);
	show_layer();
}

VA(0x00608f90, 0x81)
void t_obstacle_brush_properties_dialog::on_extend_past_outer_clicked()
{
	enable_controls();
}

VA(0x00609020, 0xab)
void t_obstacle_brush_properties_dialog::on_delete_layer_clicked()
{
	if (m_copy.get_layers().size() == 1)
		return;

	m_copy.erase_layer(get_position(m_copy.get_layers(), m_layer_index));
	if (m_layer_index == m_copy.get_layers().size())
		m_layer_index--;
	fill_layer_list();
	select_item(m_layer_list, m_layer_index);
	m_layer = &*get_position(m_copy.get_layers(), m_layer_index);
	show_layer();
}

VA(0x006090d0, 0x75)
void t_obstacle_brush_properties_dialog::on_add_layer_clicked()
{
	if (!save_layer())
		return;

	int                    index = m_layer_index + 1;
	t_layer_list::iterator position = get_position(m_copy.get_layers(), index);

	m_copy.add_layer(position);
	fill_layer_list();
	select_item(m_layer_list, index);
	m_layer = &*--position;
	m_layer_index = index;
	show_layer();
}

VA(0x00609150, 0x23a)
void t_obstacle_brush_properties_dialog::on_move_layer_clicked()
{
	if (!save_layer())
		return;

	std::string prompt = replace_keywords(k_move_layer_text, "%old_number", format_string("%d", m_layer_index + 1));
	int         number = m_layer_index + 1;

	if (!enter_number(this, number, k_move_layer_title, prompt, 1, m_copy.get_layers().size()))
		return;
	number--;
	if (number == m_layer_index)
		return;
	m_copy.move_layer(m_layer_index, number);
	m_layer_index = number;
	m_layer = &*get_position(m_copy.get_layers(), m_layer_index);
	show_layer();
	select_item(m_layer_list, m_layer_index);
}

// The buttons and fields that make sense for the layer that is shown. The last layer has no width,
// it takes what is left.
void t_obstacle_brush_properties_dialog::enable_controls()
{
	m_outer_extension_edit.EnableWindow(m_extend_past_outer_button.GetCheck());

	int count = m_copy.get_layers().size();

	m_move_button.EnableWindow(count > 1);
	m_delete_button.EnableWindow(count > 1);
	m_width_edit.EnableWindow(m_layer_index < count - 1);
	m_width_spin.EnableWindow(m_layer_index < count - 1);
}

VA(0x00609390, 0x199)
void t_obstacle_brush_properties_dialog::fill_layer_list()
{
	m_layer_list.ResetContent();

	int count = m_copy.get_layers().size();

	for (int i = 0; i < count; i++)
		insert_item(m_layer_list,
		            replace_keywords(k_obstacle_paint_brush_layer_name, "%number", format_string("%d", i + 1)), i);
}

VA(0x00609530, 0x1c2)
bool t_obstacle_brush_properties_dialog::save_layer()
{
	UpdateData();

	int fill_factor = atoi(m_fill_factor);

	if (fill_factor > 100 || fill_factor < 0)
	{
		MessageBox(k_brush_layer_fill_factor_range_error.c_str(), NULL, MB_ICONERROR);
		return false;
	}

	int width = atoi(m_width);

	if (width <= 0)
	{
		MessageBox(k_brush_layer_depth_range_error.c_str(), NULL, MB_ICONERROR);
		return false;
	}
	// The spin control stops at SHRT_MAX. A typed width can use the full unsigned range.
	if (width > USHRT_MAX)
		width = USHRT_MAX;

	int outer_extension = 0;

	if (m_extend_past_outer_button.GetCheck() != BST_UNCHECKED)
	{
		CString text;

		m_outer_extension_edit.GetWindowText(text);
		outer_extension = atoi(text);
		if (outer_extension <= 0)
		{
			MessageBox(k_brush_layer_extend_amount_range_error.c_str(), NULL, MB_ICONERROR);
			return false;
		}
		if (outer_extension > UCHAR_MAX)
			outer_extension = UCHAR_MAX;
	}
	m_layer->set_width(width);
	m_layer->set_fill_factor(fill_factor);
	m_layer->set_outer_extension(outer_extension);
	return true;
}

// Chosen for the match, not proven: the scope of the placeholder and its rectangle.
VA(0x00609700, 0x2b3)
void t_obstacle_brush_properties_dialog::show_layer()
{
	m_layer_window.reset(new t_obstacle_brush_layer_window(this, *m_layer));
	{
		// The placeholder stays, because each layer has a window of its own.
		CWnd* placeholder = GetDlgItem(IDC_LAYER_PANE);
		CRect rect;

		placeholder->GetWindowRect(&rect);
		ScreenToClient(&rect);
		m_layer_window->SetWindowPos(placeholder, rect.left, rect.top, rect.Width(), rect.Height(), 0);
	}
	m_fill_factor = format_string("%d", m_layer->get_fill_factor()).c_str();
	m_width = format_string("%d", m_layer->get_width()).c_str();

	unsigned char outer_extension = m_layer->get_outer_extension();

	m_extend_past_outer_button.SetCheck(outer_extension > 0);
	if (outer_extension == 0)
		outer_extension = 1;
	m_outer_extension_edit.SetWindowText(format_string("%d", outer_extension).c_str());
	UpdateData(FALSE);
	enable_controls();
}
