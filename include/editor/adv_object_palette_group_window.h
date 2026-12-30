// The palettes of a group, of which one is open:
//
//     [Mines                  v]    the original has a bar for each palette
//     | [##] | [##] | [##] |  |
//     | [##] | [##] |      |  |
#ifndef EDITOR_ADV_OBJECT_PALETTE_GROUP_WINDOW_H
#define EDITOR_ADV_OBJECT_PALETTE_GROUP_WINDOW_H

#include <memory>
#include <vector>

#include "adv_object_palette_group.h"
#include "adv_object_palette_window.h"
#include "canvas_panel.h"

namespace editor
{
	class t_adv_object_palette_group_window : public dialogs::Dialog, private t_adv_object_palette_group_viewer
	{
	public:
		// The style is for the windows of the palettes.
		explicit t_adv_object_palette_group_window(t_adv_object_palette_group& group, u32 style = 0);
		~t_adv_object_palette_group_window() override;

		t_editor_adv_object const*   get_selected_object() const; // null for none
		t_adv_object_palette_window* get_active_window() const;   // null for none
		void                         set_window_handler(std::function<void(t_adv_object_palette_window& window)> handler);
		void                         onSize() override;

	private:
		using t_bar = t_canvas_panel<t_adv_object_palette_window>;

		void ActivateBar(i32 index);
		i32  GetBarCount() const { return static_cast<i32>(m_bars.size()); }
		void InsertBar(i32 index, t_adv_object_palette& palette);
		void RemoveBar(i32 index);

		void OnChangeBar(); // remembers the bar for the next start
		void insert_palettes();
		void on_clearing(t_adv_object_palette_group& group) override;
		void on_moving_palette(t_adv_object_palette_group& group, i32 old_index, i32 new_index) override;
		void on_palette_inserted(t_adv_object_palette_group& group, i32 index) override;
		void on_palette_moved(t_adv_object_palette_group& group, i32 old_index, i32 new_index) override;
		void on_removing_palette(t_adv_object_palette_group& group, i32 index) override;

		t_adv_object_palette_group&         m_group;
		u32                                 m_window_style;
		std::vector<std::unique_ptr<t_bar>> m_bars;
		i32                                 m_active_bar = -1;
		std::function<void(t_adv_object_palette_window& window)> m_window_handler;
	};
}

#endif
