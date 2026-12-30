#include "precompiled.h"

#include "adv_object_palette_group_window.h"

#include <algorithm>

#include "adv_object_palette.h"
#include "settings.h"

namespace
{
	using namespace dialogs;

	enum : i32 { k_bars = 1 };

	i32 const k_bars_height = 30;

	ControlTemplate const group_controls[] = { { Kind::Combo, k_bars, { 0, 0, 110, 150 }, 0, "" } };
	DialogTemplate const  group_template = { 0, "Palettes", 0, 0, kInside, "", group_controls };
}

editor::t_adv_object_palette_group_window::t_adv_object_palette_group_window(t_adv_object_palette_group& group, u32 style)
	: Dialog(group_template), m_group(group), m_window_style(style)
{
	onSelect(k_bars, &t_adv_object_palette_group_window::OnChangeBar);
	insert_palettes();

	i32 bar = get_settings().palette;

	if (GetBarCount() <= bar)
		bar = 0;
	if (GetBarCount() != 0)
		ActivateBar(bar);
	m_group.add_viewer(this);
}

editor::t_adv_object_palette_group_window::~t_adv_object_palette_group_window()
{
	on_clearing(m_group);
	m_group.remove_viewer(this);
}

t_editor_adv_object const* editor::t_adv_object_palette_group_window::get_selected_object() const
{
	auto* window = get_active_window();

	if (window == nullptr)
		return nullptr;
	return window->get_selected_object();
}

editor::t_adv_object_palette_window* editor::t_adv_object_palette_group_window::get_active_window() const
{
	return m_active_bar == -1 ? nullptr : &m_bars[m_active_bar]->canvas;
}

void editor::t_adv_object_palette_group_window::set_window_handler(
	std::function<void(t_adv_object_palette_window& window)> handler)
{
	m_window_handler = std::move(handler);
	for (auto& bar : m_bars)
		m_window_handler(bar->canvas);
}

void editor::t_adv_object_palette_group_window::onSize()
{
	control(k_bars).setRect({ 0, 0, rect().width, k_bars_height - 4 });
	for (auto& bar : m_bars)
	{
		bar->setRect({ 0, k_bars_height, rect().width, std::max(0, rect().height - k_bars_height) });
		bar->onSize();
	}
}

void editor::t_adv_object_palette_group_window::ActivateBar(i32 index)
{
	if (m_active_bar != -1)
		m_bars[m_active_bar]->show(false);
	m_active_bar = index;
	if (m_active_bar != -1)
		m_bars[m_active_bar]->show();
	get<Combo>(k_bars).select(m_active_bar);
	control(k_bars).enable(m_active_bar != -1);
}

void editor::t_adv_object_palette_group_window::InsertBar(i32 index, t_adv_object_palette& palette)
{
	auto bar = std::make_unique<t_bar>(palette, m_window_style);

	bar->create(*this);
	if (m_window_handler)
		m_window_handler(bar->canvas);
	m_bars.insert(m_bars.begin() + index, std::move(bar));
	get<Combo>(k_bars).insert(index, palette.get_name());
	if (m_active_bar >= index)
		m_active_bar++;
}

// Another bar opens in the place of the open one.
void editor::t_adv_object_palette_group_window::RemoveBar(i32 index)
{
	i32 active_bar = m_active_bar;

	if (active_bar == index)
		ActivateBar(-1);
	m_bars.erase(m_bars.begin() + index);
	get<Combo>(k_bars).removeItem(index);
	if (active_bar > index)
		m_active_bar = active_bar - 1;
	else if (active_bar == index)
		ActivateBar(std::min(index, GetBarCount() - 1));
}

void editor::t_adv_object_palette_group_window::on_clearing(t_adv_object_palette_group&)
{
	for (i32 count = GetBarCount(); count != 0; count--)
		RemoveBar(0);
}

void editor::t_adv_object_palette_group_window::on_moving_palette(t_adv_object_palette_group& group, i32 old_index, i32)
{
	on_removing_palette(group, old_index);
}

void editor::t_adv_object_palette_group_window::on_palette_inserted(t_adv_object_palette_group&, i32 index)
{
	InsertBar(index, m_group.get_palette(index));
	onSize();
	if (GetBarCount() == 1)
		ActivateBar(0);
}

void editor::t_adv_object_palette_group_window::on_palette_moved(t_adv_object_palette_group& group, i32, i32 new_index)
{
	on_palette_inserted(group, new_index);
}

void editor::t_adv_object_palette_group_window::on_removing_palette(t_adv_object_palette_group&, i32 index)
{
	RemoveBar(index);
}

void editor::t_adv_object_palette_group_window::OnChangeBar()
{
	i32 index = get<Combo>(k_bars).selected();

	get_settings().palette = index;
	ActivateBar(index);
}

void editor::t_adv_object_palette_group_window::insert_palettes()
{
	i32 count = m_group.get_palette_count();

	for (i32 i = 0; i < count; i++)
		InsertBar(i, m_group.get_palette(i));
	ActivateBar(GetBarCount() > 0 ? 0 : -1);
}
