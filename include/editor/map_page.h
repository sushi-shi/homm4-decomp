#ifndef EDITOR_MAP_PAGE_H
#define EDITOR_MAP_PAGE_H

#include <memory>
#include <string>
#include <vector>

#include "dialogs/Dialog.h"
#include "editor_adventure_map.h"
#include "editor_layout.h"

namespace editor
{
	// All pages edit a copy, each in its onOK. edit_adventure_map.cpp has the sheet, and asks some of the pages before.
	class t_map_page : public dialogs::Page
	{
	public:
		t_map_page(i32 id, t_editor_adventure_map& map, std::string const& table = {}) : Page(id), m_map(map)
		{
			translate_dialog(*this, table);
		}

		bool changed() const { return m_changed; }

	protected:
		bool checked(i32 id) const { return get<dialogs::Button>(id).check() != 0; }
		void check(i32 id, bool state) { get<dialogs::Button>(id).setCheck(state); }

		t_editor_adventure_map& m_map;
		bool m_changed = false;
	};

	using t_map_pages = std::vector<std::unique_ptr<t_map_page>>;

	std::unique_ptr<t_map_page> artifact_priorities(t_editor_adventure_map& map);
	std::unique_ptr<t_map_page> carryover_artifacts(t_editor_adventure_map& map);
	// The heroes, spells, skills and artifacts that are allowed.
	void add_map_choices(t_map_pages& pages, t_editor_adventure_map& map);
}

#endif
