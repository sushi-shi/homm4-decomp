// The objects whose dialogs are still to be ported. Each says so and stays as it is.
#include "precompiled.h"

#include "edit_object.h"

#include "editor_carryover_hero.h"
#include "editor_conservatory.h"
#include "editor_creature_dwelling.h"
#include "editor_deletion_marker.h"
#include "editor_gateway.h"
#include "editor_obelisk_marker.h"
#include "editor_placed_event_trigger.h"
#include "editor_quest_origin_site.h"
#include "editor_random_altar.h"
#include "editor_random_monster.h"
#include "editor_random_temple.h"
#include "editor_school_of_magic.h"
#include "editor_shrine.h"

namespace
{
	bool refuse(t_editor_adv_object const& object)
	{
		dialogs::messageBox("The dialog for the properties of this object is not ported yet.", editor::properties_title(object));
		return false;
	}
}

namespace editor
{
	bool edit(t_editor_carryover_hero& hero, t_edit_adv_object_context const&) { return refuse(hero); }
	bool edit(t_editor_conservatory& conservatory, t_edit_adv_object_context const&) { return refuse(conservatory); }
	bool edit(t_editor_deletion_marker& marker, t_edit_adv_object_context const&) { return refuse(marker); }
	bool edit(t_editor_gateway& gateway, t_edit_adv_object_context const&) { return refuse(gateway); }
	bool edit(t_editor_obelisk_marker& marker, t_edit_adv_object_context const&) { return refuse(marker); }
	bool edit(t_editor_placed_event_trigger& trigger, t_edit_adv_object_context const&) { return refuse(trigger); }
	bool edit(t_editor_quest_gate& gate, t_edit_adv_object_context const&) { return refuse(gate); }
	bool edit(t_editor_quest_guard& guard, t_edit_adv_object_context const&) { return refuse(guard); }
	bool edit(t_editor_random_altar& altar, t_edit_adv_object_context const&) { return refuse(altar); }
	bool edit(t_editor_random_conservatory& conservatory, t_edit_adv_object_context const&) { return refuse(conservatory); }
	bool edit(t_editor_random_creature_dwelling& dwelling, t_edit_adv_object_context const&) { return refuse(dwelling); }
	bool edit(t_editor_random_monster& monster, t_edit_adv_object_context const&) { return refuse(monster); }
	bool edit(t_editor_random_random_monster& monster, t_edit_adv_object_context const&) { return refuse(monster); }
	bool edit(t_editor_random_shrine& shrine, t_edit_adv_object_context const&) { return refuse(shrine); }
	bool edit(t_editor_random_temple& temple, t_edit_adv_object_context const&) { return refuse(temple); }
	bool edit(t_editor_school_base& school, t_edit_adv_object_context const&) { return refuse(school); }
	bool edit(t_editor_seers_hut& hut, t_edit_adv_object_context const&) { return refuse(hut); }
	bool edit(t_editor_shrine& shrine, t_edit_adv_object_context const&) { return refuse(shrine); }
}
