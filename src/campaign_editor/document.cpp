#include "precompiled.h"

#include "document.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <utility>

#include "campaign_io.h"
#include "translation.h"

namespace
{
	namespace fs = std::filesystem;
	constexpr size_t k_history_size = 100;

	std::unique_ptr<t_editor_campaign> snapshot(t_editor_campaign& campaign)
	{
		if (auto* multiple = dynamic_cast<t_editor_multi_scenario_campaign*>(&campaign))
			return std::make_unique<t_editor_multi_scenario_campaign>(*multiple);
		return std::make_unique<t_editor_single_scenario_campaign>(campaign.get_map(campaign.get_map_id(0)));
	}

	// A failed write must leave the previous version intact. Reserve a private
	// directory on the same volume so that the last step can be a rename.
	class t_pending_file
	{
	public:
		explicit t_pending_file(fs::path const& destination)
		{
			for (u32 i = 0; i < 100; ++i)
			{
				m_folder = destination.parent_path() / (".h4editor-" + std::to_string(i));
				m_file = m_folder / "document";
				if (fs::create_directory(m_folder))
					return;
			}
			throw std::runtime_error("Cannot reserve a file for saving.");
		}

		~t_pending_file()
		{
			std::error_code error;

			fs::remove(m_file, error);
			fs::remove(m_folder, error);
		}

		fs::path const& path() const { return m_file; }

	private:
		fs::path m_folder;
		fs::path m_file;
	};
}

std::unique_ptr<t_editor_campaign> editor::open_campaign(std::string const& path)
{
	std::ifstream input(path, std::ios::binary);

	if (!input)
		throw std::runtime_error("Cannot open " + path);
	return read_campaign(*input.rdbuf(), fs::path(path).stem().string());
}

void editor::save_campaign(std::string const& path, t_editor_campaign& campaign)
{
	t_pending_file pending(path);
	std::filebuf output;

	if (!output.open(pending.path(), std::ios::out | std::ios::binary))
		throw std::runtime_error("Cannot write " + path);
	write_campaign(output, campaign, fs::path(path).stem().string());
	if (!output.close())
		throw std::runtime_error("Could not finish saving " + path);
	fs::rename(pending.path(), path);
}

editor::t_document::t_document(std::unique_ptr<t_editor_campaign> campaign, std::string path)
	: m_path(std::move(path)), m_present{ std::move(campaign), 0, 0 }
{
	select(0);
}

t_editor_multi_scenario_campaign* editor::t_document::multiple() const
{
	return dynamic_cast<t_editor_multi_scenario_campaign*>(m_present.campaign.get());
}

void editor::t_document::select(i32 position)
{
	if (position < 0 || position >= campaign().get_map_count())
		throw std::out_of_range("No such scenario.");
	m_present.map_id = campaign().get_map_id(position);
}

void editor::t_document::insert(t_editor_adventure_map const& map)
{
	auto& multiple = dynamic_cast<t_editor_multi_scenario_campaign&>(campaign());

	remember();
	i32 id = multiple.allocate_map_id();

	multiple.insert_map(map, position() + 1, id);
	m_present.map_id = id;
}

void editor::t_document::remove()
{
	if (campaign().get_map_count() <= 1)
		throw std::logic_error("A campaign needs at least one scenario.");
	i32 old = position();

	remember();
	multiple()->remove_map(m_present.map_id);
	select(std::min(old, campaign().get_map_count() - 1));
}

void editor::t_document::move(i32 distance)
{
	i32 new_position = position() + distance;

	if (new_position < 0 || new_position >= campaign().get_map_count() || distance == 0)
		return;
	remember();
	multiple()->move_map(m_present.map_id, new_position);
}

void editor::t_document::save(std::string const& path)
{
	// Writing an untitled campaign sets its name. Commit that change only
	// once the new file is in place, keeping the renderer's map alive.
	auto copy = snapshot(campaign());

	save_campaign(path, *copy);
	if (auto* multi = multiple())
	{
		if (!multi->is_name_set())
			multi->set_name(static_cast<t_editor_multi_scenario_campaign&>(*copy).get_name(), true);
	}
	else if (!map().is_map_name_set())
		map().set_map_name(copy->get_map(0).get_map_name());
	m_path = path;
	m_saved = m_present.number;
}

void editor::t_document::remember()
{
	m_past.push_back({ snapshot(campaign()), m_present.map_id, m_present.number });
	if (m_past.size() > k_history_size)
		m_past.pop_front();
	m_present.number = m_next++;
	m_future.clear();
}

void editor::t_document::undo()
{
	if (can_undo())
	{
		m_future.push_back(std::move(m_present));
		m_present = std::move(m_past.back());
		m_past.pop_back();
	}
}

void editor::t_document::redo()
{
	if (can_redo())
	{
		m_past.push_back(std::move(m_present));
		m_present = std::move(m_future.back());
		m_future.pop_back();
	}
}

void editor::t_document::export_text(std::string const& path) const
{
	t_pending_file pending(path);
	std::ofstream out(pending.path(), std::ios::binary);

	if (!out)
		throw std::runtime_error("Cannot write " + path);
	write_translation(out, campaign());
	out.close();
	if (!out)
		throw std::runtime_error("Could not finish saving " + path);
	fs::rename(pending.path(), path);
}

void editor::t_document::import_text(std::string const& path)
{
	std::ifstream in(path, std::ios::binary);

	if (!in)
		throw std::runtime_error("Cannot read " + path);
	auto changed = snapshot(campaign());

	read_translation(in, *changed);
	remember();
	m_present.campaign = std::move(changed);
}
