// All groups of palettes, of which one is in front:
//
//     [Towns and Mines        v]    the original has tabs
//     | the window of the group |
#ifndef EDITOR_ADV_OBJECT_PALETTE_METAGROUP_WINDOW_H
#define EDITOR_ADV_OBJECT_PALETTE_METAGROUP_WINDOW_H

#include <memory>
#include <vector>

#include "adv_object_palette_group_window.h"
#include "adv_object_palette_metagroup.h"

namespace editor
{
	class t_adv_object_palette_metagroup_window : public dialogs::Dialog, private t_adv_object_palette_metagroup_viewer
	{
	public:
		explicit t_adv_object_palette_metagroup_window(t_adv_object_palette_metagroup& metagroup, u32 style = 0);
		~t_adv_object_palette_metagroup_window() override;

		t_editor_adv_object const*   get_selected_object() const; // null for none
		t_adv_object_palette_window* get_active_window() const;   // null for none
		// Is told of each window with a palette, those that come later too.
		void                         set_window_handler(std::function<void(t_adv_object_palette_window& window)> handler);
		void                         onSize() override;
		void                         select_group(i32 index);

	private:
		void on_select_group();
		void insert_group(t_adv_object_palette_group& group, i32 index);
		void insert_groups();
		void on_clearing(t_adv_object_palette_metagroup& metagroup) override;
		void on_moving_palette_group(t_adv_object_palette_metagroup& metagroup, i32 old_index, i32 new_index) override;
		void on_palette_group_inserted(t_adv_object_palette_metagroup& metagroup, i32 index) override;
		void on_palette_group_moved(t_adv_object_palette_metagroup& metagroup, i32 old_index, i32 new_index) override;
		void on_removing_palette_group(t_adv_object_palette_metagroup& metagroup, i32 index) override;
		void on_replaced(t_adv_object_palette_metagroup& metagroup) override;
		void on_replacing(t_adv_object_palette_metagroup& metagroup) override;
		void remove_group(i32 index);
		void remove_groups();

		t_adv_object_palette_metagroup&                                 m_metagroup;
		u32                                                             m_window_style;
		std::vector<std::unique_ptr<t_adv_object_palette_group_window>> m_windows;
		i32                                                             m_selection = -1; // of the tabs
		std::function<void(t_adv_object_palette_window& window)>        m_window_handler;
	};
}

#endif
