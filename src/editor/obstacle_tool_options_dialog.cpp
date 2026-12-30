#include "precompiled.h"

#include "obstacle_tool_options_dialog.h"

#include <iterator>

#include "campaign_editor_strings.h"
#include "editor_layout.h"
#include "expansion_version.h"
#include "installed_expansion.h"
#include "obstacle_paint_brush_list.h"

namespace
{
	using namespace dialogs;

	t_external_string const* k_brush_size_names[] = {&k_brush_size_small_str, &k_brush_size_medium_str,
	                                                 &k_brush_size_large_str, &k_brush_size_extra_large_str};

	struct t_button_words
	{
		i32         id;
		char const* text;
	};

	t_button_words const k_button_words[] = { { IDC_FILL_OBSTACLE_AREA, "Fill" }, { IDC_OBSTACLE_BRUSH_INFO, "Info" },
	                                          { IDC_PAINT_OBSTACLE_AREA, "Mark" }, { IDC_ERASE_OBSTACLE_AREA, "Clear" } };
}

namespace editor
{

t_obstacle_tool_options_dialog::t_obstacle_tool_options_dialog(t_obstacle_tool_options_dialog_client& client)
	: Dialog(IDD_OBSTACLE_TOOL), m_client(client)
{
	translate_dialog(*this);
	onSelect(IDC_OBSTACLE_BRUSH, &t_obstacle_tool_options_dialog::on_brush_selected);
	onSelect(IDC_OBSTACLE_BRUSH_SIZE, &t_obstacle_tool_options_dialog::on_brush_size_selected);
	onClick(IDC_PAINT_OBSTACLE_AREA, &t_obstacle_tool_options_dialog::on_paint_clicked);
	onClick(IDC_ERASE_OBSTACLE_AREA, &t_obstacle_tool_options_dialog::on_erase_clicked);
	onClick(IDC_OBSTACLE_BRUSH_INFO, &t_obstacle_tool_options_dialog::on_info_clicked);
	onClick(IDC_FILL_OBSTACLE_AREA, &t_obstacle_tool_options_dialog::on_fill_clicked);
}

// The buttons of the template are as large as the pictures. Words need more room:
//
//     [#]  (i)  [+][-]       [Fill] [Info] [Mark] [Clear]
void t_obstacle_tool_options_dialog::set_pictures(std::vector<Image> pictures)
{
	i32 x = 0;

	for (size_t i = 0; i < std::size(k_button_words); ++i)
	{
		auto& button = get<Button>(k_button_words[i].id);

		if (i < pictures.size() && !pictures[i].pixels.empty())
			button.setImage(std::move(pictures[i]));
		else
		{
			button.setText(k_button_words[i].text);
			button.setRect({ x, 50, 48, 30 });
		}
		x += 50;
	}
}

void t_obstacle_tool_options_dialog::onInit()
{
	Dialog::onInit();
	for (auto const* name : k_brush_size_names)
		get<Combo>(IDC_OBSTACLE_BRUSH_SIZE).add(*name);
	get<Combo>(IDC_OBSTACLE_BRUSH_SIZE).select(1);
	get<Button>(IDC_PAINT_OBSTACLE_AREA).setCheck(1);
	fill_brush_box();
}

inline t_obstacle_paint_brush const* t_obstacle_tool_options_dialog::get_selected_brush() const
{
	i32 index = get<Combo>(IDC_OBSTACLE_BRUSH).selected();

	if (index >= 0 && index < g_obstacle_paint_brushes.size())
	{
		t_obstacle_paint_brush_list::iterator brush = g_obstacle_paint_brushes.begin();

		std::advance(brush, index);
		return &*brush;
	}
	return nullptr;
}

// In the original the line that says that there are no brushes counts as a brush here, with an address behind the list.
void t_obstacle_tool_options_dialog::on_brush_selected()
{
	m_client.set_obstacle_brush(get_selected_brush());
}

void t_obstacle_tool_options_dialog::on_paint_clicked()
{
	m_client.set_obstacle_brush_erases(false);
	get<Button>(IDC_PAINT_OBSTACLE_AREA).setCheck(1);
	get<Button>(IDC_ERASE_OBSTACLE_AREA).setCheck(0);
}

void t_obstacle_tool_options_dialog::on_erase_clicked()
{
	m_client.set_obstacle_brush_erases(true);
	get<Button>(IDC_PAINT_OBSTACLE_AREA).setCheck(0);
	get<Button>(IDC_ERASE_OBSTACLE_AREA).setCheck(1);
}

void t_obstacle_tool_options_dialog::on_info_clicked()
{
	t_obstacle_paint_brush const* brush = get_selected_brush();

	if (brush != nullptr)
		messageBox(brush->get_description(), brush->get_name());
}

void t_obstacle_tool_options_dialog::on_brush_size_selected()
{
	m_client.set_brush_size(get<Combo>(IDC_OBSTACLE_BRUSH_SIZE).selected());
}

void t_obstacle_tool_options_dialog::update_fill_button()
{
	control(IDC_FILL_OBSTACLE_AREA).enable(g_obstacle_paint_brushes.size() != 0 && m_client.can_paint_obstacles());
}

void t_obstacle_tool_options_dialog::fill_brush_box()
{
	auto& brush_box = get<Combo>(IDC_OBSTACLE_BRUSH);
	bool  has_brushes = g_obstacle_paint_brushes.size() != 0 && get_installed_expansion() >= k_winds_of_war;

	if (!has_brushes)
	{
		brush_box.clear();
		brush_box.select(brush_box.add(k_no_obstacle_brushes_str));
	}
	else
	{
		std::string old_name;
		i32         old_index = brush_box.selected();

		if (old_index >= 0)
			old_name = brush_box.itemText(old_index);
		brush_box.clear();

		bool is_found = false;

		for (t_obstacle_paint_brush_list::iterator brush = g_obstacle_paint_brushes.begin();
       brush != g_obstacle_paint_brushes.end(); ++brush)
		{
			i32 index = brush_box.add(brush->get_name());

			if (brush->get_name() == old_name)
			{
				brush_box.select(index);
				is_found = true;
			}
		}
		if (!is_found)
			brush_box.select(0);
	}
	for (i32 id : { IDC_OBSTACLE_BRUSH, IDC_OBSTACLE_BRUSH_SIZE, IDC_PAINT_OBSTACLE_AREA, IDC_ERASE_OBSTACLE_AREA,
	                IDC_OBSTACLE_BRUSH_INFO })
		control(id).enable(has_brushes);
	update_fill_button();
}

void t_obstacle_tool_options_dialog::refresh_brushes()
{
	fill_brush_box();
	on_brush_selected();
}

void t_obstacle_tool_options_dialog::on_fill_clicked()
{
	m_client.paint_obstacles();
}

void t_obstacle_tool_options_dialog::set_brush_size(i32 size)
{
	get<Combo>(IDC_OBSTACLE_BRUSH_SIZE).select(size);
}

}
