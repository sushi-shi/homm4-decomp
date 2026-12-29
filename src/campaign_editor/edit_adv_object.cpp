#include "stdafx.h"

#include "edit_adv_object.h"

#include "campaign_editor_strings.h"
#include "edit_adv_spell_artifact.h"
#include "edit_army.h"
#include "edit_carryover_hero.h"
#include "edit_conservatory.h"
#include "edit_deletion_marker.h"
#include "edit_garrisoned_adv_object.h"
#include "edit_gateway.h"
#include "edit_linked_object.h"
#include "edit_obelisk.h"
#include "edit_obelisk_marker.h"
#include "edit_ownable_adv_object.h"
#include "edit_ownable_scriptable_stationary_adv_object.h"
#include "edit_placed_event_trigger.h"
#include "edit_prison.h"
#include "edit_quest_site.h"
#include "edit_random_altar.h"
#include "edit_random_dwelling.h"
#include "edit_random_monster.h"
#include "edit_school.h"
#include "edit_shrine.h"
#include "edit_sign.h"
#include "edit_town.h"
#include "editor_adv_object.h"
#include "editor_adv_object_visitor.h"
#include "editor_creature_dwelling.h"
#include "editor_lighthouse.h"
#include "editor_outpost.h"
#include "editor_random_temple.h"
#include "editor_school_of_magic.h"
#include "editor_shipyard.h"
#include "editor_weekly_material_generator.h"
#include "editor_windmill.h"
#include "replace_keywords.h"

namespace
{
	// Opens the dialog that belongs to the class of the object that it visits. Classes that share
	// a dialog are handed on as the base class that the dialog edits.
	//
	// Evidence: the class's name stands in the type information. The names of the members are
	// ours. The functions stand in the order of the visitor's; LINK kept one copy of the six that
	// open the dialog of an ownable object with scripts and one of the eight that open that of a
	// school.
	class t_adv_object_editor : private t_editor_adv_object_visitor
	{
	public:
		t_adv_object_editor(CWnd* parent, t_edit_adv_object_context const& context)
			: m_parent(parent), m_context(context)
		{
		}

		bool edit(t_editor_adv_object& object)
		{
			object.accept(*this);
			return m_modified;
		}

		VA(0x004e73f0, 0xd)
		virtual bool visit(t_editor_adv_object& object)
		{
			return visit_uneditable(object);
		}
		VA(0x004e7400, 0x1c)
		virtual bool visit(t_editor_adv_spell_artifact& object)
		{
			m_modified = edit_adv_spell_artifact(m_parent, object, m_context);
			return true;
		}
		VA(0x004e7420, 0x1c)
		virtual bool visit(t_editor_army& object)
		{
			m_modified = edit_army(m_parent, object, m_context);
			return true;
		}
		virtual bool visit(t_editor_beastmasters_hut& object)
		{
			m_modified = edit_school(m_parent, object, m_context);
			return true;
		}
		VA(0x004e7440, 0x1c)
		virtual bool visit(t_editor_carryover_hero& object)
		{
			m_modified = edit_carryover_hero(m_parent, object, m_context);
			return true;
		}
		VA(0x004e7460, 0x1c)
		virtual bool visit(t_editor_conservatory& object)
		{
			m_modified = edit_conservatory(m_parent, object, m_context);
			return true;
		}
		virtual bool visit(t_editor_creature_dwelling& object)
		{
			m_modified = edit_ownable_scriptable_stationary_adv_object(m_parent, object, m_context);
			return true;
		}
		VA(0x004e7480, 0x1c)
		virtual bool visit(t_editor_deletion_marker& object)
		{
			m_modified = edit_deletion_marker(m_parent, object, m_context);
			return true;
		}
		VA(0x004e74a0, 0x1c)
		virtual bool visit(t_editor_garrisoned_adv_object& object)
		{
			m_modified = edit_garrisoned_adv_object(m_parent, object, m_context);
			return true;
		}
		VA(0x004e74c0, 0x1c)
		virtual bool visit(t_editor_gateway& object)
		{
			m_modified = edit_gateway(m_parent, object, m_context);
			return true;
		}
		virtual bool visit(t_editor_library& object)
		{
			m_modified = edit_school(m_parent, object, m_context);
			return true;
		}
		virtual bool visit(t_editor_lighthouse& object)
		{
			m_modified = edit_ownable_scriptable_stationary_adv_object(m_parent, object, m_context);
			return true;
		}
		virtual bool visit(t_editor_magic_university& object)
		{
			m_modified = edit_school(m_parent, object, m_context);
			return true;
		}
		VA(0x004e74e0, 0x1c)
		virtual bool visit(t_editor_obelisk& object)
		{
			m_modified = edit_obelisk(m_parent, object, m_context);
			return true;
		}
		VA(0x004e7500, 0x1c)
		virtual bool visit(t_editor_obelisk_marker& object)
		{
			m_modified = edit_obelisk_marker(m_parent, object, m_context);
			return true;
		}
		VA(0x004e7520, 0x27)
		virtual bool visit(t_editor_outpost& object)
		{
			m_modified = edit_ownable_adv_object(m_parent, object, m_context);
			return true;
		}
		VA(0x004e7550, 0x1c)
		virtual bool visit(t_editor_ownable_garrisoned_adv_object& object)
		{
			m_modified = edit_garrisoned_adv_object(m_parent, object, m_context);
			return true;
		}
		VA(0x004e7570, 0x1c)
		virtual bool visit(t_editor_placed_event_trigger& object)
		{
			m_modified = edit_placed_event_trigger(m_parent, object, m_context);
			return true;
		}
		VA(0x004e7590, 0x1c)
		virtual bool visit(t_editor_prison& object)
		{
			m_modified = edit_prison(m_parent, object, m_context);
			return true;
		}
		VA(0x004e75b0, 0x1c)
		virtual bool visit(t_editor_quest_gate& object)
		{
			m_modified = edit_quest_site(m_parent, object, m_context);
			return true;
		}
		VA(0x004e75d0, 0x1c)
		virtual bool visit(t_editor_quest_guard& object)
		{
			m_modified = edit_quest_site(m_parent, object, m_context);
			return true;
		}
		VA(0x004e75f0, 0x1c)
		virtual bool visit(t_editor_random_altar& object)
		{
			m_modified = edit_random_altar(m_parent, object, m_context);
			return true;
		}
		VA(0x004e7610, 0x1c)
		virtual bool visit(t_editor_random_conservatory& object)
		{
			m_modified = edit_conservatory(m_parent, object, m_context);
			return true;
		}
		VA(0x004e7630, 0x1c)
		virtual bool visit(t_editor_random_creature_dwelling& object)
		{
			m_modified = edit_random_dwelling(m_parent, object, m_context);
			return true;
		}
		VA(0x004e7650, 0x1c)
		virtual bool visit(t_editor_random_monster& object)
		{
			m_modified = edit_random_monster(m_parent, object, m_context);
			return true;
		}
		VA(0x004e7670, 0x1c)
		virtual bool visit(t_editor_random_random_monster& object)
		{
			m_modified = edit_random_monster(m_parent, object, m_context);
			return true;
		}
		VA(0x004e7690, 0x1c)
		virtual bool visit(t_editor_random_shrine& object)
		{
			m_modified = edit_shrine(m_parent, object, m_context);
			return true;
		}
		VA(0x004e76b0, 0x27)
		virtual bool visit(t_editor_random_temple& object)
		{
			m_modified = edit_linked_object(m_parent, object, m_context);
			return true;
		}
		VA(0x004e76e0, 0x1c)
		virtual bool visit(t_editor_random_town& object)
		{
			m_modified = edit_town(m_parent, object, m_context);
			return true;
		}
		VA(0x004e7700, 0x1c)
		virtual bool visit(t_editor_random_weekly_material_generator& object)
		{
			m_modified = edit_ownable_scriptable_stationary_adv_object(m_parent, object, m_context);
			return true;
		}
		VA(0x004e7720, 0x1c)
		virtual bool visit(t_editor_school_of_magic& object)
		{
			m_modified = edit_school(m_parent, object, m_context);
			return true;
		}
		virtual bool visit(t_editor_school_of_war& object)
		{
			m_modified = edit_school(m_parent, object, m_context);
			return true;
		}
		VA(0x004e7740, 0x1c)
		virtual bool visit(t_editor_seers_hut& object)
		{
			m_modified = edit_quest_site(m_parent, object, m_context);
			return true;
		}
		virtual bool visit(t_editor_shipyard& object)
		{
			m_modified = edit_ownable_scriptable_stationary_adv_object(m_parent, object, m_context);
			return true;
		}
		VA(0x004e7760, 0x1c)
		virtual bool visit(t_editor_shrine& object)
		{
			m_modified = edit_shrine(m_parent, object, m_context);
			return true;
		}
		VA(0x004e7780, 0x1c)
		virtual bool visit(t_editor_sign& object)
		{
			m_modified = edit_sign(m_parent, object, m_context);
			return true;
		}
		VA(0x004e77a0, 0x1c)
		virtual bool visit(t_editor_town& object)
		{
			m_modified = edit_town(m_parent, object, m_context);
			return true;
		}
		virtual bool visit(t_editor_war_college& object)
		{
			m_modified = edit_school(m_parent, object, m_context);
			return true;
		}
		virtual bool visit(t_editor_war_institute& object)
		{
			m_modified = edit_school(m_parent, object, m_context);
			return true;
		}
		virtual bool visit(t_editor_weekly_material_generator& object)
		{
			m_modified = edit_ownable_scriptable_stationary_adv_object(m_parent, object, m_context);
			return true;
		}
		virtual bool visit(t_editor_windmill& object)
		{
			m_modified = edit_ownable_scriptable_stationary_adv_object(m_parent, object, m_context);
			return true;
		}
		virtual bool visit(t_editor_witchs_hut& object)
		{
			m_modified = edit_school(m_parent, object, m_context);
			return true;
		}

	private:
		bool visit_uneditable(t_editor_adv_object& object);

		CWnd*                            m_parent;
		t_edit_adv_object_context const& m_context;
		bool                             m_modified;
	};

	// Tells the user that objects of this kind have no properties.
	VA(0x004e71d0, 0x1bb)
	bool t_adv_object_editor::visit_uneditable(t_editor_adv_object& object)
	{
		std::string title;

		replace_keywords(k_object_properties_fmt_str, "%type_name", object.get_name()).swap(title);
		m_parent->MessageBox(k_cant_edit_object_str.c_str(), title.c_str());
		m_modified = false;
		return true;
	}
}

VA(0x004e7390, 0x55)
bool edit_adv_object(CWnd* parent, t_editor_adv_object& object, t_edit_adv_object_context const& context)
{
	t_adv_object_editor editor(parent, context);

	return editor.edit(object);
}
