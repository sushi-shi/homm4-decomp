// An open campaign. A scenario stays selected by its map number when the order changes.
#ifndef EDITOR_DOCUMENT_H
#define EDITOR_DOCUMENT_H

#include <deque>
#include <memory>
#include <string>

#include "editor_campaign.h"

namespace editor
{
	// They throw t_campaign_file_error for what is in the file (campaign_io.h) and std::runtime_error for what is wrong
	// with the file itself.
	std::unique_ptr<t_editor_campaign> open_campaign(std::string const& path);
	std::unique_ptr<t_editor_single_scenario_campaign> open_scenario(std::string const& path);
	void save_campaign(std::string const& path, t_editor_campaign& campaign);

	class t_document
	{
	public:
		// The title is for as long as the campaign has no file.
		explicit t_document(std::unique_ptr<t_editor_campaign> campaign, std::string path = {}, std::string title = {});

		t_editor_campaign& campaign() const { return *m_campaign; }
		t_editor_multi_scenario_campaign* multiple() const;
		// The player can take the last scenario out of a campaign. Then nothing below has a map to work on.
		bool has_map() const { return m_map_id != -1; }
		i32 map_id() const { return m_map_id; }
		t_editor_adventure_map& map() const { return campaign().get_map(m_map_id); }
		i32 position() const { return campaign().get_map_position(m_map_id); }
		void select(i32 position);
		// Behind the last one. It is shown then.
		void add(t_editor_adventure_map const& map);
		void remove();
		void move(i32 distance);
		void set_num_levels(i32 count);

		std::string const& path() const { return m_path; }
		// The name of the file, or the title.
		std::string name() const;
		bool modified() const { return m_number != m_saved; }
		void save(std::string const& path);
		void export_text(std::string const& path) const;
		void import_text(std::string const& path);

		// One checkpoint before a command or a whole brush stroke, of the scenario that is shown and of what belongs to
		// the campaign as a whole. A command that changes other scenarios too, or which ones there are, needs the other
		// function.
		void remember();
		void remember_all();
		bool can_undo() const { return !m_past.empty(); }
		bool can_redo() const { return !m_future.empty(); }
		// They stay with the scenario that is shown, as the original does, even if they change another one. Only if it is
		// gone the next one is shown.
		void undo();
		void redo();

	private:
		// What a command has changed, as it was before:
		//
		//     m_past                          now                        m_future
		//     [map 0] [map 2] [campaign] ---> m_campaign, m_number ---> [map 1]
		//
		// A step trades the entry with the present, and it goes to the other side.
		struct t_change
		{
			struct t_frame;

			u64 number;
			std::unique_ptr<t_editor_campaign> campaign; // all of it, or else one map and the frame around the maps
			i32 map_id = -1;
			std::unique_ptr<t_editor_adventure_map> map = nullptr;
			std::shared_ptr<t_frame> frame = nullptr;
		};

		void add_change(t_change change);
		void step(std::deque<t_change>& from, std::deque<t_change>& to);
		static i32 neighbor(t_editor_campaign const& campaign, i32 map_id);

		std::string m_path;
		std::string m_title;
		std::unique_ptr<t_editor_campaign> m_campaign;
		i32 m_map_id = -1;
		std::deque<t_change> m_past;
		std::deque<t_change> m_future;
		u64 m_number = 0;
		u64 m_saved = 0;
		u64 m_next = 1;
	};
}

#endif
