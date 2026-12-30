#include "precompiled.h"

#include "document.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <utility>

#include "campaign_io.h"
#include "objects.h"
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

std::unique_ptr<t_editor_single_scenario_campaign> editor::open_scenario(std::string const& path)
{
	std::ifstream input(path, std::ios::binary);

	if (!input)
		throw std::runtime_error("Cannot open " + path);
	return read_scenario(*input.rdbuf(), fs::path(path).stem().string());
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

// What a campaign has besides its maps.
struct editor::t_document::t_change::t_frame
{
	explicit t_frame(t_editor_multi_scenario_campaign const& campaign)
		: name(campaign.get_name()), is_name_set(campaign.is_name_set()), description(campaign.get_description()),
		  has_carryin(campaign.has_carryin()), carryin(campaign.get_carryin_campaigns()),
		  has_carryout(campaign.has_carryout()), choice(campaign.get_choice())
	{
	}

	void apply(t_editor_multi_scenario_campaign& campaign) const
	{
		campaign.set_name(name, is_name_set);
		campaign.set_description(description);
		if (has_carryin)
			campaign.set_carryin(carryin);
		else
			campaign.clear_carryin();
		if (has_carryout)
			campaign.set_carryout();
		else
			campaign.clear_carryout();
		campaign.set_choice(choice);
	}

	std::string name;
	bool is_name_set;
	std::string description;
	bool has_carryin;
	t_string_vector carryin;
	bool has_carryout;
	t_campaign_position_choice choice;
};

editor::t_document::t_document(std::unique_ptr<t_editor_campaign> campaign, std::string path, std::string title)
	: m_path(std::move(path)), m_title(std::move(title)), m_campaign(std::move(campaign))
{
	if (m_campaign->get_map_count())
		select(0);
}

t_editor_multi_scenario_campaign* editor::t_document::multiple() const
{
	return dynamic_cast<t_editor_multi_scenario_campaign*>(m_campaign.get());
}

std::string editor::t_document::name() const
{
	return m_path.empty() ? m_title : fs::path(m_path).filename().string();
}

void editor::t_document::select(i32 position)
{
	if (position < 0 || position >= campaign().get_map_count())
		throw std::out_of_range("No such scenario.");
	m_map_id = campaign().get_map_id(position);
}

void editor::t_document::add(t_editor_adventure_map const& map)
{
	auto& multiple = dynamic_cast<t_editor_multi_scenario_campaign&>(campaign());

	remember_all();
	i32 id = multiple.allocate_map_id();

	multiple.insert_map(map, multiple.get_map_count(), id);
	m_map_id = id;
}

// The scenario behind the one that goes, or else the one before it.
i32 editor::t_document::neighbor(t_editor_campaign const& campaign, i32 map_id)
{
	i32 position = campaign.get_map_position(map_id);

	if (campaign.get_map_count() == 1)
		return -1;
	return campaign.get_map_id(position + 1 < campaign.get_map_count() ? position + 1 : position - 1);
}

void editor::t_document::remove()
{
	i32 next = neighbor(campaign(), m_map_id);

	remember_all();
	multiple()->remove_map(m_map_id);
	m_map_id = next;
}

void editor::t_document::move(i32 distance)
{
	i32 new_position = position() + distance;

	if (new_position < 0 || new_position >= campaign().get_map_count() || distance == 0)
		return;
	remember_all();
	multiple()->move_map(m_map_id, new_position);
}

// The objects of the second level go with it, and with them the players who had nothing else.
void editor::t_document::set_num_levels(i32 count)
{
	if (map().get_num_levels() == count)
		return;
	remember();
	if (count == 1)
	{
		i32 next;

		for (i32 id = map().get_first_object_id(); id != -1; id = next)
		{
			next = map().get_next_object_id(id);
			if (map().get_object_pos(id).level == 1)
				take_object(map(), id);
		}
	}
	map().set_num_levels(count);
}

void editor::t_document::save(std::string const& path)
{
	std::string name = fs::path(path).stem().string();

	if (auto* multi = multiple(); multi && !multi->is_name_set())
	{
		remember();
		multi->set_name(name, true);
	}
	else if (!multi && !map().is_map_name_set())
	{
		remember();
		map().set_map_name(name);
	}
	save_campaign(path, campaign());
	m_path = path;
	m_saved = m_number;
}

void editor::t_document::add_change(t_change change)
{
	m_past.push_back(std::move(change));
	if (m_past.size() > k_history_size)
		m_past.pop_front();
	m_number = m_next++;
	m_future.clear();
}

void editor::t_document::remember()
{
	t_change change{ m_number, nullptr };

	if (has_map())
	{
		change.map_id = m_map_id;
		change.map = std::make_unique<t_editor_adventure_map>(map());
	}
	if (auto* multi = multiple())
		change.frame = std::make_shared<t_change::t_frame>(*multi);
	add_change(std::move(change));
}

void editor::t_document::remember_all()
{
	add_change({ m_number, snapshot(campaign()) });
}

void editor::t_document::step(std::deque<t_change>& from, std::deque<t_change>& to)
{
	if (from.empty())
		return;
	auto change = std::move(from.back());

	from.pop_back();
	std::swap(change.number, m_number);
	if (change.campaign)
	{
		std::swap(change.campaign, m_campaign);
		auto const& before = *change.campaign;
		bool stays = false;

		for (i32 i = 0; i < campaign().get_map_count(); ++i)
			stays = stays || campaign().get_map_id(i) == m_map_id;
		// The scenario may have left with the campaign that had it.
		if (!stays)
			m_map_id = m_map_id == -1 ? -1 : neighbor(before, m_map_id);
		if (m_map_id == -1 && campaign().get_map_count())
			select(0);
	}
	else
	{
		if (change.map)
			std::swap(*change.map, campaign().get_map(change.map_id));
		if (auto* multi = multiple())
		{
			auto present = std::make_shared<t_change::t_frame>(*multi);

			change.frame->apply(*multi);
			change.frame = std::move(present);
		}
	}
	to.push_back(std::move(change));
}

void editor::t_document::undo()
{
	step(m_past, m_future);
}

void editor::t_document::redo()
{
	step(m_future, m_past);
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
	add_change({ m_number, std::move(m_campaign) });
	m_campaign = std::move(changed);
}
