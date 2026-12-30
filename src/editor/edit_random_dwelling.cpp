#include "precompiled.h"

#include "edit_object.h"

#include <memory>

#include "edit_adv_object_context.h"
#include "editor_creature_dwelling.h"
#include "editor_layout.h"
#include "events.h"
#include "inventory.h"
#include "linked_object_link_pane.h"

namespace
{
	using namespace dialogs;

	// The page with the owner.
	class t_owner_page : public editor::t_object_page
	{
	public:
		t_owner_page(t_editor_random_creature_dwelling& object, t_edit_adv_object_context const& context);

	protected:
		void onInit() override;
		void onOK() override;

	private:
		editor::t_owner_pane m_owner_pane;
	};

	// The page that ties the dwelling to a player or to a town, for the type of its creature.
	class t_linkage_page : public editor::t_object_page
	{
	public:
		t_linkage_page(t_editor_random_creature_dwelling& object, t_edit_adv_object_context const& context);

	protected:
		void onInit() override;
		void onOK() override;

	private:
		editor::t_linked_object_link_pane m_link_pane;
	};

	class t_properties_sheet : public Sheet
	{
	public:
		t_properties_sheet(t_editor_random_creature_dwelling& object, t_edit_adv_object_context const& context);

		bool is_modified() const
		{
			return m_owner_page.changed() || m_linkage_page.changed() || (m_events_page && m_events_page->changed());
		}

	private:
		t_owner_page m_owner_page;
		t_linkage_page m_linkage_page;
		std::unique_ptr<editor::t_object_page> m_events_page;
	};
}

t_owner_page::t_owner_page(t_editor_random_creature_dwelling& object, t_edit_adv_object_context const& context)
	: t_object_page(IDD_RANDOM_DWELLING_OWNER), m_owner_pane(object, context)
{
	editor::translate_dialog(*this);
}

void t_owner_page::onInit()
{
	Page::onInit();
	editor::place_panel(*this, IDC_PANE, m_owner_pane);
}

void t_owner_page::onOK()
{
	Page::onOK();
	if (m_owner_pane.apply())
		m_changed = true;
}

t_linkage_page::t_linkage_page(t_editor_random_creature_dwelling& object, t_edit_adv_object_context const& context)
	: t_object_page(IDD_RANDOM_DWELLING_LINKAGE), m_link_pane(object, context)
{
	editor::translate_dialog(*this);
}

void t_linkage_page::onInit()
{
	Page::onInit();
	editor::place_panel(*this, IDC_PANE, m_link_pane);
	m_link_pane.set_focus();
}

void t_linkage_page::onOK()
{
	Page::onOK();
	if (m_link_pane.apply())
		m_changed = true;
}

t_properties_sheet::t_properties_sheet(t_editor_random_creature_dwelling& object, t_edit_adv_object_context const& context)
	: Sheet(editor::properties_title(object)), m_owner_page(object, context), m_linkage_page(object, context),
	  m_events_page(editor::events_page(object, context))
{
	addPage(m_owner_page);
	addPage(m_linkage_page);
	if (m_events_page)
		addPage(*m_events_page);
}

bool editor::edit(t_editor_random_creature_dwelling& object, t_edit_adv_object_context const& context)
{
	t_properties_sheet sheet(object, context);

	return sheet.run() == IDOK && sheet.is_modified();
}
