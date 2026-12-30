// The lists of events, on the Events pages of objects and of the map.
#include "precompiled.h"

#include "events.h"

#include <algorithm>
#include <iterator>
#include <span>
#include <string>
#include <type_traits>
#include <vector>

#include "army_scriptable_event.h"
#include "campaign_editor_strings.h"
#include "complex_scriptable_event_category.h"
#include "edit_context.h"
#include "edit_event.h"
#include "edit_object.h"
#include "editor_abstract_scriptable_army.h"
#include "editor_abstract_scriptable_hero.h"
#include "editor_garrisoned_adv_object.h"
#include "editor_layout.h"
#include "editor_ownable_scriptable_stationary_adv_object.h"
#include "editor_town.h"
#include "inventory.h"
#include "map_page.h"
#include "replace_keywords.h"
#include "string_insensitive_compare.h"

namespace editor
{
	namespace
	{
		using namespace dialogs;

		// Timed events are in the order of their days, and the player drags those of one day to another place among them.
		// All others are in the order of their names:
		//
		//     1: Winter begins    <-+        Ambush
		//     1: The dragons come --+        dragon attack
		//     7: The last battle             Winter
		//
		// The vector has the order of the list, from the beginning on.
		template <class t_event>
		class t_event_list_dialog : public Dialog
		{
			static constexpr bool k_timed = std::is_base_of_v<t_editor_timed_event, t_event>;
			static constexpr i32 k_list = k_timed ? IDC_TIMED_EVENT_LIST : IDC_EVENT_LIST;

		public:
			t_event_list_dialog(i32 resource, t_script_context where, t_edit_script_context_info const& context, std::vector<t_event>& events)
				: Dialog(resource), m_where(where), m_context(context), m_events(events), m_list(get<List>(k_list))
			{
				translate_dialog(*this);
				onDoubleClick(k_list, &t_event_list_dialog::on_edit_clicked);
				onClick(IDC_EDIT_BUTTON, &t_event_list_dialog::on_edit_clicked);
				onClick(IDC_NEW_BUTTON, &t_event_list_dialog::on_new_clicked);
				onClick(IDC_REMOVE_BUTTON, &t_event_list_dialog::on_remove_clicked);
				onClick(IDC_REMOVE_ALL_BUTTON, &t_event_list_dialog::on_remove_all_clicked);
				onSelect(k_list, &t_event_list_dialog::on_selection_changed);
				onKey(k_list, &t_event_list_dialog::on_key);
				if constexpr (k_timed)
				{
					m_list.setDrag([this](i32 from, i32 to) {
						return m_events[from].get_first_occurrence() == m_events[to].get_first_occurrence();
					});
					onMove(k_list, &t_event_list_dialog::on_drop);
				}
			}

		private:
			t_script_context m_where;
			t_edit_script_context_info const& m_context;
			std::vector<t_event>& m_events;
			List& m_list;

			static bool is_before(t_event const& left, t_event const& right)
			{
				if constexpr (k_timed)
					return left.get_first_occurrence() < right.get_first_occurrence();
				else
					return string_insensitive_compare(left.get_name(), right.get_name()) < 0;
			}

			static std::string get_description(t_event const& event)
			{
				if constexpr (k_timed)
					return replace_keywords(k_timed_event_description_fmt_str, "%day", std::to_string(event.get_first_occurrence()),
					                        "%event_name", event.get_name());
				else
					return event.get_name();
			}

			i32 place_for(t_event const& event) const
			{
				return i32(std::upper_bound(m_events.begin(), m_events.end(), event, is_before) - m_events.begin());
			}

			void onInit() override
			{
				std::stable_sort(m_events.begin(), m_events.end(), is_before);
				for (auto const& event : m_events)
					m_list.add(get_description(event));
				on_selection_changed();
			}

			void on_selection_changed()
			{
				control(IDC_EDIT_BUTTON).enable(m_list.selected() >= 0);
				control(IDC_REMOVE_BUTTON).enable(m_list.selected() >= 0);
				control(IDC_REMOVE_ALL_BUTTON).enable(!m_events.empty());
			}

			void on_drop(i32 from, i32 to)
			{
				auto const events = m_events.begin();

				if (from < to)
					std::rotate(events + from, events + from + 1, events + to + 1);
				else
					std::rotate(events + to, events + from, events + from + 1);
			}

			void on_edit_clicked()
			{
				i32 const index = m_list.selected();

				if (index < 0)
					return;
				auto& event = m_events[index];
				t_event const before = event;

				if (!edit_event(event, m_where, m_context))
					return;
				i32 place = index;

				// Retail bug: the changed event is among those that are searched for its new place. Changing day 5 to 1 in
				// [3, 5] leaves [3, 1], and renaming E to A in [C, E] leaves [C, A].
				if (is_before(before, event) || is_before(event, before))
				{
					place = place_for(event);
					if (place > index)
						--place;
				}
				m_list.removeItem(index);
				m_list.insert(place, get_description(event));
				m_list.select(place);
				on_drop(index, place);
			}

			void on_new_clicked()
			{
				t_event event;

				if (!create_event(event, m_where, m_context))
					return;
				i32 const place = place_for(event);

				m_list.insert(place, get_description(event));
				m_list.select(place);
				m_events.insert(m_events.begin() + place, event);
				on_selection_changed();
			}

			void on_remove_clicked()
			{
				i32 const index = m_list.selected();

				m_list.removeItem(index);
				m_events.erase(m_events.begin() + index);
				m_list.select(std::min(index, m_list.count() - 1));
				on_selection_changed();
			}

			void on_remove_all_clicked()
			{
				m_list.clear();
				m_events.clear();
				on_selection_changed();
			}

			bool on_key(KeyPress press)
			{
				if (press.key != Key::Delete || m_list.selected() < 0)
					return false;
				on_remove_clicked();
				return true;
			}
		};

		// The events that every object of a class has, by the number that the game knows them by.
		class t_built_in_event_list_dialog : public Dialog
		{
		public:
			t_built_in_event_list_dialog(i32 resource, std::span<t_external_string const* const> names, t_script_context (*where)(i32 event),
			                t_edit_script_context_info const& context, std::vector<t_editor_ownable_built_in_event>& events)
				: Dialog(resource), m_where(where), m_context(context), m_events(events), m_list(get<List>(IDC_EVENT_LIST))
			{
				translate_dialog(*this);
				for (auto const* name : names)
					m_list.add(*name);
				onDoubleClick(IDC_EVENT_LIST, &t_built_in_event_list_dialog::on_edit_clicked);
				onClick(IDC_EDIT_BUTTON, &t_built_in_event_list_dialog::on_edit_clicked);
				onSelect(IDC_EVENT_LIST, &t_built_in_event_list_dialog::on_selection_changed);
			}

		private:
			t_script_context (*m_where)(i32 event);
			t_edit_script_context_info const& m_context;
			std::vector<t_editor_ownable_built_in_event>& m_events;
			List& m_list;

			void onInit() override { on_selection_changed(); }
			void on_selection_changed() { control(IDC_EDIT_BUTTON).enable(m_list.selected() >= 0); }

			void on_edit_clicked()
			{
				i32 const index = m_list.selected();

				if (index >= 0)
					edit_event(m_events[index], m_where(index), m_context);
			}
		};

		// The lists of a page, of which its combo shows one:
		//
		//     Category: [Timed Events     v]
		//     ------------------------------
		//     | 1: Winter begins           |   in place of IDC_PANE
		//     | 7: The last battle         |
		//     +----------------------------+
		//     [New...] [Edit...] [Remove] ..
		class t_categories
		{
		public:
			explicit t_categories(Page& page) : m_page(page), m_combo(page.get<Combo>(IDC_EVENT_CATEGORY))
			{
				page.on(Event::Select, IDC_EVENT_CATEGORY, [this](i32, i32) {
					show();
					return true;
				});
			}

			void add(std::string const& name, std::unique_ptr<Dialog> list)
			{
				m_combo.add(name);
				list->create(m_page);
				list->placeAt(m_page.control(IDC_PANE));
				m_lists.push_back(std::move(list));
			}

			// When all are there.
			void start()
			{
				m_page.control(IDC_PANE).remove();
				m_combo.select(0);
				show();
			}

		private:
			Page& m_page;
			Combo& m_combo;
			std::vector<std::unique_ptr<Dialog>> m_lists;

			void show()
			{
				for (i32 i = 0; i < i32(m_lists.size()); ++i)
					m_lists[i]->show(i == m_combo.selected());
			}
		};

		// What an object's Events page is made of, and the names of the events that every such object has.
		template <class t_object>
		struct t_complex_scriptable_traits;

		template <>
		struct t_complex_scriptable_traits<t_editor_abstract_scriptable_army>
		{
			static constexpr i32 page = IDD_ARMY_EVENTS;
			static constexpr i32 built_in_list = IDD_ARMY_BUILT_IN_EVENT_LIST;
			static constexpr i32 timed_list = IDD_ARMY_TIMED_EVENT_LIST;
			static constexpr i32 named_list = IDD_ARMY_NAMED_EVENT_LIST;
			static constexpr t_script_context where = k_script_context_army;
			static constexpr t_external_string const* names[] = { &k_army_event_begin_combat_str, &k_army_event_lose_combat_str,
			                                                      &k_army_event_win_combat_str };
			static_assert(std::size(names) == k_army_scriptable_event_count);
		};

		template <>
		struct t_complex_scriptable_traits<t_editor_abstract_scriptable_hero>
		{
			static constexpr i32 page = IDD_HERO_EVENTS;
			static constexpr i32 built_in_list = IDD_HERO_BUILT_IN_EVENT_LIST;
			static constexpr i32 timed_list = IDD_HERO_TIMED_EVENT_LIST;
			static constexpr i32 named_list = IDD_HERO_NAMED_EVENT_LIST;
			static constexpr t_script_context where = k_script_context_hero;
			static constexpr t_external_string const* names[] = { &k_hero_event_begin_combat_str, &k_hero_event_lose_combat_str,
			                                                      &k_hero_event_win_combat_str };
			static_assert(std::size(names) == k_hero_scriptable_event_count);
		};

		template <>
		struct t_complex_scriptable_traits<t_editor_garrisoned_adv_object>
		{
			static constexpr i32 page = IDD_GARRISON_EVENTS;
			static constexpr i32 built_in_list = IDD_GARRISON_BUILT_IN_EVENT_LIST;
			static constexpr i32 timed_list = IDD_GARRISON_TIMED_EVENT_LIST;
			static constexpr i32 named_list = IDD_GARRISON_NAMED_EVENT_LIST;
			static constexpr t_script_context where = k_script_context_garrison;
			static constexpr t_external_string const* names[] = { &k_garrison_event_begin_combat_str, &k_garrison_event_lose_combat_str,
			                                                      &k_garrison_event_win_combat_str, &k_garrison_event_entered_str };
			static_assert(std::size(names) == k_garrison_scriptable_event_count);
		};

		template <>
		struct t_complex_scriptable_traits<t_editor_town_base>
		{
			static constexpr i32 page = IDD_TOWN_EVENTS;
			static constexpr i32 built_in_list = IDD_TOWN_BUILT_IN_EVENT_LIST;
			static constexpr i32 timed_list = IDD_TOWN_TIMED_EVENT_LIST;
			static constexpr i32 named_list = IDD_TOWN_NAMED_EVENT_LIST;
			static constexpr t_script_context where = k_script_context_town;
			static constexpr t_external_string const* names[] = { &k_town_event_begin_combat_str, &k_town_event_lose_combat_str,
			                                                      &k_town_event_win_combat_str, &k_town_event_entered_str };
			static_assert(std::size(names) == k_town_scriptable_event_count);
		};

		// An army, a hero, a garrison or a town. The page edits copies of the events. Opening it orders them, so that OK can
		// change an object of which the player changed nothing.
		template <class t_object>
		class t_complex_scriptable_properties_events_page : public t_object_page
		{
			using t_traits = t_complex_scriptable_traits<t_object>;

		public:
			t_complex_scriptable_properties_events_page(t_object& object, t_edit_script_context_info const& context)
				: t_object_page(t_traits::page), m_object(object), m_context(context), m_categories(*this)
			{
				translate_dialog(*this);
			}

		private:
			t_object& m_object;
			t_edit_script_context_info const& m_context;
			std::vector<t_editor_ownable_built_in_event> m_built_in;
			std::vector<t_editor_ownable_timed_event> m_timed;
			std::vector<t_editor_ownable_triggerable_event> m_triggerable;
			std::vector<t_editor_ownable_continuous_event> m_continuous;
			t_categories m_categories;

			void onInit() override
			{
				for (i32 i = 0; i < i32(std::size(t_traits::names)); ++i)
					m_built_in.push_back(m_object.get_built_in_event(i));
				m_timed = m_object.get_timed_events();
				m_triggerable = m_object.get_triggerable_events();
				m_continuous = m_object.get_continuous_events();

				m_categories.add(get_event_category_name(k_event_category_built_in),
				                 std::make_unique<t_built_in_event_list_dialog>(t_traits::built_in_list, t_traits::names, &t_object::get_script_context,
				                                                   m_context, m_built_in));
				add(k_event_category_timed, t_traits::timed_list, m_timed);
				add(k_event_category_triggerable, t_traits::named_list, m_triggerable);
				add(k_event_category_continuous, t_traits::named_list, m_continuous);
				m_categories.start();
			}

			template <class t_event>
			void add(t_event_category category, i32 list, std::vector<t_event>& events)
			{
				m_categories.add(get_event_category_name(category),
				                 std::make_unique<t_event_list_dialog<t_event>>(list, t_traits::where, m_context, events));
			}

			void onOK() override
			{
				for (i32 i = 0; i < i32(m_built_in.size()); ++i)
					if (!(m_built_in[i] == m_object.get_built_in_event(i)))
					{
						m_object.set_built_in_event(i, m_built_in[i]);
						m_changed = true;
					}
				if (m_timed != m_object.get_timed_events())
				{
					m_object.set_timed_events(m_timed);
					m_changed = true;
				}
				if (m_triggerable != m_object.get_triggerable_events())
				{
					m_object.set_triggerable_events(m_triggerable);
					m_changed = true;
				}
				if (m_continuous != m_object.get_continuous_events())
				{
					m_object.set_continuous_events(m_continuous);
					m_changed = true;
				}
			}
		};

		struct t_events_page_base
		{
			t_town_context town;
		};

		class t_town_events_page : private t_events_page_base, public t_complex_scriptable_properties_events_page<t_editor_town_base>
		{
		public:
			t_town_events_page(t_editor_town_base& object, t_edit_script_context_info const& context, t_town_type type)
				: t_events_page_base{ { context, type } }, t_complex_scriptable_properties_events_page(object, town)
			{
			}
		};

		// A dwelling, a shipyard, a windmill ... has only events that scripts trigger.
		class t_editor_ownable_scriptable_stationary_adv_object_events_page : public t_object_page
		{
		public:
			t_editor_ownable_scriptable_stationary_adv_object_events_page(t_editor_ownable_scriptable_stationary_adv_object& object, t_edit_script_context_info const& context)
				: t_object_page(IDD_OWNABLE_SCRIPTABLE_EVENTS), m_object(object), m_events(object.get_triggerable_events()),
				  m_list(IDD_OWNABLE_SCRIPTABLE_EVENT_LIST, object.get_script_context(), context, m_events)
			{
				translate_dialog(*this);
			}

		private:
			t_editor_ownable_scriptable_stationary_adv_object& m_object;
			std::vector<t_editor_ownable_triggerable_event> m_events;
			t_event_list_dialog<t_editor_ownable_triggerable_event> m_list;

			void onInit() override { place_panel(*this, IDC_PANE, m_list); }

			void onOK() override
			{
				m_changed = m_events != m_object.get_triggerable_events();
				if (m_changed)
					m_object.set_triggerable_events(m_events);
			}
		};

		class t_map_events_page : public t_map_page
		{
		public:
			t_map_events_page(t_editor_adventure_map& map, t_edit_script_context_info const& context)
				: t_map_page(IDD_MAP_PROPERTIES_EVENTS, map), m_context(context), m_categories(*this)
			{
			}

		private:
			t_edit_script_context_info const& m_context;
			t_editor_adventure_map::t_timed_event_list m_timed;
			t_editor_adventure_map::t_triggerable_event_list m_triggerable;
			t_editor_adventure_map::t_continuous_event_list m_continuous;
			t_editor_adventure_map::t_placed_event_list m_placed;
			t_categories m_categories;

			void onInit() override
			{
				m_timed = m_map.get_timed_events();
				m_triggerable = m_map.get_triggerable_events();
				m_continuous = m_map.get_continuous_events();
				m_placed = m_map.get_placed_events();

				add(k_event_category_timed_str, IDD_TIMED_EVENT_LIST, k_script_context_global, m_timed);
				add(k_event_category_triggerable_str, IDD_NAMED_EVENT_LIST, k_script_context_global, m_triggerable);
				add(k_event_category_continuous_str, IDD_NAMED_EVENT_LIST, k_script_context_global, m_continuous);
				add(k_event_category_placed_str, IDD_NAMED_EVENT_LIST, k_script_context_adv_object, m_placed);
				m_categories.start();
			}

			template <class t_event>
			void add(std::string const& name, i32 list, t_script_context where, std::vector<t_event>& events)
			{
				m_categories.add(name, std::make_unique<t_event_list_dialog<t_event>>(list, where, m_context, events));
			}

			void onOK() override
			{
				if (m_timed != m_map.get_timed_events())
				{
					m_map.swap_timed_events(m_timed);
					m_changed = true;
				}
				if (m_triggerable != m_map.get_triggerable_events())
				{
					m_map.swap_triggerable_events(m_triggerable);
					m_changed = true;
				}
				if (m_continuous != m_map.get_continuous_events())
				{
					m_map.swap_continuous_events(m_continuous);
					m_changed = true;
				}
				if (m_placed != m_map.get_placed_events())
				{
					m_map.swap_placed_events(m_placed);
					m_changed = true;
				}
			}
		};
	}

	std::unique_ptr<t_object_page> events_page(t_editor_abstract_scriptable_army& army, t_edit_script_context_info const& context)
	{
		return std::make_unique<t_complex_scriptable_properties_events_page<t_editor_abstract_scriptable_army>>(army, context);
	}

	std::unique_ptr<t_object_page> events_page(t_editor_abstract_scriptable_hero& hero, t_edit_script_context_info const& context)
	{
		return std::make_unique<t_complex_scriptable_properties_events_page<t_editor_abstract_scriptable_hero>>(hero, context);
	}

	std::unique_ptr<t_object_page> events_page(t_editor_garrisoned_adv_object& object, t_edit_script_context_info const& context)
	{
		return std::make_unique<t_complex_scriptable_properties_events_page<t_editor_garrisoned_adv_object>>(object, context);
	}

	std::unique_ptr<t_object_page> events_page(t_editor_ownable_scriptable_stationary_adv_object& object,
	                                          t_edit_script_context_info const& context)
	{
		return std::make_unique<t_editor_ownable_scriptable_stationary_adv_object_events_page>(object, context);
	}

	std::unique_ptr<t_object_page> events_page(t_editor_town_base& town, t_edit_script_context_info const& context)
	{
		auto const* fixed = dynamic_cast<t_editor_town const*>(&town);

		return std::make_unique<t_town_events_page>(town, context, fixed ? fixed->get_type() : k_town_none);
	}

	std::unique_ptr<t_map_page> events_page(t_editor_adventure_map& map, t_edit_script_context_info const& context)
	{
		return std::make_unique<t_map_events_page>(map, context);
	}
}
