#include "precompiled.h"

#include "edit_object.h"

#include <string>

#include "edit_adv_object_context.h"
#include "editor_carryover_hero.h"
#include "editor_layout.h"
#include "events.h"
#include "inventory.h"
#include "is_blank.h"

namespace
{
	using namespace dialogs;

	class t_general_page : public editor::t_object_page
	{
	public:
		t_general_page(t_editor_carryover_hero& object, t_edit_adv_object_context const& context)
			: t_object_page(IDD_CARRYOVER_HERO_PROPERTIES), m_object(object), m_context(context), m_patrol(object)
		{
			editor::translate_dialog(*this);
			onClick(IDC_ANY_HERO, &t_general_page::choose_kind);
			onClick(IDC_SPECIFIC_HERO, &t_general_page::choose_kind);
			onChange(IDC_HERO_NAME, &t_general_page::check_name);
			onSelect(IDC_HERO_NAME, &t_general_page::check_name);
		}

	private:
		t_editor_carryover_hero& m_object;
		t_edit_adv_object_context const& m_context;
		editor::t_patrol m_patrol;

		// Or the most powerful hero that is left.
		bool is_specific() const { return get<Button>(IDC_SPECIFIC_HERO).check() != 0; }

		void onInit() override
		{
			auto const& hero = m_object.get_hero_name();
			auto& names = get<Combo>(IDC_HERO_NAME);

			Dialog::onInit();
			editor::fill_owners(get<Combo>(IDC_OWNER), m_object.get_owner());
			control(IDC_OWNER).enable(m_context.has_players());
			for (auto const& name : m_context.get_campaign_hero_names())
				names.add(name);
			get<Button>(hero.empty() ? IDC_ANY_HERO : IDC_SPECIFIC_HERO).setCheck(1);
			names.setText(hero);
			names.enable(!hero.empty());
			editor::place_panel(*this, IDC_PATROL_INFO_PANE, m_patrol);
		}

		void choose_kind()
		{
			auto& name = control(IDC_HERO_NAME);

			if (is_specific() == name.isEnabled())
				return;
			name.setText("");
			name.enable(is_specific());
			check_name();
		}

		// The sheet cannot be closed with OK while a certain hero is asked for and has no name.
		void check_name() { root().control(IDOK).enable(!is_specific() || !is_blank(control(IDC_HERO_NAME).text())); }

		void onOK() override
		{
			auto owner = editor::selected_owner(*this);
			std::string hero = is_specific() ? control(IDC_HERO_NAME).text() : "";

			if (owner != m_object.get_owner())
			{
				m_object.set_owner(owner);
				m_changed = true;
			}
			if (hero != m_object.get_hero_name())
			{
				m_object.set_hero_name(hero);
				m_changed = true;
			}
			m_changed |= m_patrol.apply();
		}
	};
}

bool editor::edit(t_editor_carryover_hero& hero, t_edit_adv_object_context const& context)
{
	t_general_page general(hero, context);
	auto events = events_page(hero, context);
	Sheet sheet(properties_title(hero));

	sheet.addPage(general);
	if (events)
		sheet.addPage(*events);
	return sheet.run() == IDOK && (general.changed() || (events && events->changed()));
}
