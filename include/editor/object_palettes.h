// The same palette files are used by the desktop and browser editors.
#ifndef EDITOR_OBJECT_PALETTES_H
#define EDITOR_OBJECT_PALETTES_H

#include <functional>
#include <memory>

#include "abstract_bitmap.h"
#include "adv_object_palette_metagroup.h"
#include "dialogs/Canvas.h"
#include "dialogs/Dialog.h"
#include "objects.h"

class t_adv_object_palette;

namespace editor
{
	class t_object_grid : public dialogs::Canvas
	{
	public:
		t_object_grid();
		void change(t_adv_object_palette* palette);
		void clear_selection();
		t_editor_adv_object const* selected() const;
		void onPaint(dialogs::Drawing& drawing) override;
		void resize();

		std::function<void()> picked;
		std::function<void()> cleared;
		std::function<void(dialogs::Point)> dragged;
		std::function<void(dialogs::Point)> dropped;

	private:
		i32 index_at(dialogs::Point point) const;
		void onButtonDown(dialogs::MouseButton button, u32 modifiers) override;
		void onButtonUp(dialogs::MouseButton button) override;
		void onPointerMoved(dialogs::Point point) override;
		void onScroll(dialogs::Axis axis, dialogs::ScrollStep step, i32 to) override;
		void onWheel(i32 notches, u32 modifiers) override;
		void draw_icons();

		t_adv_object_palette* m_palette = nullptr;
		std::unique_ptr<t_memory_bitmap<u16>> m_bitmap;
		i32 m_selected = -1;
		i32 m_columns = 1;
		i32 m_side = 1;
		i32 m_first = 0;
		u32 m_version = 0;
	};

	class t_object_palettes : public dialogs::Dialog
	{
	public:
		t_object_palettes();
		void onSize() override;
		void select_player();
		t_player_color player() const;
		std::unique_ptr<t_editor_adv_object> make_object() const;
		t_object_grid& grid;

	private:
		void change_group();
		void change_palette();
		t_adv_object_palette_metagroup m_palettes;
	};
}

#endif
