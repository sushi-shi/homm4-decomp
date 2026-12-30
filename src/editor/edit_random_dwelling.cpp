#include "precompiled.h"

#include "edit_object.h"

#include "edit_adv_object_context.h"
#include "editor_creature_dwelling.h"
#include "editor_layout.h"
#include "events.h"
#include "inventory.h"
#include "link_pane.h"

namespace
{
	using namespace dialogs;

	class t_owner_page : public editor::t_object_page
	{
	public:
		t_owner_page(t_editor_random_creature_dwelling& object, t_edit_adv_object_context const& context)
			: t_object_page(IDD_RANDOM_DWELLING_OWNER), m_owner(object, context)
		{
			editor::translate_dialog(*this);
		}

	private:
		editor::t_owner_pane m_owner;

		void onInit() override { editor::place_panel(*this, IDC_PANE, m_owner); }
		void onOK() override { m_changed = m_owner.apply(); }
	};

	// The page that ties the dwelling to a player or to a town, for the kind of its creatures.
	class t_linkage_page : public editor::t_object_page
	{
	public:
		t_linkage_page(t_editor_random_creature_dwelling& object, t_edit_adv_object_context const& context)
			: t_object_page(IDD_RANDOM_DWELLING_LINKAGE), m_link(object, context)
		{
			editor::translate_dialog(*this);
		}

	private:
		editor::t_link_pane m_link;

		void onInit() override
		{
			editor::place_panel(*this, IDC_PANE, m_link);
			m_link.focus_choice();
		}

		void onOK() override { m_changed = m_link.apply(); }
	};
}

bool editor::edit(t_editor_random_creature_dwelling& dwelling, t_edit_adv_object_context const& context)
{
	t_owner_page owner(dwelling, context);
	t_linkage_page linkage(dwelling, context);
	auto events = events_page(dwelling, context);
	Sheet sheet(properties_title(dwelling));

	sheet.addPage(owner);
	sheet.addPage(linkage);
	if (events)
		sheet.addPage(*events);
	return sheet.run() == IDOK && (owner.changed() || linkage.changed() || (events && events->changed()));
}
