// Editors shared by towns, armies and the stacks they contain.
#ifndef EDITOR_INVENTORY_H
#define EDITOR_INVENTORY_H

#include <bitset>
#include <memory>
#include <string>

#include "ai_importance.h"
#include "artifact_set.h"
#include "dialogs/Dialog.h"
#include "editor_army_troops.h"
#include "editor_patroller.h"
#include "player_color.h"

class t_edit_adv_object_context;
class t_edit_script_context_info;
class t_editor_hero;
class t_editor_ownable_adv_object;

namespace editor
{
	void fill_owners(dialogs::Combo& choices, t_player_color owner);
	t_player_color selected_owner(dialogs::Dialog& dialog);
	// Puts a panel with its texts in place of a frame, which goes.
	void place_panel(dialogs::Dialog& owner, i32 frame, dialogs::Dialog& panel);
	// The number in an edit, brought into the range. One without a number has 0.
	i32 number_in(dialogs::Dialog const& dialog, i32 edit, i32 minimum, i32 maximum);
	// Writes the nearest number of the range into the edit if its number lies outside.
	void limit_number(dialogs::Dialog& dialog, i32 edit, i32 minimum, i32 maximum);
	bool choose_spell(t_spell& spell, std::bitset<k_spell_count> const& allowed = ~std::bitset<k_spell_count>());
	bool choose_artifact_priority(t_artifact_set const& available, t_artifact_type& type, t_ai_importance& priority);
	// An artifact, with the spell of a scroll. nullptr if the player cancelled.
	std::unique_ptr<t_editor_artifact> choose_artifact(t_artifact_slot slot = k_artifact_slot_none, bool one_handed = false,
	                                                    t_artifact_type selected = k_artifact_none);
	// The same with a number of them. The second begins with what there is, and says whether the player accepted.
	std::unique_ptr<t_editor_artifact> choose_artifacts(i32& amount);
	bool change_artifacts(std::unique_ptr<t_editor_artifact>& artifact, i32& amount);

	// A new hero for an army. nullptr if the player cancelled. hero_properties.cpp
	std::unique_ptr<t_editor_hero> create_hero(t_edit_script_context_info const& context, std::string const& title = {});

	// A hero's portrait for the control IDC_PORTRAIT, empty for -1.
	dialogs::Image portrait_picture(i32 portrait_id);

	// The radio buttons for the owner of a mine, a dwelling or an outpost.
	class t_owner_pane : public dialogs::Dialog
	{
	public:
		t_owner_pane(t_editor_ownable_adv_object& object, t_edit_adv_object_context const& context);
		bool apply();

	private:
		t_editor_ownable_adv_object& m_object;
	};

	class t_ai_page : public dialogs::Page
	{
	public:
		explicit t_ai_page(t_ai_importance current);
		t_ai_importance importance;

	private:
		void onInit() override;
		void onOK() override;
	};

	// A list of artifacts with buttons to add and remove some: a hero's backpack, or what a script gives.
	class t_backpack : public dialogs::Dialog
	{
	public:
		using t_artifacts = t_editor_army_stack::t_artifact_vector;

		t_backpack(t_artifacts const& artifacts, i32 resource);
		t_artifacts const& artifacts() const { return m_artifacts; }

	private:
		t_artifacts m_artifacts;
		void onInit() override;
		bool press_key(dialogs::KeyPress press);
		void add();
		void remove_one();
		void clear_all();
		void update();
	};

	class t_troops : public dialogs::Dialog
	{
	public:
		// nullptr for no troops. In some places only creatures are allowed.
		t_troops(i32 resource, t_editor_army_troops const* original, t_edit_script_context_info const& context,
		         bool only_creatures = false);
		// None while the panel is disabled. Enabled again, it has the troops from the beginning.
		t_editor_army_troops troops;

	private:
		t_editor_army_troops m_original;
		t_edit_script_context_info const& m_context;
		bool m_only_creatures;
		std::string m_new;
		std::string m_edit;
		void onInit() override;
		void onEnable(bool enabled) override;
		bool press_key(dialogs::KeyPress press);
		void move(i32 from, i32 to);
		void edit();
		void remove_one();
		void clear_all();
		void update();
		void refresh(i32 selected);
	};

	class t_patrol : public dialogs::Dialog
	{
	public:
		explicit t_patrol(t_editor_patroller& object);
		bool apply();

	private:
		t_editor_patroller& m_object;
		void onInit() override;
		void enable_patrol();
		void change_type();
		void change_radius();
		void update(i32 type, i32 radius);
	};
}

#endif
