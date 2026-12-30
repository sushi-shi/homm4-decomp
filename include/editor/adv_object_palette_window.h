// The window with the objects of one palette. All windows with the same palette share the thumbnails.
#ifndef EDITOR_ADV_OBJECT_PALETTE_WINDOW_H
#define EDITOR_ADV_OBJECT_PALETTE_WINDOW_H

#include <memory>

#include "adv_object_listing_window_base.h"

class t_adv_object_palette;

namespace editor
{
	class t_adv_object_palette_window : public t_adv_object_listing_window_base
	{
	public:
		class t_impl;

		explicit t_adv_object_palette_window(t_adv_object_palette& palette, u32 style = 0);
		~t_adv_object_palette_window() override;

		t_editor_adv_object&          get_adv_object(i32 index) override;
		t_editor_adv_object const&    get_adv_object(i32 index) const override;
		t_screen_point                get_image_size() const override;
		i32                           get_num_objects() const override;
		t_abstract_bitmap<u16> const& get_thumbnail(i32 index, bool is_selected) override;
		void insert_adv_object(i32 index, std::unique_ptr<t_editor_adv_object> object) override;
		bool is_own_drag_data(t_data_object const& data) const override;
		void move_adv_object(i32 index, i32 new_index) override;
		void remove_adv_object(i32 index) override;
		void replace_adv_object(i32 index, std::unique_ptr<t_editor_adv_object> object) override;
		void write_drag_data(t_data_object& data) const override;

	private:
		std::unique_ptr<t_impl> m_impl;
	};
}

#endif
