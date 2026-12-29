#include "precompiled.h"

#include "editor_window.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <utility>

#include "bad_type_dialog.h"
#include "dialogs/FileDialog.h"
#include "dialogs/WindowPainter.h"
#include "editor_adv_object.h"
#include "editor_layout.h"
#include "editor_resources/Artwork.h"
#include "idle_processor.h"
#include "platform/file.h"
#include "properties.h"

namespace
{
	namespace fs = std::filesystem;
	using namespace dialogs;

	std::string own_maps()
	{
		return fs::path(platform::file_to_write("Maps/Untitled.h4c")).parent_path().string();
	}

	std::optional<std::string> choose_file(std::string const& title, bool save, std::string const& name = {})
	{
		FileQuestion question;

		question.purpose = save ? FileQuestion::Purpose::Save : FileQuestion::Purpose::Open;
		question.title = title;
		question.filters = { { "Heroes IV campaigns and maps (*.h4c)", "h4c" }, { "All files", "" } };
		std::string const installed = platform::installed_maps();
		std::string const own = own_maps();

		question.folder = save || !fs::is_directory(installed) ? own : installed;
		question.name = name;
		question.places.push_back({ "My maps", own });
		if (fs::is_directory(installed))
			question.places.push_back({ "Installed maps", installed });

		auto path = askForFile(question);

		if (path && save && platform::belongs_to_installation(*path))
		{
			messageBox("Choose a location outside the installed game to keep its original maps intact.", title,
			           Buttons::OK, Sign::Warning);
			return std::nullopt;
		}
		return path;
	}

	void report(std::exception const& error)
	{
		std::string text = error.what();

		if (text.empty() || text == "std::exception")
			text = "Could not read the campaign. Check that the file is complete and uses this game's objects.";
		std::cerr << text << '\n';
		messageBox(text, editor::k_window_title, Buttons::OK, Sign::Error);
	}

	void load_artwork(Toolbar& toolbar)
	{
		std::ifstream stream(platform::file_to_read("campaign_editor.exe"), std::ios::binary);

		if (!stream)
			return;
		std::vector<u8> bytes(std::istreambuf_iterator<char>(stream), {});
		i32 count = std::count_if(toolbar.commands().begin(), toolbar.commands().end(), [](i32 id) { return id != 0; });
		auto result = editorresources::readArtwork(std::move(bytes), IDR_MAINFRAME, count);

		if (auto* artwork = std::get_if<editorresources::Artwork>(&result))
		{
			toolbar.setPictures(std::move(artwork->toolbar));
			if (auto* painter = dynamic_cast<WindowPainter*>(&Desktop::current().painter()))
				painter->setIcon(artwork->icon);
		}
		else
			std::cerr << std::get<editorresources::Problem>(result).text << " Using text buttons.\n";
	}
}

t_bad_type_answer ask_bad_type(t_qualified_adv_object_type const&, t_qualified_adv_object_type const&,
                              std::string const& model_name, t_adv_object_source)
{
	i32 response = dialogs::messageBox("The type of " + model_name + " has changed. Use its current type?\n"
	                                   "Choose No to leave this object out of the map.",
	                                   editor::k_window_title, dialogs::Buttons::YesNoCancel, dialogs::Sign::Question);

	if (response == IDCANCEL)
		throw std::runtime_error("Loading cancelled.");
	return response == IDYES ? k_bad_type_change : k_bad_type_skip;
}

namespace editor
{
	t_editor_window::t_editor_window()
		: MainWindow(k_window_title, IDR_CAMPAIGN, IDR_MAINFRAME), m_area(*this), m_toolbar(addToolbar(IDR_MAINFRAME))
	{
		label_menu(menu());
		setContents(m_area);
		load_artwork(m_toolbar);
		m_toolbar.show();
		statusBar().addPane(170);
		statusBar().addPane(142);

		i32 const commands[] = { ID_FILE_NEW, ID_FILE_OPEN, ID_FILE_CLOSE, ID_FILE_SAVE, ID_FILE_SAVE_AS, ID_FILE_MRU_FIRST,
		                ID_APP_EXIT, ID_APP_ABOUT, ID_HELP_USING, ID_EDIT_UNDO, ID_EDIT_REDO, ID_VIEW_TILE_GRID,
		                ID_VIEW_PASSABILITY, ID_VIEW_UNDERGROUND, ID_VIEW_ANIMATION, ID_VIEW_TOOLBAR, ID_VIEW_STATUS_BAR,
		                ID_VIEW_MINI_MAP, ID_CAMPAIGN_MAP_PROPERTIES, ID_CAMPAIGN_CAMPAIGN_PROPERTIES, ID_CAMPAIGN_NEW_SCENARIO,
		                ID_CAMPAIGN_REMOVE_SCENARIO, ID_CAMPAIGN_IMPORT_SCENARIO, ID_CAMPAIGN_EXPORT_SCENARIO,
		                ID_CAMPAIGN_MOVE_SCENARIO_FORWARD, ID_CAMPAIGN_MOVE_SCENARIO_BACKWARD, ID_CAMPAIGN_ADD_SECOND_LEVEL,
		                ID_VIEW_TOOL_OPTIONS, ID_TOOLS_ELEVATION_TOOL, ID_TOOLS_TERRAIN_TOOL, ID_TOOLS_ROAD_TOOL, ID_TOOLS_ROCK_TERRAIN_TOOL,
		                ID_TOOLS_ERASER, ID_EDIT_DELETE, ID_TOOLS_SELECTION_TOOL, ID_NEXT_PANE, ID_PREV_PANE };

		for (i32 id : commands)
		{
			onCommand(id, [this, id]() {
				try
				{
					perform(id);
				}
				catch (std::exception const& error)
				{
					report(error);
				}
			});
			onStates(id, id, &t_editor_window::update);
		}
		view().indicate = [this] { indicate(); };
		view().press_left = [this](u32) {
			if (m_area.tool() == ID_TOOLS_SELECTION_TOOL)
				view().select(view().object_at_pointer());
			else if (m_area.tool() == ID_TOOLS_ELEVATION_TOOL)
			{
				if (auto center = view().vertex_at_pointer())
					m_elevation.emplace(*m_document, *center, view().pointer().y, m_area.elevation());
			}
			else
			{
				m_stroke.emplace(*m_document, m_area.paint(), m_area.brush_side());
				paint();
			}
			indicate();
		};
		view().drag = [this] { paint(); };
		view().release_left = [this] {
			if (m_stroke || m_elevation)
			{
				m_elevation.reset();
				m_stroke.reset();
				update_lists();
			}
		};
		update_lists();
	}

	t_editor_window::~t_editor_window()
	{
		view().attach(nullptr);
	}

	std::string t_editor_window::title() const
	{
		if (!m_document)
			return k_window_title;
		std::string title = m_document->map().get_map_name();

		if (m_document->multiple())
			title = m_document->multiple()->get_name() + " / " + title;
		if (m_document->modified())
			title += " *";
		return title + " - " + k_window_title;
	}

	std::string t_editor_window::tip(i32 id) const
	{
		switch (id)
		{
		case ID_TOOLS_SELECTION_TOOL: return "Select";
		case ID_TOOLS_TERRAIN_TOOL: return "Terrain";
		case ID_TOOLS_ROAD_TOOL: return "Road";
		case ID_TOOLS_ROCK_TERRAIN_TOOL: return "Rock";
		case ID_TOOLS_FOREST_MOUNTAIN_TOOL: return "Forest";
		case ID_TOOLS_ELEVATION_TOOL: return "Elevation";
		case ID_EDIT_FIND_PREVIOUS: return "Previous";
		case ID_EDIT_FIND_NEXT: return "Next";
		default: return command_text(id);
		}
	}

	i32 t_editor_window::onIdle()
	{
		return std::min<u32>(t_idle_processor::run(), dialogs::Desktop::kLongestPause);
	}

	void t_editor_window::onFileDropped(std::string const& path)
	{
		try
		{
			if (auto own = dialogs::ownFile(path, own_maps()))
				open(*own);
		}
		catch (std::exception const& error)
		{
			report(error);
		}
	}

	void t_editor_window::open(std::string const& path)
	{
		std::string const absolute = fs::absolute(path).lexically_normal().string();

		for (size_t i = 0; i < m_documents.size(); ++i)
		{
			if (m_documents[i]->path() == absolute && !dialogs::wasReplaced(absolute))
			{
				show_document(i);
				return;
			}
		}
		auto campaign = open_campaign(absolute);

		insert(std::make_unique<t_document>(std::move(campaign), absolute));
		m_recent = absolute;
	}

	void t_editor_window::insert(std::unique_ptr<t_document> document)
	{
		m_documents.push_back(std::move(document));
		show_document(m_documents.size() - 1);
	}

	void t_editor_window::show_document(i32 index)
	{
		if (index < 0 || size_t(index) >= m_documents.size())
			return;
		m_document = m_documents[index].get();
		reset_view();
	}

	void t_editor_window::show_scenario(i32 position)
	{
		if (!m_document || position < 0 || position >= m_document->campaign().get_map_count())
			return;
		m_document->select(position);
		reset_view();
	}

	void t_editor_window::reset_view(bool keep_view)
	{
		view().attach(m_document ? &m_document->map() : nullptr, keep_view);
		update_lists();
	}

	void t_editor_window::update_lists()
	{
		m_area.list_documents(m_documents, m_document);
		m_area.list_scenarios(m_document);
		indicate();
	}

	void t_editor_window::indicate()
	{
		auto& bar = statusBar();

		bar.setText(0, "Ready");
		bar.setText(1, "");
		bar.setText(2, "");
		if (!m_document)
			return;
		auto& map = m_document->map();
		i32 id = view().object_at_pointer();

		if (id == -1)
			id = view().selected();
		if (id != -1)
			bar.setText(0, map.get_editor_object(id).get_name());
		else
			bar.setText(0, map.get_map_name());
		if (auto tile = view().tile_at_pointer())
			bar.setText(1, "Row " + std::to_string(tile->row) + ", column " + std::to_string(tile->column));
		bar.setText(2, std::to_string(map.get_size()) + (view().level() ? "   Underground" : "   Surface"));
	}

	bool t_editor_window::hasChanges() const
	{
		return std::any_of(m_documents.begin(), m_documents.end(), [](auto const& doc) { return doc->modified(); });
	}

	bool t_editor_window::onClose()
	{
		while (m_document)
			if (!close_document())
				return false;
		return true;
	}

	bool t_editor_window::close_document()
	{
		if (m_document->modified())
		{
			auto answer = dialogs::messageBox("Save changes to " + m_document->map().get_map_name() + "?",
			                                  k_window_title, dialogs::Buttons::YesNoCancel, dialogs::Sign::Question);

			if (answer == IDCANCEL || (answer == IDYES && !save(false)))
				return false;
		}
		view().attach(nullptr);
		std::erase_if(m_documents, [this](auto const& doc) { return doc.get() == m_document; });
		m_document = m_documents.empty() ? nullptr : m_documents.back().get();
		reset_view();
		return true;
	}

	void t_editor_window::new_document()
	{
		auto options = new_map_options(true);

		if (!options)
			return;
		auto [size, levels, multiple] = *options;
		std::unique_ptr<t_editor_campaign> campaign;

		if (multiple)
			campaign = std::make_unique<t_editor_multi_scenario_campaign>(size, levels);
		else
			campaign = std::make_unique<t_editor_single_scenario_campaign>(size, levels);
		insert(std::make_unique<t_document>(std::move(campaign)));
	}

	bool t_editor_window::save(bool save_as)
	{
		try
		{
			std::string path = m_document->path();

			if (save_as || path.empty() || platform::belongs_to_installation(path))
			{
				auto answer = choose_file("Save As", true, path.empty() ? "Untitled.h4c" : fs::path(path).filename().string());

				if (!answer)
					return false;
				path = *answer;
			}
			m_document->save(path);
			dialogs::fileWritten(path);
			m_recent = path;
			update_lists();
			return true;
		}
		catch (std::exception const& error)
		{
			report(error);
			return false;
		}
	}

	void t_editor_window::add_scenario()
	{
		if (auto options = new_map_options(false))
		{
			m_document->insert(t_editor_adventure_map(options->size, options->levels));
			reset_view();
		}
	}

	void t_editor_window::remove_scenario()
	{
		if (dialogs::messageBox("Remove " + m_document->map().get_map_name() + " from this campaign?",
		                        k_window_title, dialogs::Buttons::YesNo, dialogs::Sign::Question) == IDYES)
		{
			view().attach(nullptr);
			m_document->remove();
			reset_view();
		}
	}

	void t_editor_window::import_scenario()
	{
		if (auto path = choose_file("Import Scenario", false))
		{
			auto campaign = open_campaign(*path);

			if (campaign->get_map_count() != 1)
				throw std::runtime_error("Choose a file with a single scenario.");
			m_document->insert(campaign->get_map(campaign->get_map_id(0)));
			reset_view();
		}
	}

	void t_editor_window::export_scenario()
	{
		if (auto path = choose_file("Export Scenario", true, "Scenario.h4c"))
		{
			t_editor_single_scenario_campaign single(m_document->map());

			save_campaign(*path, single);
			dialogs::fileWritten(*path);
		}
	}

	void t_editor_window::paint()
	{
		if (m_elevation)
			m_elevation->drag(view().pointer().y);
		auto position = view().brush_position();

		if (m_stroke && position)
			m_stroke->visit(*position);
	}

	void t_editor_window::perform(i32 id)
	{
		switch (id)
		{
		case ID_FILE_NEW: new_document(); break;
		case ID_FILE_OPEN:
			if (auto path = choose_file("Open Campaign or Scenario", false))
				open(*path);
			break;
		case ID_FILE_MRU_FIRST: open(m_recent); break;
		case ID_FILE_CLOSE: close_document(); break;
		case ID_FILE_SAVE:
		case ID_FILE_SAVE_AS: save(id == ID_FILE_SAVE_AS); break;
		case ID_APP_EXIT:
			if (onClose())
				close();
			break;
		case ID_APP_ABOUT:
		{
			dialogs::Dialog about(IDD_ABOUTBOX);

			translate_dialog(about);
			about.run();
			break;
		}
		case ID_HELP_USING:
			dialogs::messageBox("Open a Heroes IV .h4c map, or create a scenario or campaign.\n\n"
			                    "Drag the overview to move, or use the right mouse button on the map. "
			                    "Use the wheel to scroll and Shift+wheel to move sideways.\n\n"
			                    "Use Map Properties to edit the scenario. Save As writes a separate copy of an installed map.",
			                    k_window_title);
			break;
		case ID_EDIT_UNDO:
		case ID_EDIT_REDO:
			view().attach(nullptr);
			if (id == ID_EDIT_UNDO)
				m_document->undo();
			else
				m_document->redo();
			reset_view(true);
			break;
		case ID_VIEW_UNDERGROUND:
			view().set_level(1 - view().level());
			indicate();
			break;
		case ID_VIEW_TILE_GRID: view().show_grid(m_grid = !m_grid); break;
		case ID_VIEW_PASSABILITY: view().show_passability(m_passability = !m_passability); break;
		case ID_VIEW_ANIMATION: view().animate(m_animation = !m_animation); break;
		case ID_VIEW_TOOLBAR: m_toolbar.show(!m_toolbar.isVisible()); break;
		case ID_VIEW_STATUS_BAR: statusBar().show(!statusBar().isVisible()); break;
		case ID_VIEW_MINI_MAP:
			m_area.overview.show(!m_area.overview.isVisible());
			m_area.onSize();
			break;
		case ID_VIEW_TOOL_OPTIONS: m_area.show_options(!m_area.shows_options()); break;
		case ID_CAMPAIGN_NEW_SCENARIO: add_scenario(); break;
		case ID_CAMPAIGN_REMOVE_SCENARIO: remove_scenario(); break;
		case ID_CAMPAIGN_IMPORT_SCENARIO: import_scenario(); break;
		case ID_CAMPAIGN_EXPORT_SCENARIO: export_scenario(); break;
		case ID_CAMPAIGN_MOVE_SCENARIO_FORWARD:
		case ID_CAMPAIGN_MOVE_SCENARIO_BACKWARD:
			m_document->move(id == ID_CAMPAIGN_MOVE_SCENARIO_FORWARD ? -1 : 1);
			update_lists();
			break;
		case ID_CAMPAIGN_ADD_SECOND_LEVEL:
			m_document->remember();
			view().attach(nullptr);
			m_document->map().set_num_levels(2);
			reset_view(true);
			view().set_level(1);
			indicate();
			break;
		case ID_CAMPAIGN_CAMPAIGN_PROPERTIES:
			edit_campaign_properties(*m_document);
			update_lists();
			break;
		case ID_CAMPAIGN_MAP_PROPERTIES:
			edit_map_properties(*m_document);
			update_lists();
			break;
		case ID_EDIT_DELETE:
		{
			i32 object = view().selected();

			view().select(-1);
			delete_object(*m_document, object);
			update_lists();
			break;
		}
		case ID_TOOLS_ELEVATION_TOOL:
		case ID_TOOLS_TERRAIN_TOOL:
		case ID_TOOLS_ROAD_TOOL:
		case ID_TOOLS_ROCK_TERRAIN_TOOL:
		case ID_TOOLS_ERASER:
		case ID_TOOLS_SELECTION_TOOL: m_area.set_tool(id); break;
		case ID_NEXT_PANE:
		case ID_PREV_PANE:
		{
			auto it = std::find_if(m_documents.begin(), m_documents.end(), [this](auto const& p) { return p.get() == m_document; });
			i32 index = it - m_documents.begin();
			i32 count = m_documents.size();

			show_document((index + (id == ID_NEXT_PANE ? 1 : -1) + count) % count);
			break;
		}
		}
	}

	void t_editor_window::update(i32 id, dialogs::CommandState& state)
	{
		auto* doc = m_document;
		auto* campaign = doc ? doc->multiple() : nullptr;

		switch (id)
		{
		case ID_FILE_NEW:
		case ID_FILE_OPEN:
		case ID_APP_EXIT:
		case ID_APP_ABOUT:
		case ID_HELP_USING: break;
		case ID_FILE_MRU_FIRST:
			state.hidden = m_recent.empty();
			state.enabled = !m_recent.empty();
			state.text = dialogs::textOfPath(fs::path(m_recent).filename().string());
			break;
		case ID_EDIT_UNDO: state.enabled = doc && doc->can_undo(); break;
		case ID_EDIT_REDO: state.enabled = doc && doc->can_redo(); break;
		case ID_VIEW_UNDERGROUND:
			state.enabled = doc && doc->map().get_num_levels() > 1;
			state.checked = view().level() != 0;
			break;
		case ID_VIEW_TILE_GRID: state.checked = m_grid; break;
		case ID_VIEW_PASSABILITY: state.checked = m_passability; break;
		case ID_VIEW_ANIMATION: state.checked = m_animation; break;
		case ID_VIEW_TOOLBAR: state.checked = m_toolbar.isVisible(); break;
		case ID_VIEW_STATUS_BAR: state.checked = statusBar().isVisible(); break;
		case ID_VIEW_MINI_MAP: state.checked = m_area.overview.isVisible(); break;
		case ID_CAMPAIGN_ADD_SECOND_LEVEL: state.enabled = doc && doc->map().get_num_levels() == 1; break;
		case ID_CAMPAIGN_MOVE_SCENARIO_FORWARD: state.enabled = campaign && doc->position() > 0; break;
		case ID_CAMPAIGN_MOVE_SCENARIO_BACKWARD:
			state.enabled = campaign && doc->position() + 1 < campaign->get_map_count();
			break;
		case ID_CAMPAIGN_REMOVE_SCENARIO: state.enabled = campaign && campaign->get_map_count() > 1; break;
		case ID_CAMPAIGN_NEW_SCENARIO:
		case ID_CAMPAIGN_IMPORT_SCENARIO:
		case ID_CAMPAIGN_EXPORT_SCENARIO:
		case ID_CAMPAIGN_CAMPAIGN_PROPERTIES: state.enabled = campaign != nullptr; break;
		case ID_EDIT_DELETE: state.enabled = doc && view().selected() != -1; break;
		case ID_VIEW_TOOL_OPTIONS: state.checked = m_area.shows_options(); break;
		case ID_TOOLS_ELEVATION_TOOL:
		case ID_TOOLS_TERRAIN_TOOL:
		case ID_TOOLS_ROAD_TOOL:
		case ID_TOOLS_ROCK_TERRAIN_TOOL:
		case ID_TOOLS_ERASER:
		case ID_TOOLS_SELECTION_TOOL:
			state.enabled = doc != nullptr;
			state.isChoice = true;
			state.checked = m_area.tool() == id;
			break;
		case ID_NEXT_PANE:
		case ID_PREV_PANE: state.enabled = m_documents.size() > 1; break;
		default: state.enabled = doc != nullptr; break;
		}
	}
}
