#include "precompiled.h"

#include "adv_object_palette_metagroup_window.h"

#include <algorithm>

#include "settings.h"

namespace
{
	using namespace dialogs;

	enum : i32 { k_tab_ctrl_id = 1 };

	i32 const k_tabs_height = 30;

	ControlTemplate const metagroup_controls[] = { { Kind::Combo, k_tab_ctrl_id, { 0, 0, 110, 150 }, 0, "" } };
	DialogTemplate const  metagroup_template = { 0, "Palette groups", 0, 0, kInside, "", metagroup_controls };
}

inline void editor::t_adv_object_palette_metagroup_window::insert_groups()
{
	i32 count = m_metagroup.get_group_count();

	for (i32 i = 0; i < count; i++)
		insert_group(m_metagroup.get_group(i), i);
}

inline void editor::t_adv_object_palette_metagroup_window::remove_groups()
{
	while (!m_windows.empty())
		remove_group(static_cast<i32>(m_windows.size()) - 1);
}

void editor::t_adv_object_palette_metagroup_window::select_group(i32 index)
{
	if (m_selection != -1)
		m_windows[m_selection]->show(false);
	m_selection = index;
	if (m_selection != -1)
		m_windows[m_selection]->show();
	get<Combo>(k_tab_ctrl_id).select(m_selection);
}

editor::t_adv_object_palette_metagroup_window::t_adv_object_palette_metagroup_window(t_adv_object_palette_metagroup& metagroup,
                                                                                     u32 style)
	: Dialog(metagroup_template), m_metagroup(metagroup), m_window_style(style)
{
	onSelect(k_tab_ctrl_id, &t_adv_object_palette_metagroup_window::on_select_group);
	insert_groups();
	if (!m_windows.empty())
		select_group(0);
	m_metagroup.add_viewer(this);

	i32 selection = get_settings().palette_group;

	if (m_metagroup.get_group_count() <= selection)
		selection = 0;
	if (!m_windows.empty())
		select_group(selection);
}

editor::t_adv_object_palette_metagroup_window::~t_adv_object_palette_metagroup_window()
{
	m_metagroup.remove_viewer(this);
}

t_editor_adv_object const* editor::t_adv_object_palette_metagroup_window::get_selected_object() const
{
	return m_selection == -1 ? nullptr : m_windows[m_selection]->get_selected_object();
}

editor::t_adv_object_palette_window* editor::t_adv_object_palette_metagroup_window::get_active_window() const
{
	return m_selection == -1 ? nullptr : m_windows[m_selection]->get_active_window();
}

void editor::t_adv_object_palette_metagroup_window::set_window_handler(
	std::function<void(t_adv_object_palette_window& window)> handler)
{
	m_window_handler = std::move(handler);
	for (auto& window : m_windows)
		window->set_window_handler(m_window_handler);
}

void editor::t_adv_object_palette_metagroup_window::insert_group(t_adv_object_palette_group& group, i32 index)
{
	bool is_first = m_windows.empty();
	auto window = std::make_unique<t_adv_object_palette_group_window>(group, m_window_style);

	window->create(*this);
	window->show(false);
	if (m_window_handler)
		window->set_window_handler(m_window_handler);
	m_windows.insert(m_windows.begin() + index, std::move(window));
	get<Combo>(k_tab_ctrl_id).insert(index, group.get_name());
	if (m_selection >= index)
		m_selection++;
	if (is_first)
		select_group(0);
	onSize();
}

void editor::t_adv_object_palette_metagroup_window::on_clearing(t_adv_object_palette_metagroup&)
{
	remove_groups();
}

void editor::t_adv_object_palette_metagroup_window::on_moving_palette_group(t_adv_object_palette_metagroup& metagroup,
                                                                            i32 old_index, i32)
{
	on_removing_palette_group(metagroup, old_index);
}

void editor::t_adv_object_palette_metagroup_window::on_palette_group_inserted(t_adv_object_palette_metagroup&, i32 index)
{
	insert_group(m_metagroup.get_group(index), index);
}

void editor::t_adv_object_palette_metagroup_window::on_palette_group_moved(t_adv_object_palette_metagroup& metagroup, i32,
                                                                           i32 new_index)
{
	on_palette_group_inserted(metagroup, new_index);
}

void editor::t_adv_object_palette_metagroup_window::on_removing_palette_group(t_adv_object_palette_metagroup&, i32 index)
{
	remove_group(index);
}

void editor::t_adv_object_palette_metagroup_window::on_replaced(t_adv_object_palette_metagroup&)
{
	insert_groups();
	if (!m_windows.empty())
		select_group(0);
}

// The groups are gone when the metagroup tells of new ones, so it is the last moment for their windows.
void editor::t_adv_object_palette_metagroup_window::on_replacing(t_adv_object_palette_metagroup&)
{
	remove_groups();
}

// As in the original no other group comes in front when that one goes.
void editor::t_adv_object_palette_metagroup_window::remove_group(i32 index)
{
	get<Combo>(k_tab_ctrl_id).removeItem(index);
	if (m_selection == index)
		select_group(-1);
	else if (m_selection > index)
		m_selection--;
	m_windows.erase(m_windows.begin() + index);
}

void editor::t_adv_object_palette_metagroup_window::on_select_group()
{
	i32 index = get<Combo>(k_tab_ctrl_id).selected();

	select_group(index);
	get_settings().palette_group = index;
}

void editor::t_adv_object_palette_metagroup_window::onSize()
{
	control(k_tab_ctrl_id).setRect({ 0, 0, rect().width, k_tabs_height - 4 });
	for (auto& window : m_windows)
	{
		window->setRect({ 0, k_tabs_height, rect().width, std::max(0, rect().height - k_tabs_height) });
		window->onSize();
	}
}
