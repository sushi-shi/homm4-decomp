#include "precompiled.h"

#include "editor_window.h"

#include <algorithm>
#include <filesystem>
#include <iterator>

#include "campaign_editor_strings.h"
#include "dialogs/FileDialog.h"
#include "editor_layout.h"
#include "editor_player_name.h"
#include "obstacle_paint_brush_list.h"
#include "settings.h"

namespace
{
	using namespace dialogs;

	enum : i32 { k_documents = 1'001, k_scenarios, k_new, k_open };

	ControlTemplate const controls[] = {
		{ Kind::Combo, k_documents, { 0, 0, 110, 150 }, 0, "" },
		{ Kind::Combo, k_scenarios, { 0, 0, 110, 150 }, 0, "" },
		{ Kind::PushButton, k_new, {}, 0, "&New..." },
		{ Kind::PushButton, k_open, {}, 0, "&Open..." },
	};
	DialogTemplate const shape = { 0, "Workspace", 0, 0, kInside, "", controls };

	ControlTemplate const box_controls[] = {
		{ Kind::Combo, IDC_CHOICE_PLAYER, { 0, 0, 70, 225 }, 0, "" },
		{ Kind::Combo, IDC_FIND_OBJECT_TYPE, { 0, 0, 70, 225 }, 0, "" },
	};
	DialogTemplate const box_shape = { 0, "Toolbar", 0, 0, kInside, "", box_controls };

	bool has_brush(i32 tool)
	{
		return tool != ID_TOOLS_SELECTION_TOOL && tool != ID_TOOLS_ELEVATION_TOOL;
	}
}

namespace editor
{
	t_work_area::t_work_area(t_editor_window& window, t_adv_object_palette_metagroup& metagroup)
		: Dialog(shape), view(static_cast<t_map_view&>(adopt(std::make_unique<t_map_view>()))),
		  overview(static_cast<t_overview&>(adopt(std::make_unique<t_overview>(view)))), palettes(metagroup), m_window(window),
		  m_obstacles(*this), m_options(IDD_TERRAIN_TOOL), m_elevation(IDD_ELEVATION_TOOL)
	{
		onSelect(k_documents, &t_work_area::change_document);
		onSelect(k_scenarios, &t_work_area::change_scenario);
		onClick(k_new, &t_work_area::new_campaign);
		onClick(k_open, &t_work_area::open_campaign);
		palettes.create(*this);
		m_obstacles.create(*this);
		m_obstacles.set_pictures({});
		translate_dialog(m_options);
		m_options.create(*this);
		for (i32 id : { IDC_SMALL_BRUSH, IDC_MEDIUM_BRUSH, IDC_LARGE_BRUSH, IDC_EXTRA_LARGE_BRUSH })
			m_options.on(Event::Click, id, [this](i32, i32) {
				set_brush_size(m_options.radio(IDC_SMALL_BRUSH));
				return true;
			});
		translate_dialog(m_elevation);
		m_elevation.create(*this);
		m_elevation.get<Gauge>(IDC_ELEVATION_BRUSH_SIZE).setRange(0, 3);
		m_elevation.get<Gauge>(IDC_ELEVATION_BRUSH_SIZE).setPosition(1);
		m_elevation.get<Gauge>(IDC_ELEVATION_DISTANCE).setRange(0, 4);
		m_elevation.get<Gauge>(IDC_ELEVATION_DISTANCE).setPosition(1);
		set_brush_size(1);
		if (g_obstacle_paint_brushes.size() != 0)
			m_obstacle_brush = &g_obstacle_paint_brushes.front();
		set_tool(ID_TOOLS_TERRAIN_TOOL);
		show();
	}

	void t_work_area::onSize()
	{
		constexpr i32 gap = 6;
		i32 const width = std::min(rect().width / 3, 244);
		i32 const left = rect().width - width;
		i32 const inner = std::max(0, width - gap * 2);
		i32 const half = (inner - gap) / 2;

		control(k_new).setRect({ left + gap, gap, half, 28 });
		control(k_open).setRect({ left + 2 * gap + half, gap, half, 28 });
		control(k_documents).setRect({ left + gap, 40, inner, 26 });
		control(k_scenarios).setRect({ left + gap, 70, inner, 26 });
		i32 space = rect().height - 110;

		auto* panel = active_options();

		if (panel)
			space -= panel->rect().height + gap;
		bool objects = m_show_palettes && m_window.current();

		if (objects)
			space -= 158;
		i32 const size = overview.isVisible() ? std::clamp(space, 0, inner) : 0;

		overview.setRect({ left + (width - size) / 2, 102, size, size });
		overview.resize();
		if (panel)
		{
			auto box = panel->rect();

			box.x = left + (width - box.width) / 2;
			box.y = overview.rect().bottom() + gap;
			panel->setRect(box);
		}
		i32 top = (panel ? panel->rect().bottom() : overview.rect().bottom()) + gap;
		i32 available = std::max(0, rect().height - top - gap);

		palettes.show(objects && available > 64);
		palettes.setRect({ left + gap, top, inner, available });
		palettes.onSize();
		view.setRect({ 0, 0, left, rect().height });
		view.resize();
	}

	void t_work_area::show_palettes(bool visible)
	{
		m_show_palettes = visible;
		if (!visible)
			view.cancel_drag();
		onSize();
	}

	void t_work_area::show_overview(bool visible)
	{
		overview.show(visible);
		onSize();
	}

	dialogs::Dialog* t_work_area::active_options()
	{
		if (!m_show_options || !m_window.current() || m_tool == ID_TOOLS_SELECTION_TOOL)
			return nullptr;
		if (m_tool == ID_TOOLS_FOREST_MOUNTAIN_TOOL)
			return &m_obstacles;
		return m_tool == ID_TOOLS_ELEVATION_TOOL ? &m_elevation : &m_options;
	}

	void t_work_area::show_options(bool visible)
	{
		m_show_options = visible;
		m_options.show(active_options() == &m_options);
		m_elevation.show(active_options() == &m_elevation);
		m_obstacles.show(active_options() == &m_obstacles);
		onSize();
	}

	i32 t_work_area::brush_side() const
	{
		return has_brush(m_tool) ? 1 << m_brush_size : 0;
	}

	// All tools with a brush have it in the same size.
	void t_work_area::set_brush_size(i32 size)
	{
		m_brush_size = size;
		m_options.setRadio(IDC_SMALL_BRUSH, size);
		m_obstacles.set_brush_size(size);
		view.set_brush(brush_side());
	}

	t_elevation_options t_work_area::elevation() const
	{
		return { m_elevation.get<Gauge>(IDC_ELEVATION_BRUSH_SIZE).position(),
		         m_elevation.get<Gauge>(IDC_ELEVATION_DISTANCE).position() };
	}

	std::optional<t_paint> t_work_area::paint()
	{
		if (m_tool == ID_TOOLS_FOREST_MOUNTAIN_TOOL)
		{
			if (!m_obstacle_brush)
				return std::nullopt;
			return t_obstacle_area{ *m_obstacle_brush, m_obstacle_brush_erases };
		}
		if (m_tool == ID_TOOLS_ERASER)
			return t_eraser{};
		return m_choices.at(m_options.get<Combo>(IDC_TERRAIN_TYPE).selected());
	}

	void t_work_area::set_obstacle_brush(t_obstacle_paint_brush const* brush)
	{
		m_obstacle_brush = brush;
		update_obstacles();
	}

	bool t_work_area::can_paint_obstacles()
	{
		auto* document = m_window.current();

		return document && document->has_map()
		    && (document->map().has_obstacle_area() || document->map().has_previous_obstacle_area());
	}

	void t_work_area::paint_obstacles()
	{
		if (m_obstacle_brush)
			m_window.paint_obstacles(*m_obstacle_brush);
	}

	void t_work_area::refresh_brushes()
	{
		m_obstacles.refresh_brushes();
	}

	// The area is on the map and on the overview, in the colors of the layers of the brush.
	void t_work_area::update_obstacles()
	{
		auto* document = m_window.current();

		if (document && document->has_map())
			show_obstacle_area(document->map(), m_obstacle_brush);
		m_obstacles.update_fill_button();
	}

	void t_work_area::set_tool(i32 command)
	{
		auto& types = m_options.get<Combo>(IDC_TERRAIN_TYPE);
		i32 old_tool = m_tool;

		if (command == old_tool)
			return;
		switch (old_tool)
		{
		case ID_TOOLS_TERRAIN_TOOL: m_terrain = std::get<t_full_terrain_type>(*paint()); break;
		case ID_TOOLS_ROAD_TOOL: m_road = std::get<t_road_type>(*paint()); break;
		case ID_TOOLS_ROCK_TERRAIN_TOOL: m_rock = std::get<t_rock_terrain_type>(*paint()); break;
		}
		m_tool = command;
		if (old_tool == ID_TOOLS_FOREST_MOUNTAIN_TOOL)
			m_window.erase_obstacle_areas();
		view.cancel_drag();
		view.set_selecting(m_tool == ID_TOOLS_SELECTION_TOOL);
		if (old_tool == ID_TOOLS_SELECTION_TOOL)
			view.select(-1);
		types.clear();
		m_choices.clear();
		auto add = [&](std::string const& name, t_paint choice, bool selected) {
			m_choices.push_back(choice);
			i32 index = types.add(name);

			if (selected)
				types.select(index);
		};
		switch (command)
		{
		case ID_TOOLS_TERRAIN_TOOL:
			for (i32 i = 0; i < k_terrain_count; ++i)
			{
				auto terrain = t_terrain_type(i);

				for (i32 j = 0; j < get_terrain_subtype_count(terrain); ++j)
				{
					t_full_terrain_type type(terrain, j);

					add(get_terrain_type_name(terrain, j), type, type == m_terrain);
				}
			}
			break;
		case ID_TOOLS_ROAD_TOOL:
			add(k_road_eraser_str.c_str(), k_road_none, m_road == k_road_none);
			for (i32 i = k_road_none + 1; i < k_road_type_count; ++i)
				add(get_road_type_name(t_road_type(i)), t_road_type(i), i == m_road);
			break;
		case ID_TOOLS_ROCK_TERRAIN_TOOL:
			add(k_rock_terrain_eraser_str.c_str(), k_rock_none, m_rock == k_rock_none);
			for (i32 i = k_rock_none + 1; i < k_rock_terrain_type_count; ++i)
				add(get_rock_terrain_type_name(t_rock_terrain_type(i)), t_rock_terrain_type(i), i == m_rock);
			break;
		}
		// The eraser has no type.
		types.enable(!m_choices.empty());
		m_options.control(IDC_TERRAIN_TYPE_LABEL).enable(!m_choices.empty());
		view.set_brush(brush_side());
		update_obstacles();
		show_options(m_show_options);
	}

	void t_work_area::list_documents(std::vector<std::unique_ptr<t_document>> const& documents, t_document* current)
	{
		auto& list = get<dialogs::Combo>(k_documents);

		list.clear();
		for (auto const& document : documents)
		{
			i32 index = list.add((document->modified() ? "* " : "") + dialogs::textOfPath(document->name()));

			if (document.get() == current)
				list.select(index);
		}
		list.enable(!documents.empty());
		if ((m_options.isVisible() || m_elevation.isVisible() || m_obstacles.isVisible()) != (active_options() != nullptr)
		    || palettes.isVisible() != bool(m_show_palettes && current))
			show_options(m_show_options);
	}

	void t_work_area::list_scenarios(t_document* document)
	{
		auto& list = get<dialogs::Combo>(k_scenarios);

		list.clear();
		list.enable(document && document->multiple() && document->has_map());
		if (!document || !document->has_map())
			return;
		auto& campaign = document->campaign();

		for (i32 i = 0; i < campaign.get_map_count(); ++i)
		{
			auto& map = campaign.get_map(campaign.get_map_id(i));

			list.add(std::to_string(i + 1) + ". " + map.get_map_name());
		}
		list.select(document->position());
	}

	void t_work_area::change_document()
	{
		m_window.show_document(get<dialogs::Combo>(k_documents).selected());
	}

	void t_work_area::change_scenario()
	{
		m_window.show_scenario(get<dialogs::Combo>(k_scenarios).selected());
	}

	void t_work_area::new_campaign()
	{
		m_window.command(ID_FILE_NEW);
	}

	void t_work_area::open_campaign()
	{
		m_window.command(ID_FILE_OPEN);
	}

	t_tool_bar_boxes::t_tool_bar_boxes(t_editor_window& window) : Dialog(box_shape), m_window(window)
	{
		auto& players = player_box();

		players.setItemData(players.add(k_gray_player_name_str), k_player_gray);
		for (i32 player = k_player_red; player < k_max_players; ++player)
			players.setItemData(players.add(get_editor_player_name(t_player_color(player))), player);
		players.select(players.itemWith(m_window.get_player()));
		for (auto const& name : m_window.object_names())
			find_box().add(name);
		find_box().select(0);
		onSelect(IDC_CHOICE_PLAYER, &t_tool_bar_boxes::on_player_box_changed);
		onSelect(IDC_FIND_OBJECT_TYPE, &t_tool_bar_boxes::on_find_object_type_changed);
	}

	dialogs::Combo& t_tool_bar_boxes::player_box() const
	{
		return get<Combo>(IDC_CHOICE_PLAYER);
	}

	dialogs::Combo& t_tool_bar_boxes::find_box() const
	{
		return get<Combo>(IDC_FIND_OBJECT_TYPE);
	}

	void t_tool_bar_boxes::on_player_box_changed()
	{
		m_window.set_player(t_player_color(player_box().itemData(player_box().selected())));
	}

	void t_tool_bar_boxes::on_find_object_type_changed()
	{
		m_window.set_find_index(find_box().selected());
	}
}
