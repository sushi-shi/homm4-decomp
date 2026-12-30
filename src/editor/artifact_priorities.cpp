#include "precompiled.h"

#include "map_page.h"

#include <algorithm>
#include <bitset>

#include "artifact_properties.h"
#include "campaign_editor_strings.h"
#include "dialogs/MainWindow.h"
#include "editor_artifact.h"
#include "inventory.h"
#include "replace_keywords.h"
#include "spell_ai_importance_map.h"
#include "spell_properties.h"

namespace editor
{
	namespace
	{
		using namespace dialogs;

		// Scrolls and parchments have an independent priority for each spell.
		// An ordinary artifact has just one entry, identified by its type.
		struct t_priority
		{
			t_artifact_type type;
			t_spell spell;
			t_ai_importance importance;

			std::string label() const
			{
				std::string name;
				if (spell == k_spell_none)
					name = get_artifact_type_name(type);
				else
				{
					auto item = create_artifact(type);

					dynamic_cast<t_editor_spell_artifact&>(*item).set_spell(spell);
					name = item->get_name();
				}

				return replace_keywords(k_artifact_ai_importance_format_str, "%artifact", name, "%importance",
				                        importance == k_ai_importance_high ? k_ai_importance_high_str : k_ai_importance_vital_str);
			}
		};

		class t_priority_page : public t_map_page
		{
		public:
			explicit t_priority_page(t_editor_adventure_map& map)
				: t_map_page(IDD_MAP_PROPERTIES_ARTIFACT_AI_IMPORTANCE, map), m_list(get<List>(IDC_AI_IMPORTANCE_LIST))
			{
				onSelect(IDC_AI_IMPORTANCE_LIST, &t_priority_page::update);
				onDoubleClick(IDC_AI_IMPORTANCE_LIST, &t_priority_page::edit);
				onKey(IDC_AI_IMPORTANCE_LIST, &t_priority_page::key);
				onClick(IDC_ADD_AI_IMPORTANCE, &t_priority_page::add);
				onClick(IDC_EDIT_BUTTON, &t_priority_page::edit);
				onClick(IDC_REMOVE_BUTTON, &t_priority_page::remove_one);
			}

		private:
			List& m_list;
			std::vector<t_priority> m_items;

			void onInit() override
			{
				for (auto [type, importance] : m_map.get_artifact_ai_importance_map())
					m_items.push_back({ type, k_spell_none, importance });
				for (auto [spell, importance] : m_map.get_parchment_ai_importance_map())
					m_items.push_back({ k_artifact_parchment, spell, importance });
				for (auto [spell, importance] : m_map.get_scroll_ai_importance_map())
					m_items.push_back({ k_artifact_scroll, spell, importance });
				fill();
			}

			void onOK() override
			{
				t_artifact_ai_importance_map artifacts;
				t_spell_ai_importance_map parchments;
				t_spell_ai_importance_map scrolls;

				for (auto const& item : m_items)
					if (item.spell == k_spell_none)
						artifacts[item.type] = item.importance;
					else if (item.type == k_artifact_parchment)
						parchments[item.spell] = item.importance;
					else
						scrolls[item.spell] = item.importance;
				if (artifacts != m_map.get_artifact_ai_importance_map())
				{
					m_map.set_artifact_ai_importance_map(artifacts);
					m_changed = true;
				}
				if (parchments != m_map.get_parchment_ai_importance_map())
				{
					m_map.set_parchment_ai_importance_map(parchments);
					m_changed = true;
				}
				if (scrolls != m_map.get_scroll_ai_importance_map())
				{
					m_map.set_scroll_ai_importance_map(scrolls);
					m_changed = true;
				}
			}

			void update()
			{
				control(IDC_EDIT_BUTTON).enable(m_list.selected() >= 0);
				control(IDC_REMOVE_BUTTON).enable(m_list.selected() >= 0);
			}

			// The list sorts its labels. Follow the selected item when a
			// change of importance moves it to another row.
			void fill(i32 selected = -1)
			{
				m_list.clear();
				for (i32 i = 0; i < i32(m_items.size()); ++i)
					m_list.setItemData(m_list.add(m_items[i].label()), i);
				if (m_list.count() > 0)
					m_list.select(selected >= 0 ? m_list.itemWith(selected) : 0);
				update();
			}

			void add()
			{
				t_artifact_set available;
				std::bitset<k_spell_count> parchments;
				for (i32 i = 0; i < k_artifact_type_count; ++i)
					available[i] = !is_cut(t_artifact_type(i));
				for (i32 i = 0; i < k_spell_count; ++i)
					parchments[i] = is_teachable(t_spell(i));
				auto scrolls = parchments;

				for (auto const& item : m_items)
					if (item.spell == k_spell_none)
						available.reset(item.type);
					else if (item.type == k_artifact_parchment)
						parchments.reset(item.spell);
					else
						scrolls.reset(item.spell);

				if (parchments.none())
					available.reset(k_artifact_parchment);
				if (scrolls.none())
					available.reset(k_artifact_scroll);

				t_priority item{ k_artifact_none, k_spell_none, k_ai_importance_high };
				if (!choose_artifact_priority(available, item.type, item.importance))
					return;
				if (item.type == k_artifact_parchment || item.type == k_artifact_scroll)
					if (!choose_spell(item.spell, item.type == k_artifact_parchment ? parchments : scrolls))
						return;
				m_items.push_back(item);
				fill(i32(m_items.size()) - 1);
			}

			void edit()
			{
				if (m_list.selected() < 0)
					return;
				i32 index = m_list.itemData(m_list.selected());
				MenuItemTemplate const rows[] = {
					{ 0, MenuItemKind::Command, ID_AI_IMPORTANCE_HIGH },
					{ 0, MenuItemKind::Command, ID_AI_IMPORTANCE_VITAL },
				};
				Menu menu(rows);

				menu.setTexts({ k_ai_importance_high_str, k_ai_importance_vital_str });
				switch (runContextMenu(menu))
				{
				case ID_AI_IMPORTANCE_HIGH: m_items[index].importance = k_ai_importance_high; break;
				case ID_AI_IMPORTANCE_VITAL: m_items[index].importance = k_ai_importance_vital; break;
				default: return;
				}
				fill(index);
			}

			void remove_one()
			{
				i32 row = m_list.selected();

				if (row < 0)
					return;
				m_items.erase(m_items.begin() + m_list.itemData(row));
				fill();
				if (m_list.count() > 0)
					m_list.select(std::min(row, m_list.count() - 1));
			}

			bool key(KeyPress press)
			{
				if (press.key != Key::Delete || m_list.selected() < 0)
					return false;
				remove_one();
				return true;
			}
		};
	}

	std::unique_ptr<t_map_page> artifact_priorities(t_editor_adventure_map& map)
	{
		return std::make_unique<t_priority_page>(map);
	}
}
