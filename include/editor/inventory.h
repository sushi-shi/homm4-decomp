// Editors shared by towns, armies and the stacks they contain.
#ifndef EDITOR_INVENTORY_H
#define EDITOR_INVENTORY_H

#include <bitset>
#include <functional>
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
class t_editor_creature_stack;
class t_editor_hero;
class t_editor_ownable_adv_object;

namespace editor
{
	void fill_owners(dialogs::Combo& choices, t_player_color owner);
	t_player_color selected_owner(dialogs::Dialog& dialog);
	// Puts a panel with its texts in place of a frame, which goes.
	void place_panel(dialogs::Dialog& owner, i32 frame, dialogs::Dialog& panel);
	bool choose_spell(t_spell& spell, std::bitset<k_spell_count> const& allowed = ~std::bitset<k_spell_count>());
	bool choose_artifact_priority(t_artifact_set const& available, t_artifact_type& type, t_ai_importance& priority);
	// An artifact, with the spell of a scroll. nullptr if the player cancelled.
	std::unique_ptr<t_editor_artifact> choose_artifact(t_artifact_slot slot = k_artifact_slot_none, bool one_handed = false,
	                                                    t_artifact_type selected = k_artifact_none);
	// The same with a number of them. The second begins with what there is, and says whether the player accepted.
	std::unique_ptr<t_editor_artifact> choose_artifacts(i32& amount);
	bool change_artifacts(std::unique_ptr<t_editor_artifact>& artifact, i32& amount);

	// New stacks for an army: nullptr if the player cancelled. edit_creature_stack.cpp and edit_hero.cpp
	std::unique_ptr<t_editor_creature_stack> create_creature_stack();
	std::unique_ptr<t_editor_hero> create_hero(t_edit_script_context_info const& context, std::string const& title = {});
	// Whether the player changed the stack. edit_hero is in edit_object.h.
	bool edit_creature_stack(t_editor_creature_stack& stack);

	// A hero's portrait in its round frame, for the control IDC_PORTRAIT. Only the frame for -1.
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
		bool is_modified() const;

	private:
		t_artifacts m_original;
		t_artifacts m_artifacts;
		void onInit() override;
		void on_new_clicked();
		void on_remove_clicked();
		void on_remove_all_clicked();
		void on_selection_changed();
		bool on_key(dialogs::KeyPress press);
	};

	class t_troops : public dialogs::Dialog
	{
	public:
		// nullptr for no troops. In some places only creatures are allowed.
		t_troops(i32 resource, t_editor_army_troops const* original, t_edit_script_context_info const& context,
		         bool only_creatures = false);
		// None while the panel is disabled. Enabled again, it has the troops from the beginning.
		t_editor_army_troops troops;
		// Hears of every change if it is set.
		std::function<void(t_editor_army_troops const& troops)> on_troops_changed;
		// From now on these are the troops that the panel has when it is enabled again. A page keeps them when it goes.
		void keep() { m_original = troops; }

	private:
		t_editor_army_troops m_original;
		t_edit_script_context_info const& m_context;
		bool m_only_creatures;
		std::string m_new_text; // the two texts of the one button
		std::string m_edit_text;
		dialogs::List& m_listbox;
		dialogs::Button& m_new_edit_button;
		dialogs::Button& m_remove_button;
		dialogs::Button& m_remove_all_button;
		void onInit() override;
		void split_button_text();
		void on_double_clicked();
		void edit_stack();
		void on_dropped(i32 source, i32 destination);
		void create_stack();
		void on_new_creature_stack();
		void on_new_edit_clicked();
		void on_new_hero();
		void on_remove_clicked();
		void on_remove_all_clicked();
		void on_selection_changed();
		void onEnable(bool enabled) override;
		bool on_key(dialogs::KeyPress press);
		void set_selected_stack(std::unique_ptr<t_editor_army_stack> stack);
		void fill_list();
		void notify_client();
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
