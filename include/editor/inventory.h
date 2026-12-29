// Editors shared by towns, armies and the stacks they contain.
#ifndef EDITOR_INVENTORY_H
#define EDITOR_INVENTORY_H

#include <bitset>
#include <memory>

#include "ai_importance.h"
#include "artifact_set.h"
#include "dialogs/Dialog.h"
#include "editor_army_troops.h"
#include "editor_patroller.h"
#include "player_color.h"

class t_editor_hero;
class t_editor_town_base;

namespace editor
{
	void fill_owners(dialogs::Combo& choices, t_player_color owner);
	t_player_color selected_owner(dialogs::Dialog& dialog);
	bool edit_town(t_editor_town_base& town);
	void place_panel(dialogs::Dialog& owner, i32 frame, dialogs::Dialog& panel);
	bool choose_spell(t_spell& spell, std::bitset<k_spell_count> const& allowed = ~std::bitset<k_spell_count>());
	bool choose_artifact_priority(t_artifact_set const& available, t_artifact_type& type, t_ai_importance& priority);
	std::unique_ptr<t_editor_artifact> choose_artifact(t_artifact_slot slot = k_artifact_slot_none, bool one_handed = false,
	                                                    t_artifact_type selected = k_artifact_none);
	bool edit_hero(t_editor_hero& hero);

	class t_ai_page : public dialogs::Page
	{
	public:
		explicit t_ai_page(t_ai_importance current);
		t_ai_importance importance;

	private:
		void onInit() override;
		void onOK() override;
	};

	class t_backpack : public dialogs::Dialog
	{
	public:
		explicit t_backpack(t_editor_army_stack const& stack, i32 resource);
		void apply(t_editor_army_stack& stack) const;

	private:
		t_editor_army_stack::t_artifact_vector m_artifacts;
		void onInit() override;
		void add();
		void remove_one();
		void clear_all();
		void update();
	};

	class t_troops : public dialogs::Dialog
	{
	public:
		explicit t_troops(i32 resource, t_editor_army_troops const* original);
		t_editor_army_troops troops;

	private:
		std::string m_new;
		std::string m_edit;
		void onInit() override;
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
