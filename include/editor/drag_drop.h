// Dragging an object between the map, the palettes and the layers of a brush, in place of what OLE does for the original:
//
//     +---------------+-----------+
//     | map           | palette   |   The canvas where the button went down has the pointer until it comes up. The one
//     |      [+] <----|--- [+]    |   below the pointer is the drop target: it shows the object and says what letting go
//     +---------------+-----------+   of it would do.
#ifndef EDITOR_DRAG_DROP_H
#define EDITOR_DRAG_DROP_H

#include <functional>
#include <memory>
#include <optional>
#include <typeinfo>

#include "dialogs/Canvas.h"
#include "editor_adv_object.h"
#include "screen_point.h"

namespace editor
{
	enum t_drop_effect : u32
	{
		k_drop_effect_none = 0,
		k_drop_effect_copy = 1,
		k_drop_effect_move = 2
	};

	// The dragged object, and what the source writes behind it: the class of the palette, the layer or the map that it is
	// from, with the address. An object without them is from the list of all models.
	struct t_data_object
	{
		std::unique_ptr<t_editor_adv_object> object;
		std::type_info const* source_type = nullptr;
		void const* source = nullptr;
		std::optional<t_screen_point> offset; // the point of the image where the pointer holds it
	};

	class t_drop_target
	{
	public:
		virtual t_drop_effect on_drag_enter(t_data_object const& data_object, u32 key_state, dialogs::Point point) = 0;
		virtual void on_drag_leave() = 0;
		virtual t_drop_effect on_drag_over(t_data_object const& data_object, u32 key_state, dialogs::Point point) = 0;
		virtual bool on_drop(t_data_object const& data_object, t_drop_effect effect, dialogs::Point point) = 0;

	protected:
		~t_drop_target() = default;
	};

	// A canvas has one, and passes on what it hears of the pointer while is_active().
	class t_drag_drop
	{
	public:
		// The canvas captures the pointer. Until that has left its place this is a click. The function gets the effect in
		// the end, when the pointer is free again.
		void do_drag_drop(dialogs::Canvas& canvas, t_data_object data_object, u32 effects,
		                  std::function<void(t_drop_effect effect)> done);
		bool is_active() const { return m_canvas != nullptr; }
		// Whether the last one was more than a click.
		bool was_moved() const { return m_is_moved; }
		void set_moved() { m_is_moved = true; }

		void on_pointer_moved();
		void on_button_up();
		// The canvas has lost the pointer.
		void cancel();

	private:
		void drag();
		void end(t_drop_effect effect);

		dialogs::Canvas* m_canvas = nullptr;
		t_data_object m_data_object;
		u32 m_effects = 0;
		std::function<void(t_drop_effect effect)> m_done;
		dialogs::Point m_start;
		bool m_is_moved = false;
		t_drop_target* m_target = nullptr;
		dialogs::Point m_point; // in the target
		t_drop_effect m_effect = k_drop_effect_none;
	};
}

#endif
