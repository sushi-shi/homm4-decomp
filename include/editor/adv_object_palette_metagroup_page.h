// The page of the dialog behind "Customize..." on which the user changes the palettes of objects: one list with the groups
// of palettes and one with the palettes of the chosen group.
#ifndef EDITOR_ADV_OBJECT_PALETTE_METAGROUP_PAGE_H
#define EDITOR_ADV_OBJECT_PALETTE_METAGROUP_PAGE_H

#include <functional>
#include <memory>

#include "dialogs/Dialog.h"

class t_adv_object_palette_metagroup;

namespace editor
{
	class t_adv_object_palette_group_listbox;
	class t_adv_object_palette_listbox;

	// Learns what the user does with the list of groups.
	class t_adv_object_palette_group_listbox_client
	{
	public:
		virtual void on_inserted(t_adv_object_palette_group_listbox& listbox, i32 index) = 0;
		virtual void on_moved(t_adv_object_palette_group_listbox& listbox, i32 old_index, i32 new_index) = 0;
		virtual void on_removed(t_adv_object_palette_group_listbox& listbox, i32 index) = 0;
		virtual void on_removing(t_adv_object_palette_group_listbox& listbox, i32 index) = 0;

	protected:
		~t_adv_object_palette_group_listbox_client() = default;
	};

	// Learns what the user does with the list of palettes.
	class t_adv_object_palette_listbox_client
	{
	public:
		virtual void on_edit(t_adv_object_palette_listbox& listbox, i32 index) = 0;
		virtual void on_inserted(t_adv_object_palette_listbox& listbox, i32 index) = 0;
		virtual void on_moved(t_adv_object_palette_listbox& listbox, i32 old_index, i32 new_index) = 0;
		virtual void on_removing(t_adv_object_palette_listbox& listbox, i32 index) = 0;

	protected:
		~t_adv_object_palette_listbox_client() = default;
	};

	class t_adv_object_palette_metagroup_page : public dialogs::Page,
	                                            private t_adv_object_palette_listbox_client,
	                                            private t_adv_object_palette_group_listbox_client
	{
	public:
		// The handler reads the palettes of the program again.
		t_adv_object_palette_metagroup_page(t_adv_object_palette_metagroup& metagroup, std::function<void()> reset_handler);
		~t_adv_object_palette_metagroup_page() override;

		void on_edit(t_adv_object_palette_listbox& listbox, i32 index) override;
		void on_inserted(t_adv_object_palette_listbox& listbox, i32 index) override;
		void on_inserted(t_adv_object_palette_group_listbox& listbox, i32 index) override;
		void on_moved(t_adv_object_palette_listbox& listbox, i32 old_index, i32 new_index) override;
		void on_moved(t_adv_object_palette_group_listbox& listbox, i32 old_index, i32 new_index) override;
		void on_removed(t_adv_object_palette_group_listbox& listbox, i32 index) override;
		void on_removing(t_adv_object_palette_listbox& listbox, i32 index) override;
		void on_removing(t_adv_object_palette_group_listbox& listbox, i32 index) override;

		// The two lists with their buttons (list_box_editor.h), for the tests.
		dialogs::Dialog& groups() const;
		dialogs::Dialog& palettes() const;

	protected:
		void onInit() override;

		void on_group_selected();
		void on_reset_button_clicked();

	private:
		void on_groups_changed();
		void on_palettes_changed();

		t_adv_object_palette_metagroup&                     m_metagroup;
		std::function<void()>                               m_reset_handler;
		std::unique_ptr<t_adv_object_palette_listbox>       m_palette_listbox;
		std::unique_ptr<t_adv_object_palette_group_listbox> m_group_listbox;
		i32                                                 m_selected_group = -1; // -1 for none
	};
}

#endif
