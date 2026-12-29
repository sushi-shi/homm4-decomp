#include "precompiled.h"

#include "editor_window.h"

#include <algorithm>
#include <filesystem>
#include <iterator>

#include "dialogs/FileDialog.h"
#include "editor_layout.h"
#include "campaign_editor_strings.h"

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
}

namespace editor
{
	t_work_area::t_work_area(t_editor_window& window)
		: Dialog(shape), view(static_cast<t_map_view&>(adopt(std::make_unique<t_map_view>()))),
		  overview(static_cast<t_overview&>(adopt(std::make_unique<t_overview>(view)))), m_window(window),
		  m_obstacles(IDD_OBSTACLE_TOOL), m_options(IDD_TERRAIN_TOOL), m_elevation(IDD_ELEVATION_TOOL)
	{
		onSelect(k_documents, &t_work_area::change_document);
		onSelect(k_scenarios, &t_work_area::change_scenario);
		onClick(k_new, &t_work_area::new_campaign);
		onClick(k_open, &t_work_area::open_campaign);
		palettes.create(*this);
		init_obstacles();
		translate_dialog(m_options);
		m_options.create(*this);
		m_options.setRadio(IDC_SMALL_BRUSH, 0);
		for (i32 id : { IDC_SMALL_BRUSH, IDC_MEDIUM_BRUSH, IDC_LARGE_BRUSH, IDC_EXTRA_LARGE_BRUSH })
			m_options.on(Event::Click, id, [this](i32, i32) {
				view.set_brush(brush_side());
				return true;
			});
		translate_dialog(m_elevation);
		m_elevation.create(*this);
		m_elevation.get<Gauge>(IDC_ELEVATION_BRUSH_SIZE).setRange(0, 3);
		m_elevation.get<Gauge>(IDC_ELEVATION_BRUSH_SIZE).setPosition(2);
		m_elevation.get<Gauge>(IDC_ELEVATION_DISTANCE).setRange(0, 4);
		m_elevation.get<Gauge>(IDC_ELEVATION_DISTANCE).setPosition(2);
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

	dialogs::Point t_work_area::from_grid(dialogs::Point point) const
	{
		point.x += palettes.rect().x + palettes.grid.rect().x - view.rect().x;
		point.y += palettes.rect().y + palettes.grid.rect().y - view.rect().y;
		return point;
	}

	void t_work_area::show_palettes(bool visible)
	{
		m_show_palettes = visible;
		if (!visible)
		{
			palettes.grid.clear_selection();
			view.cancel_drag();
		}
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
		if (m_tool == ID_TOOLS_SELECTION_TOOL || m_tool == ID_TOOLS_ELEVATION_TOOL)
			return 0;
		return 1 << m_options.radio(IDC_SMALL_BRUSH);
	}

	t_elevation_options t_work_area::elevation() const
	{
		return { m_elevation.get<Gauge>(IDC_ELEVATION_BRUSH_SIZE).position(),
		         m_elevation.get<Gauge>(IDC_ELEVATION_DISTANCE).position() };
	}

	t_paint t_work_area::paint()
	{
		if (m_tool == ID_TOOLS_FOREST_MOUNTAIN_TOOL)
			return t_obstacle_area{ *brush(), m_erase_obstacles };
		if (m_tool == ID_TOOLS_ERASER)
			return t_eraser{};
		return m_choices.at(m_options.get<Combo>(IDC_TERRAIN_TYPE).selected());
	}

	t_obstacle_paint_brush const* t_work_area::brush()
	{
		i32 selected = m_obstacles.get<Combo>(IDC_OBSTACLE_BRUSH).selected();

		return selected < 0 || selected >= m_brushes.size() ? nullptr : &*std::next(m_brushes.begin(), selected);
	}

	void t_work_area::update_obstacles()
	{
		auto* doc = m_window.current();

		if (doc && m_tool == ID_TOOLS_FOREST_MOUNTAIN_TOOL)
		{
			show_obstacle_area(doc->map(), brush());
			m_obstacles.control(IDC_FILL_OBSTACLE_AREA).enable(doc->map().has_obstacle_area()
			                                                || doc->map().has_previous_obstacle_area());
		}
	}

	void t_work_area::init_obstacles()
	{
		translate_dialog(m_obstacles);
		m_obstacles.create(*this);
		if (!load_brushes(m_brushes))
			return;
		auto& types = m_obstacles.get<Combo>(IDC_OBSTACLE_BRUSH);
		auto& sizes = m_obstacles.get<Combo>(IDC_OBSTACLE_BRUSH_SIZE);

		for (auto const& brush : m_brushes)
			types.add(brush.get_name());
		types.select(0);
		for (auto* name : { &k_brush_size_small_str, &k_brush_size_medium_str, &k_brush_size_large_str, &k_brush_size_extra_large_str })
			sizes.add(name->c_str());
		sizes.select(0);
		m_obstacles.on(Event::Select, IDC_OBSTACLE_BRUSH_SIZE, [this](i32, i32) {
			m_options.setRadio(IDC_SMALL_BRUSH, m_obstacles.get<Combo>(IDC_OBSTACLE_BRUSH_SIZE).selected());
			view.set_brush(brush_side());
			return true;
		});
		m_obstacles.on(Event::Select, IDC_OBSTACLE_BRUSH, [this](i32, i32) {
			update_obstacles();
			return true;
		});
		i32 x = 0;
		auto button = [&](i32 id, char const* text, auto invoke) {
			auto& control = m_obstacles.control(id);

			control.setText(text);
			control.setRect({ x, 50, 48, 30 });
			x += 50;
			m_obstacles.on(Event::Click, id, [invoke](i32, i32) {
				invoke();
				return true;
			});
		};
		button(IDC_FILL_OBSTACLE_AREA, "Fill", [this] { m_window.fill_obstacles(*brush()); });
		button(IDC_OBSTACLE_BRUSH_INFO, "Info", [this] { messageBox(brush()->get_description(), brush()->get_name()); });
		auto erase = [this](bool on) {
			m_erase_obstacles = on;
			m_obstacles.control(IDC_PAINT_OBSTACLE_AREA).enable(on);
			m_obstacles.control(IDC_ERASE_OBSTACLE_AREA).enable(!on);
		};
		button(IDC_PAINT_OBSTACLE_AREA, "Mark", [erase] { erase(false); });
		button(IDC_ERASE_OBSTACLE_AREA, "Clear", [erase] { erase(true); });
		erase(false);
	}

	void t_work_area::set_tool(i32 command)
	{
		auto& types = m_options.get<Combo>(IDC_TERRAIN_TYPE);

		switch (m_tool)
		{
		case ID_TOOLS_TERRAIN_TOOL: m_terrain = std::get<t_full_terrain_type>(paint()); break;
		case ID_TOOLS_ROAD_TOOL: m_road = std::get<t_road_type>(paint()); break;
		case ID_TOOLS_ROCK_TERRAIN_TOOL: m_rock = std::get<t_rock_terrain_type>(paint()); break;
		}
		if (m_tool == ID_TOOLS_FOREST_MOUNTAIN_TOOL && command != m_tool && m_window.current())
			clear_obstacle_areas(*m_window.current());
		view.cancel_drag();
		m_tool = command;
		if (m_tool == ID_TOOLS_FOREST_MOUNTAIN_TOOL)
		{
			m_obstacles.get<Combo>(IDC_OBSTACLE_BRUSH_SIZE).select(m_options.radio(IDC_SMALL_BRUSH));
			update_obstacles();
		}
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
				add(get_road_type_description(t_road_type(i)), t_road_type(i), i == m_road);
			break;
		case ID_TOOLS_ROCK_TERRAIN_TOOL:
			add(k_rock_terrain_eraser_str.c_str(), k_rock_none, m_rock == k_rock_none);
			for (i32 i = k_rock_none + 1; i < k_rock_terrain_type_count; ++i)
				add(get_rock_terrain_type_description(t_rock_terrain_type(i)), t_rock_terrain_type(i), i == m_rock);
			break;
		}
		types.show(!m_choices.empty());
		m_options.control(IDC_TERRAIN_TYPE_LABEL).show(!m_choices.empty());
		view.select(-1);
		view.set_brush(brush_side());
		show_options(m_show_options);
	}

	void t_work_area::list_documents(std::vector<std::unique_ptr<t_document>> const& documents, t_document* current)
	{
		auto& list = get<dialogs::Combo>(k_documents);

		list.clear();
		for (auto const& document : documents)
		{
			std::string name = dialogs::textOfPath(std::filesystem::path(document->path()).filename().string());

			if (name.empty())
				name = document->multiple() ? document->multiple()->get_name() : document->map().get_map_name();
			i32 index = list.add((document->modified() ? "* " : "") + name);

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
		list.enable(document && document->multiple());
		if (!document)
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
}
