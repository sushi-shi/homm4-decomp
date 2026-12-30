#include "precompiled.h"

#include "edit_event.h"

#include <algorithm>
#include <bitset>
#include <climits>
#include <cstdlib>
#include <memory>
#include <optional>
#include <string>
#include <type_traits>

#include "campaign_editor_strings.h"
#include "control_items.h"
#include "convert_newlines.h"
#include "dialogs/Dialog.h"
#include "editor_layout.h"
#include "inventory.h"
#include "replace_keywords.h"
#include "scripts.h"

namespace editor
{
	namespace
	{
		using namespace dialogs;

		struct t_kind
		{
			i32 page;
			t_external_string const& name;
		};

		t_kind kind_of(t_editor_global_timed_event const&) { return { IDD_GLOBAL_TIMED_EVENT, k_timed_event_type_name_str }; }
		t_kind kind_of(t_editor_global_triggerable_event const&) { return { IDD_GLOBAL_CUSTOM_EVENT, k_triggerable_event_type_name_str }; }
		t_kind kind_of(t_editor_global_continuous_event const&) { return { IDD_GLOBAL_CUSTOM_EVENT, k_continuous_event_type_name_str }; }
		t_kind kind_of(t_editor_global_placed_event const&) { return { IDD_GLOBAL_PLACED_EVENT, k_placed_event_type_name_str }; }
		t_kind kind_of(t_editor_ownable_built_in_event const&) { return { IDD_OWNABLE_BUILT_IN_EVENT, k_built_in_event_type_name_str }; }
		t_kind kind_of(t_editor_ownable_timed_event const&) { return { IDD_OWNABLE_TIMED_EVENT, k_timed_event_type_name_str }; }
		t_kind kind_of(t_editor_ownable_triggerable_event const&)
		{
			return { IDD_OWNABLE_TRIGGERABLE_EVENT, k_triggerable_event_type_name_str };
		}
		t_kind kind_of(t_editor_ownable_continuous_event const&)
		{
			return { IDD_OWNABLE_CONTINUOUS_EVENT, k_continuous_event_type_name_str };
		}

		// A part that only some kinds of events have, or nullptr.
		template <class t_part, class t_event>
		t_part* part_of(t_event& event)
		{
			if constexpr (std::is_base_of_v<t_part, t_event>)
				return &event;
			else
				return nullptr;
		}

		// Check boxes with numbers behind one another, one for each member of a set.
		template <size_t t_count>
		void show_set(Dialog& dialog, i32 first, std::bitset<t_count> const& set)
		{
			for (i32 i = 0; i < i32(t_count); ++i)
				dialog.get<Button>(first + i).setCheck(set[i]);
		}

		template <size_t t_count>
		std::bitset<t_count> read_set(Dialog const& dialog, i32 first)
		{
			std::bitset<t_count> set;

			for (i32 i = 0; i < i32(t_count); ++i)
				set[i] = dialog.get<Button>(first + i).check() != 0;
			return set;
		}

		class t_general_page : public Page
		{
		public:
			template <class t_event>
			explicit t_general_page(t_event& event)
				: Page(kind_of(event).page), m_name(part_of<t_editor_named_event>(event)), m_days(part_of<t_editor_timed_event>(event)),
				  m_players(part_of<t_editor_global_player_filtered_event>(event)),
				  m_owners(part_of<t_editor_ownable_event_base>(event)),
				  m_turn(part_of<t_editor_ownable_continuous_event_base>(event))
			{
				translate_dialog(*this);
				if (m_name)
					onChange(IDC_NAME, &t_general_page::on_name_changed);
				if (m_days)
				{
					onFocusLost(IDC_FIRST_OCCURRENCE, &t_general_page::limit_day);
					onFocusLost(IDC_RECURRENCE_INTERVAL, &t_general_page::limit_interval);
					onClick(IDC_NEVER_RECUR, &t_general_page::on_recurrence_clicked);
					onClick(IDC_RECUR, &t_general_page::on_recurrence_clicked);
				}
				if (m_players)
					keep_one<k_max_players>(IDC_RED_PLAYER_CHECKBOX);
				if (m_owners)
					keep_one<k_player_color_count>(IDC_RED_PLAYER_CHECKBOX);
				if (m_players || m_owners)
					keep_one<k_event_player_type_count>(IDC_HUMAN_CHECKBOX);
			}

		private:
			t_editor_named_event* m_name;
			t_editor_timed_event* m_days;
			t_editor_global_player_filtered_event* m_players;
			t_editor_ownable_event_base* m_owners;
			t_editor_ownable_continuous_event_base* m_turn;
			bool m_recurs = false;

			void onInit() override
			{
				if (m_name)
					control(IDC_NAME).setText(m_name->get_name());
				if (m_days)
					init_days();
				if (m_players)
					show_filter(*m_players);
				if (m_owners)
					show_filter(*m_owners);
				if (m_turn)
					get<Button>(IDC_RUN_ONLY_DURING_OWNERS_TURN).setCheck(m_turn->get_run_only_during_owners_turn());
			}

			void onOK() override
			{
				if (m_name)
					m_name->set_name(control(IDC_NAME).text());
				if (m_days)
				{
					m_days->set_first_occurrence(std::clamp(get_window_int(control(IDC_FIRST_OCCURRENCE)), 1, SHRT_MAX));
					m_days->set_recurrence_interval(m_recurs ? std::clamp(get_window_int(control(IDC_RECURRENCE_INTERVAL)), 1, SHRT_MAX) : 0);
				}
				if (m_players)
					read_filter(*m_players);
				if (m_owners)
					read_filter(*m_owners);
				if (m_turn)
					m_turn->set_run_only_during_owners_turn(get<Button>(IDC_RUN_ONLY_DURING_OWNERS_TURN).check() != 0);
			}

			// The list and the scripts know an event by its name, so it cannot be left without one.
			void on_name_changed() { parent()->control(IDOK).enable(is_valid_event_name(control(IDC_NAME).text())); }

			void init_days()
			{
				i32 const interval = m_days->get_recurrence_interval();

				for (i32 id : { IDC_FIRST_OCCURRENCE, IDC_RECURRENCE_INTERVAL })
					get<Edit>(id).setLimit(5);
				for (i32 id : { IDC_FIRST_OCCURRENCE_SPIN, IDC_RECURRENCE_INTERVAL_SPIN })
					get<Spin>(id).setRange(1, SHRT_MAX);
				control(IDC_FIRST_OCCURRENCE).setText(std::to_string(m_days->get_first_occurrence()));
				m_recurs = interval > 0;
				get<Button>(m_recurs ? IDC_RECUR : IDC_NEVER_RECUR).setCheck(true);
				show_interval(interval);
			}

			void show_interval(i32 interval)
			{
				control(IDC_RECURRENCE_INTERVAL).enable(m_recurs);
				control(IDC_RECURRENCE_INTERVAL_SPIN).enable(m_recurs);
				control(IDC_RECURRENCE_INTERVAL).setText(m_recurs ? std::to_string(interval) : "");
			}

			void on_recurrence_clicked()
			{
				bool const recurs = get<Button>(IDC_RECUR).check() != 0;

				if (recurs == m_recurs)
					return;
				m_recurs = recurs;
				show_interval(1);
			}

			void limit_day() { limit_window_int(control(IDC_FIRST_OCCURRENCE), 1, SHRT_MAX); }
			void limit_interval() { limit_window_int(control(IDC_RECURRENCE_INTERVAL), 1, SHRT_MAX); }

			// The last box of a set that is on cannot be switched off.
			template <size_t t_count>
			void keep_one(i32 first)
			{
				for (i32 id = first; id < first + i32(t_count); ++id)
					on(Event::Click, id, [this, first, id](i32, i32) {
						if (read_set<t_count>(*this, first).none())
							get<Button>(id).setCheck(true);
						return true;
					});
			}

			void show_filter(auto const& filter)
			{
				show_set(*this, IDC_RED_PLAYER_CHECKBOX, filter.get_players());
				show_set(*this, IDC_HUMAN_CHECKBOX, filter.get_player_types());
			}

			template <class t_filter>
			void read_filter(t_filter& filter)
			{
				filter.set_players(read_set<typename t_filter::t_player_set().size()>(*this, IDC_RED_PLAYER_CHECKBOX));
				filter.set_player_types(read_set<k_event_player_type_count>(*this, IDC_HUMAN_CHECKBOX));
			}
		};

		struct t_material_row
		{
			i32 amount;
			i32 spin;
			i32 give; // and behind it to take
		};

		// By t_material.
		t_material_row const material_rows[k_material_count] = {
			{ IDC_GOLD_AMOUNT, IDC_GOLD_SPIN, IDC_GIVE_GOLD },
			{ IDC_WOOD_AMOUNT, IDC_WOOD_SPIN, IDC_GIVE_WOOD },
			{ IDC_ORE_AMOUNT, IDC_ORE_SPIN, IDC_GIVE_ORE },
			{ IDC_CRYSTAL_AMOUNT, IDC_CRYSTAL_SPIN, IDC_GIVE_CRYSTAL },
			{ IDC_SULFUR_AMOUNT, IDC_SULFUR_SPIN, IDC_GIVE_SULFUR },
			{ IDC_MERCURY_AMOUNT, IDC_MERCURY_SPIN, IDC_GIVE_MERCURY },
			{ IDC_GEMS_AMOUNT, IDC_GEMS_SPIN, IDC_GIVE_GEMS },
		};

		class t_discrete_event_properties_effects_page : public Page
		{
		public:
			explicit t_discrete_event_properties_effects_page(t_editor_discrete_event& event) : Page(IDD_EVENT_EFFECTS), m_event(event)
			{
				translate_dialog(*this);
				for (i32 i = 0; i < k_material_count; ++i)
					on(Event::FocusLost, material_rows[i].amount, [this, i](i32, i32) {
						limit_window_int(control(material_rows[i].amount), 0, get_material_range(t_material(i)).maximum);
						return true;
					});
			}

		private:
			t_editor_discrete_event& m_event;

			void onInit() override
			{
				control(IDC_EVENT_MESSAGE).setText(add_carriage_returns(m_event.get_message()));
				for (i32 i = 0; i < k_material_count; ++i)
				{
					auto const& row = material_rows[i];
					i32 const maximum = get_material_range(t_material(i)).maximum;
					i32 const amount = m_event.get_materials()[i];

					get<Edit>(row.amount).setLimit(i32(std::to_string(maximum).size()));
					get<Spin>(row.spin).setRange(0, std::min(maximum, SHRT_MAX));
					control(row.amount).setText(std::to_string(std::abs(amount)));
					setRadio(row.give, amount < 0);
				}
			}

			void onOK() override
			{
				m_event.set_message(remove_carriage_returns(control(IDC_EVENT_MESSAGE).text()));
				for (i32 i = 0; i < k_material_count; ++i)
				{
					auto const& row = material_rows[i];
					i32 const amount = std::clamp(get_window_int(control(row.amount)), 0, get_material_range(t_material(i)).maximum);

					m_event.get_materials()[i] = radio(row.give) == 0 ? amount : -amount;
				}
			}
		};

		class t_script_event_properties_script_page : public Page
		{
		public:
			t_script_event_properties_script_page(t_editor_script_event& event, t_script_context where, t_edit_script_context_info const& context)
				: Page(IDD_EVENT_SCRIPT), m_event(event), m_where(where), m_context(context)
			{
				translate_dialog(*this);
			}

		private:
			t_editor_script_event& m_event;
			t_script_context m_where;
			t_edit_script_context_info const& m_context;
			std::unique_ptr<t_action_pane> m_script;

			void onInit() override
			{
				m_script = action_pane(m_event.get_script(), m_where, m_context);
				place_panel(*this, IDC_PANE, *m_script);
			}

			bool onLeave() override { return m_script->apply(); }
			void onOK() override { m_event.set_script(m_script->value()); }
		};

		template <class t_event>
		bool run(t_event& event, t_script_context where, t_edit_script_context_info const& context)
		{
			t_general_page general(event);
			std::optional<t_discrete_event_properties_effects_page> effects;
			t_script_event_properties_script_page script(event, where, context);
			Sheet sheet(replace_keywords(k_object_properties_fmt_str, "%type_name", kind_of(event).name));

			sheet.addPage(general);
			if (auto* discrete = part_of<t_editor_discrete_event>(event))
				sheet.addPage(effects.emplace(*discrete));
			sheet.addPage(script);
			return sheet.run() == IDOK;
		}
	}

	template <class t_event>
	bool edit_event(t_event& event, t_script_context where, t_edit_script_context_info const& context)
	{
		t_event const before = event;

		return run(event, where, context) && !(event == before);
	}

	template <class t_event>
	bool create_event(t_event& event, t_script_context where, t_edit_script_context_info const& context)
	{
		return run(event, where, context);
	}

	template bool edit_event(t_editor_global_timed_event&, t_script_context, t_edit_script_context_info const&);
	template bool edit_event(t_editor_global_triggerable_event&, t_script_context, t_edit_script_context_info const&);
	template bool edit_event(t_editor_global_continuous_event&, t_script_context, t_edit_script_context_info const&);
	template bool edit_event(t_editor_global_placed_event&, t_script_context, t_edit_script_context_info const&);
	template bool edit_event(t_editor_ownable_built_in_event&, t_script_context, t_edit_script_context_info const&);
	template bool edit_event(t_editor_ownable_timed_event&, t_script_context, t_edit_script_context_info const&);
	template bool edit_event(t_editor_ownable_triggerable_event&, t_script_context, t_edit_script_context_info const&);
	template bool edit_event(t_editor_ownable_continuous_event&, t_script_context, t_edit_script_context_info const&);

	template bool create_event(t_editor_global_timed_event&, t_script_context, t_edit_script_context_info const&);
	template bool create_event(t_editor_global_triggerable_event&, t_script_context, t_edit_script_context_info const&);
	template bool create_event(t_editor_global_continuous_event&, t_script_context, t_edit_script_context_info const&);
	template bool create_event(t_editor_global_placed_event&, t_script_context, t_edit_script_context_info const&);
	template bool create_event(t_editor_ownable_timed_event&, t_script_context, t_edit_script_context_info const&);
	template bool create_event(t_editor_ownable_triggerable_event&, t_script_context, t_edit_script_context_info const&);
	template bool create_event(t_editor_ownable_continuous_event&, t_script_context, t_edit_script_context_info const&);
}
