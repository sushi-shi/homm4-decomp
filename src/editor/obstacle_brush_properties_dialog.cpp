#include "precompiled.h"

#include "obstacle_brush_properties_dialog.h"

#include <iterator>
#include <limits.h>
#include <cstdlib>
#include <string>

#include "campaign_editor_strings.h"
#include "editor_layout.h"
#include "format_string.h"
#include "prompt.h"
#include "replace_keywords.h"

namespace
{

using namespace dialogs;

typedef t_obstacle_paint_brush::t_layer_list t_layer_list;

inline t_layer_list::iterator get_position(t_layer_list& layers, i32 index)
{
	t_layer_list::iterator result = layers.begin();

	std::advance(result, index);
	return result;
}

// Where a placeholder of the template is, the window comes.
void replace_dlg_item(dialogs::Dialog& dialog, i32 id, dialogs::Dialog& window)
{
	auto& placeholder = dialog.control(id);

	window.create(dialog);
	window.setRect(placeholder.rect());
	window.placeAfter(placeholder);
	window.show();
	window.onSize();
}

}

namespace editor
{

t_obstacle_brush_properties_dialog::t_obstacle_brush_properties_dialog(t_obstacle_paint_brush&         brush,
                                                                               t_adv_object_palette_metagroup& metagroup)
	: Dialog(IDD_OBSTACLE_BRUSH_PROPERTIES), m_layer(nullptr), m_metagroup(metagroup), m_brush(brush), m_copy(brush)
{
	m_name = m_copy.get_name();
	m_description = m_copy.get_description();
	translate_dialog(*this);
	bindText(IDC_OBSTACLE_BRUSH_NAME, m_name);
	bindText(IDC_OBSTACLE_BRUSH_DESCRIPTION, m_description);
	bindText(IDC_LAYER_FILL_FACTOR, m_fill_factor);
	bindText(IDC_LAYER_WIDTH, m_width);
	onSelect(IDC_OBSTACLE_BRUSH_LAYERS, &t_obstacle_brush_properties_dialog::on_layer_selected);
	onClick(IDC_EXTEND_PAST_OUTER, &t_obstacle_brush_properties_dialog::on_extend_past_outer_clicked);
	onClick(IDC_DELETE_LAYER, &t_obstacle_brush_properties_dialog::on_delete_layer_clicked);
	onClick(IDC_ADD_LAYER, &t_obstacle_brush_properties_dialog::on_add_layer_clicked);
	onClick(IDC_MOVE_LAYER, &t_obstacle_brush_properties_dialog::on_move_layer_clicked);
}

void t_obstacle_brush_properties_dialog::onInit()
{
	Dialog::onInit();
	get<Spin>(IDC_LAYER_FILL_FACTOR_SPIN).setRange(0, 100);
	get<Spin>(IDC_LAYER_WIDTH_SPIN).setRange(1, SHRT_MAX);
	get<Spin>(IDC_OUTER_EXTENSION_SPIN).setRange(1, UCHAR_MAX);
	fill_layer_list();
	get<Combo>(IDC_OBSTACLE_BRUSH_LAYERS).select(0);
	m_layer = &m_copy.get_layers().front();
	m_layer_index = 0;
	show_layer();

	m_palettes_window.reset(new t_adv_object_palette_metagroup_window(m_metagroup, kFrame));
	replace_dlg_item(*this, IDC_PALETTES_PANE, *m_palettes_window);
	enable_controls();
}

void t_obstacle_brush_properties_dialog::onOK()
{
	if (!save_layer())
		return;
	takeValues();

	// A name of blanks is none.
	if (m_name.find_first_not_of(" \t\n\v\f\r") == std::string::npos)
	{
		messageBox(k_brush_not_named_error, text(), Buttons::OK, Sign::Error);
		return;
	}
	m_copy.set_name(m_name);
	std::erase(m_description, '\r');
	m_copy.set_description(m_description);
	m_brush = m_copy;
	close(IDOK);
}

void t_obstacle_brush_properties_dialog::on_layer_selected()
{
	i32 index = get<Combo>(IDC_OBSTACLE_BRUSH_LAYERS).selectedData(m_layer_index);

	if (index == m_layer_index)
		return;
	if (!save_layer())
	{
		get<Combo>(IDC_OBSTACLE_BRUSH_LAYERS).select(m_layer_index);
		return;
	}
	m_layer_index = index;
	m_layer = &*get_position(m_copy.get_layers(), m_layer_index);
	show_layer();
}

void t_obstacle_brush_properties_dialog::on_extend_past_outer_clicked()
{
	enable_controls();
}

void t_obstacle_brush_properties_dialog::on_delete_layer_clicked()
{
	if (m_copy.get_layers().size() == 1)
		return;

	m_copy.erase_layer(get_position(m_copy.get_layers(), m_layer_index));
	if (m_layer_index == m_copy.get_layers().size())
		m_layer_index--;
	fill_layer_list();
	get<Combo>(IDC_OBSTACLE_BRUSH_LAYERS).select(m_layer_index);
	m_layer = &*get_position(m_copy.get_layers(), m_layer_index);
	show_layer();
}

void t_obstacle_brush_properties_dialog::on_add_layer_clicked()
{
	if (!save_layer())
		return;

	i32                    index = m_layer_index + 1;
	t_layer_list::iterator position = get_position(m_copy.get_layers(), index);

	m_copy.add_layer(position);
	fill_layer_list();
	get<Combo>(IDC_OBSTACLE_BRUSH_LAYERS).select(index);
	m_layer = &*--position;
	m_layer_index = index;
	show_layer();
}

void t_obstacle_brush_properties_dialog::on_move_layer_clicked()
{
	if (!save_layer())
		return;

	std::string prompt = replace_keywords(k_move_layer_text, "%old_number", format_string("%d", m_layer_index + 1));
	i32         number = m_layer_index + 1;

	if (!enter_number(number, k_move_layer_title, prompt, 1, m_copy.get_layers().size()))
		return;
	number--;
	if (number == m_layer_index)
		return;
	m_copy.move_layer(m_layer_index, number);
	m_layer_index = number;
	m_layer = &*get_position(m_copy.get_layers(), m_layer_index);
	show_layer();
	get<Combo>(IDC_OBSTACLE_BRUSH_LAYERS).select(m_layer_index);
}

// The buttons and fields that make sense for the layer that is shown. The last layer has no width,
// it takes what is left.
void t_obstacle_brush_properties_dialog::enable_controls()
{
	control(IDC_OUTER_EXTENSION).enable(get<Button>(IDC_EXTEND_PAST_OUTER).check() != 0);

	i32 count = m_copy.get_layers().size();

	control(IDC_MOVE_LAYER).enable(count > 1);
	control(IDC_DELETE_LAYER).enable(count > 1);
	control(IDC_LAYER_WIDTH).enable(m_layer_index < count - 1);
	control(IDC_LAYER_WIDTH_SPIN).enable(m_layer_index < count - 1);
}

void t_obstacle_brush_properties_dialog::fill_layer_list()
{
	auto& layer_list = get<Combo>(IDC_OBSTACLE_BRUSH_LAYERS);

	layer_list.clear();

	i32 count = m_copy.get_layers().size();

	for (i32 i = 0; i < count; i++)
		layer_list.setItemData(
			layer_list.add(replace_keywords(k_obstacle_paint_brush_layer_name, "%number", format_string("%d", i + 1))), i);
}

bool t_obstacle_brush_properties_dialog::save_layer()
{
	takeValues();

	i32 fill_factor = atoi(m_fill_factor.c_str());

	if (fill_factor > 100 || fill_factor < 0)
	{
		messageBox(k_brush_layer_fill_factor_range_error, text(), Buttons::OK, Sign::Error);
		return false;
	}

	i32 width = atoi(m_width.c_str());

	if (width <= 0)
	{
		messageBox(k_brush_layer_depth_range_error, text(), Buttons::OK, Sign::Error);
		return false;
	}
	// The spin control stops at SHRT_MAX. A typed width can use the full unsigned range.
	if (width > USHRT_MAX)
		width = USHRT_MAX;

	i32 outer_extension = 0;

	if (get<Button>(IDC_EXTEND_PAST_OUTER).check() != 0)
	{
		outer_extension = atoi(control(IDC_OUTER_EXTENSION).text().c_str());
		if (outer_extension <= 0)
		{
			messageBox(k_brush_layer_extend_amount_range_error, text(), Buttons::OK, Sign::Error);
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

// The placeholder stays, because each layer has a window of its own.
void t_obstacle_brush_properties_dialog::show_layer()
{
	m_layer_window.reset();
	m_layer_window.reset(new t_canvas_panel<t_obstacle_brush_layer_window>(*m_layer));
	replace_dlg_item(*this, IDC_LAYER_PANE, *m_layer_window);
	m_fill_factor = format_string("%d", m_layer->get_fill_factor());
	m_width = format_string("%d", m_layer->get_width());

	u8 outer_extension = m_layer->get_outer_extension();

	get<Button>(IDC_EXTEND_PAST_OUTER).setCheck(outer_extension > 0);
	if (outer_extension == 0)
		outer_extension = 1;
	control(IDC_OUTER_EXTENSION).setText(format_string("%d", outer_extension));
	showValues();
	enable_controls();
}

}
