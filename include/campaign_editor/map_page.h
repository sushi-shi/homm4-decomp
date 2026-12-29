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
	// All pages edit a copy. The sheet validates the pages that were opened
	// before calling any of their onOK handlers.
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

		bool reject(i32 field, std::string const& message)
		{
			static_cast<dialogs::Sheet*>(parent())->setActivePage(*this);
			dialogs::messageBox(message, text(), dialogs::Buttons::OK, dialogs::Sign::Error);
			control(field).focus();
			return false;
		}

		t_editor_adventure_map& m_map;
		bool m_changed = false;
	};

	using t_map_pages = std::vector<std::unique_ptr<t_map_page>>;

	std::unique_ptr<t_map_page> artifact_priorities(t_editor_adventure_map& map);
	void add_map_choices(t_map_pages& pages, t_editor_adventure_map& map, bool campaign);
}

#endif
