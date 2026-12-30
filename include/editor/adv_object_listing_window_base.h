// A window with the pictures of objects in rows, from which the user takes one with the pointer. An object can be dragged
// to another place, to another such window and to the map, and it can be changed, copied and deleted.
//
//     +------+------+------+--+
//     | [##] | [##] | [##] |^ |
//     +------+------+------+  |
//     | [##] | [##] |      |v |
//     +------+------+------+--+
#ifndef EDITOR_ADV_OBJECT_LISTING_WINDOW_BASE_H
#define EDITOR_ADV_OBJECT_LISTING_WINDOW_BASE_H

#include <functional>
#include <memory>

#include "abstract_bitmap.h"
#include "dialogs/Canvas.h"
#include "drag_drop.h"
#include "editor_adv_object.h"
#include "screen_point.h"

namespace dialogs
{
	class Menu;
}

namespace editor
{
	// The size of the pictures in the lists of the editor.
	extern t_screen_point const k_palette_thumbnail_size;

	class t_adv_object_listing_window_base : public dialogs::Canvas, public t_drop_target
	{
	public:
		class t_impl;

		enum
		{
			k_no_selection = -1 // no object is chosen, or none is under the mouse
		};

		explicit t_adv_object_listing_window_base(u32 style = 0);
		~t_adv_object_listing_window_base() override;

		t_screen_point             get_cell_size() const; // with the frame and the space around the picture
		t_screen_rect              get_object_rect(i32 index) const;
		t_editor_adv_object const* get_selected_object() const;
		i32                        get_selection() const; // or k_no_selection
		void                       offset_selection(i32 offset);
		void                       redraw();
		void                       select_object(i32 index);
		void                       set_context_menu_handler(std::function<void(dialogs::Menu& menu)> handler);
		// Whether an object of another window is moved, and not copied, without a key.
		void                       set_moves_by_default(bool moves_by_default);
		void                       set_selection(i32 index); // draws nothing
		void                       update_scroll_bar();
		void                       on_size();

		// Something that has no canvas of its own lets this one follow the pointer, which has begun to drag the object.
		void begin_drag(t_data_object data_object, u32 effects);

		void OnEditProperties();
		void OnEditDelete();
		void OnEditCut();
		void OnEditCopy();
		void OnEditPaste();
		void OnPasteObject();
		// A command of the menu that the base does not know.
		virtual void on_command(i32) {}

		virtual t_editor_adv_object&          get_adv_object(i32 index) = 0;
		virtual t_editor_adv_object const&    get_adv_object(i32 index) const = 0;
		virtual t_screen_point                get_image_size() const = 0;
		virtual i32                           get_num_objects() const = 0;
		virtual t_abstract_bitmap<u16> const& get_thumbnail(i32 index, bool is_selected) = 0;
		virtual void insert_adv_object(i32 index, std::unique_ptr<t_editor_adv_object> object) = 0;
		// Whether the dragged object is from this window. The data is from write_drag_data.
		virtual bool is_own_drag_data(t_data_object const& data) const = 0;
		virtual void move_adv_object(i32 index, i32 new_index) = 0;
		virtual void remove_adv_object(i32 index) = 0;
		virtual void replace_adv_object(i32 index, std::unique_ptr<t_editor_adv_object> object) = 0;
		virtual void write_drag_data(t_data_object& data) const = 0;

		// Not in the original: the button has gone down here, and what went down on an object came up again in the same
		// place. The main window lets the next click on the map place the object then.
		std::function<void()> on_pressed;
		std::function<void()> on_clicked;

		void onPaint(dialogs::Drawing& drawing) override;
		bool press(dialogs::KeyPress press) override;
		bool takesFocus() const override { return true; }

		t_drop_effect on_drag_enter(t_data_object const& data_object, u32 key_state, dialogs::Point point) override;
		void          on_drag_leave() override;
		t_drop_effect on_drag_over(t_data_object const& data_object, u32 key_state, dialogs::Point point) override;
		bool          on_drop(t_data_object const& data_object, t_drop_effect effect, dialogs::Point point) override;

	protected:
		void onScroll(dialogs::Axis axis, dialogs::ScrollStep step, i32 to) override;
		void onWheel(i32 notches, u32 modifiers) override;
		void onButtonDown(dialogs::MouseButton button, u32 modifiers) override;
		void onButtonUp(dialogs::MouseButton button) override;
		void onPointerMoved(dialogs::Point point) override;
		void onDoubleClick() override;
		void onCaptureLost() override;
		void onKey(dialogs::KeyPress press) override;

	private:
		std::unique_ptr<t_impl> m_impl;
	};
}

#endif
