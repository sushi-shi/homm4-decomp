#include "precompiled.h"

#include "edit_object.h"

#include <memory>
#include <utility>

#include "campaign_editor_strings.h"
#include "document.h"
#include "edit_context.h"
#include "editor_adv_object_visitor.h"
#include "editor_adv_spell_artifact.h"
#include "editor_army.h"
#include "editor_carryover_hero.h"
#include "editor_conservatory.h"
#include "editor_creature_dwelling.h"
#include "editor_deletion_marker.h"
#include "editor_gateway.h"
#include "editor_lighthouse.h"
#include "editor_obelisk.h"
#include "editor_obelisk_marker.h"
#include "editor_outpost.h"
#include "editor_ownable_garrisoned_adv_object.h"
#include "editor_placed_event_trigger.h"
#include "editor_prison.h"
#include "editor_quest_origin_site.h"
#include "editor_random_altar.h"
#include "editor_random_monster.h"
#include "editor_random_temple.h"
#include "editor_school_of_magic.h"
#include "editor_shipyard.h"
#include "editor_shrine.h"
#include "editor_sign.h"
#include "editor_town.h"
#include "editor_weekly_material_generator.h"
#include "editor_windmill.h"
#include "objects.h"
#include "properties.h"
#include "replace_keywords.h"

namespace
{
	// Opens the dialog of the first class that has one, from the object's own to t_editor_adv_object.
	class t_object_editor : public t_editor_adv_object_visitor
	{
	public:
		explicit t_object_editor(t_edit_adv_object_context const& context) : m_context(context) {}

		using t_editor_adv_object_visitor::visit;

		bool visit(t_editor_adv_object& object) override
		{
			dialogs::messageBox(k_cant_edit_object_str, editor::properties_title(object));
			return true;
		}
		bool visit(t_editor_adv_spell_artifact& object) override { return edit(object); }
		bool visit(t_editor_army& object) override { return edit(object); }
		bool visit(t_editor_beastmasters_hut& object) override { return edit(object); }
		bool visit(t_editor_carryover_hero& object) override { return edit(object); }
		bool visit(t_editor_conservatory& object) override { return edit(object); }
		bool visit(t_editor_creature_dwelling& object) override { return edit(object); }
		bool visit(t_editor_deletion_marker& object) override { return edit(object); }
		bool visit(t_editor_garrisoned_adv_object& object) override { return edit(object); }
		bool visit(t_editor_gateway& object) override { return edit(object); }
		bool visit(t_editor_library& object) override { return edit(object); }
		bool visit(t_editor_lighthouse& object) override { return edit(object); }
		bool visit(t_editor_magic_university& object) override { return edit(object); }
		bool visit(t_editor_obelisk& object) override { return edit(object); }
		bool visit(t_editor_obelisk_marker& object) override { return edit(object); }
		bool visit(t_editor_outpost& object) override { return edit(object); }
		bool visit(t_editor_ownable_garrisoned_adv_object& object) override { return edit(object); }
		bool visit(t_editor_placed_event_trigger& object) override { return edit(object); }
		bool visit(t_editor_prison& object) override { return edit(object); }
		bool visit(t_editor_quest_gate& object) override { return edit(object); }
		bool visit(t_editor_quest_guard& object) override { return edit(object); }
		bool visit(t_editor_random_altar& object) override { return edit(object); }
		bool visit(t_editor_random_conservatory& object) override { return edit(object); }
		bool visit(t_editor_random_creature_dwelling& object) override { return edit(object); }
		bool visit(t_editor_random_monster& object) override { return edit(object); }
		bool visit(t_editor_random_random_monster& object) override { return edit(object); }
		bool visit(t_editor_random_shrine& object) override { return edit(object); }
		bool visit(t_editor_random_temple& object) override { return edit(object); }
		bool visit(t_editor_random_town& object) override { return edit(object); }
		bool visit(t_editor_random_weekly_material_generator& object) override { return edit(object); }
		bool visit(t_editor_school_of_magic& object) override { return edit(object); }
		bool visit(t_editor_school_of_war& object) override { return edit(object); }
		bool visit(t_editor_seers_hut& object) override { return edit(object); }
		bool visit(t_editor_shipyard& object) override { return edit(object); }
		bool visit(t_editor_shrine& object) override { return edit(object); }
		bool visit(t_editor_sign& object) override { return edit(object); }
		bool visit(t_editor_town& object) override { return edit(object); }
		bool visit(t_editor_war_college& object) override { return edit(object); }
		bool visit(t_editor_war_institute& object) override { return edit(object); }
		bool visit(t_editor_weekly_material_generator& object) override { return edit(object); }
		bool visit(t_editor_windmill& object) override { return edit(object); }
		bool visit(t_editor_witchs_hut& object) override { return edit(object); }

		bool changed = false;

	private:
		template <class t_object>
		bool edit(t_object& object)
		{
			changed = editor::edit(object, m_context);
			return true;
		}

		t_edit_adv_object_context const& m_context;
	};
}

std::string editor::properties_title(t_editor_adv_object const& object)
{
	return replace_keywords(k_object_properties_fmt_str, "%type_name", object.get_name());
}

bool editor::edit_object(t_editor_adv_object& object, t_edit_adv_object_context const& context)
{
	t_object_editor visitor(context);

	object.accept(visitor);
	return visitor.changed;
}

void editor::edit_object_properties(t_document& document, i32 id)
{
	auto copy = copy_object(std::as_const(document.map()).get_editor_object(id));

	if (edit_object(*copy, t_edit_context(document)))
		replace_object(document, id, std::move(copy));
}
