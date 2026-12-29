// An open campaign. Scenarios stay selected by their map number when their order changes.
#ifndef EDITOR_DOCUMENT_H
#define EDITOR_DOCUMENT_H

#include <deque>
#include <memory>
#include <string>

#include "editor_campaign.h"

namespace editor
{
	std::unique_ptr<t_editor_campaign> open_campaign(std::string const& path);
	void save_campaign(std::string const& path, t_editor_campaign& campaign);

	class t_document
	{
	public:
		explicit t_document(std::unique_ptr<t_editor_campaign> campaign, std::string path = {});

		t_editor_campaign& campaign() const { return *m_present.campaign; }
		t_editor_multi_scenario_campaign* multiple() const;
		t_editor_adventure_map& map() const { return campaign().get_map(m_present.map_id); }
		i32 position() const { return campaign().get_map_position(m_present.map_id); }
		void select(i32 position);
		void insert(t_editor_adventure_map const& map);
		void remove();
		void move(i32 distance);

		std::string const& path() const { return m_path; }
		bool modified() const { return m_present.number != m_saved; }
		void save(std::string const& path);
		void export_text(std::string const& path) const;
		void import_text(std::string const& path);

		// One checkpoint before a command or a whole brush stroke.
		void remember();
		bool can_undo() const { return !m_past.empty(); }
		bool can_redo() const { return !m_future.empty(); }
		void undo();
		void redo();

	private:
		struct t_revision
		{
			std::unique_ptr<t_editor_campaign> campaign;
			i32 map_id;
			u64 number;
		};

		std::string m_path;
		t_revision m_present;
		std::deque<t_revision> m_past;
		std::deque<t_revision> m_future;
		u64 m_saved = 0;
		u64 m_next = 1;
	};
}

#endif
