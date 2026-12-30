// The dialogs for the properties of the map's objects, by the object's class.
#ifndef EDITOR_EDIT_OBJECT_H
#define EDITOR_EDIT_OBJECT_H

#include <string>

#include "dialogs/Dialog.h"

class t_edit_adv_object_context;
class t_edit_script_context_info;
class t_editor_adv_object;
class t_editor_adv_spell_artifact;
class t_editor_army;
class t_editor_carryover_hero;
class t_editor_conservatory;
class t_editor_deletion_marker;
class t_editor_garrisoned_adv_object;
class t_editor_gateway;
class t_editor_hero;
class t_editor_linked_object;
class t_editor_obelisk;
class t_editor_obelisk_marker;
class t_editor_outpost;
class t_editor_ownable_garrisoned_adv_object;
class t_editor_ownable_scriptable_stationary_adv_object;
class t_editor_placed_event_trigger;
class t_editor_prison;
class t_editor_quest_gate;
class t_editor_quest_guard;
class t_editor_random_altar;
class t_editor_random_conservatory;
class t_editor_random_creature_dwelling;
class t_editor_random_monster;
class t_editor_random_random_monster;
class t_editor_random_shrine;
class t_editor_random_temple;
class t_editor_school_base;
class t_editor_seers_hut;
class t_editor_shrine;
class t_editor_sign;
class t_editor_town_base;

namespace editor
{
	// A page of an object's sheet. When the sheet is accepted, onOK writes it into the object.
	class t_object_page : public dialogs::Page
	{
	public:
		using Page::Page;

		// Whether that made the object another one.
		bool changed() const { return m_changed; }

	protected:
		bool m_changed = false;
	};

	// The title of most of these dialogs: "Sign Properties".
	std::string properties_title(t_editor_adv_object const& object);

	// Each edits the object that it gets, a copy, and says whether it is another one now. edit_object finds the dialog for
	// the class of the object, or says that there is none (edit_object.cpp).
	bool edit_object(t_editor_adv_object& object, t_edit_adv_object_context const& context);

	bool edit(t_editor_adv_spell_artifact& scroll, t_edit_adv_object_context const& context);
	bool edit(t_editor_army& army, t_edit_adv_object_context const& context);
	bool edit(t_editor_garrisoned_adv_object& object, t_edit_adv_object_context const& context);
	bool edit(t_editor_obelisk& obelisk, t_edit_adv_object_context const& context);
	bool edit(t_editor_outpost& outpost, t_edit_adv_object_context const& context);
	bool edit(t_editor_ownable_garrisoned_adv_object& object, t_edit_adv_object_context const& context);
	bool edit(t_editor_ownable_scriptable_stationary_adv_object& object, t_edit_adv_object_context const& context);
	bool edit(t_editor_prison& prison, t_edit_adv_object_context const& context);
	bool edit(t_editor_sign& sign, t_edit_adv_object_context const& context);
	bool edit(t_editor_town_base& town, t_edit_adv_object_context const& context);

	// Still to be ported (unported_objects.cpp).
	bool edit(t_editor_carryover_hero& hero, t_edit_adv_object_context const& context);
	bool edit(t_editor_conservatory& conservatory, t_edit_adv_object_context const& context);
	bool edit(t_editor_deletion_marker& marker, t_edit_adv_object_context const& context);
	bool edit(t_editor_gateway& gateway, t_edit_adv_object_context const& context);
	bool edit(t_editor_obelisk_marker& marker, t_edit_adv_object_context const& context);
	bool edit(t_editor_placed_event_trigger& trigger, t_edit_adv_object_context const& context);
	bool edit(t_editor_quest_gate& gate, t_edit_adv_object_context const& context);
	bool edit(t_editor_quest_guard& guard, t_edit_adv_object_context const& context);
	bool edit(t_editor_random_altar& altar, t_edit_adv_object_context const& context);
	bool edit(t_editor_random_conservatory& conservatory, t_edit_adv_object_context const& context);
	bool edit(t_editor_random_creature_dwelling& dwelling, t_edit_adv_object_context const& context);
	bool edit(t_editor_random_monster& monster, t_edit_adv_object_context const& context);
	bool edit(t_editor_random_random_monster& monster, t_edit_adv_object_context const& context);
	bool edit(t_editor_random_shrine& shrine, t_edit_adv_object_context const& context);
	bool edit(t_editor_random_temple& temple, t_edit_adv_object_context const& context);
	bool edit(t_editor_school_base& school, t_edit_adv_object_context const& context);
	bool edit(t_editor_seers_hut& hut, t_edit_adv_object_context const& context);
	bool edit(t_editor_shrine& shrine, t_edit_adv_object_context const& context);

	// A hero of an army, of a garrison or in a prison. Without a title it is the usual one.
	bool edit_hero(t_editor_hero& hero, t_edit_script_context_info const& context, std::string const& title = {});
}

#endif
