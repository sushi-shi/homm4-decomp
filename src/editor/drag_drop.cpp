#include "precompiled.h"

#include "drag_drop.h"

#include <cstdlib>
#include <utility>

#include "dialogs/Dialog.h"

namespace
{
	using namespace dialogs;

	Cursor const k_arrow;
	Cursor const k_no_entry{ Cursor::Shape::NoEntry, {}, {} };

	struct t_place
	{
		editor::t_drop_target* target;
		Point point;
	};

	bool contains(Rect const& rect, Point point)
	{
		return point.x >= rect.x && point.x < rect.right() && point.y >= rect.y && point.y < rect.bottom();
	}

	// The canvas that takes objects at a point of a dialog.
	t_place find_target(Dialog const& dialog, Point point)
	{
		for (auto* control : dialog.children())
		{
			if (!control->isVisible() || !contains(control->rect(), point))
				continue;
			Point const inside{ point.x - control->rect().x, point.y - control->rect().y };

			if (control->kind() == Kind::Panel)
			{
				if (auto place = find_target(static_cast<Dialog const&>(*control), inside); place.target)
					return place;
			}
			else if (auto* target = dynamic_cast<editor::t_drop_target*>(control))
			{
				auto const area = static_cast<Canvas const*>(control)->client();

				if (contains(area, inside))
					return { target, { inside.x - area.x, inside.y - area.y } };
			}
		}
		return { nullptr, {} };
	}

	t_place find_target(Canvas const& canvas)
	{
		auto const area = canvas.client();
		Point point{ canvas.pointer().x + area.x, canvas.pointer().y + area.y };
		Control const* outer = &canvas;

		for (; outer->parent(); outer = outer->parent())
		{
			point.x += outer->rect().x;
			point.y += outer->rect().y;
		}
		return find_target(static_cast<Dialog const&>(*outer), point);
	}

	// As MFC does it: a move that the source does not allow becomes a copy, and the other way round.
	editor::t_drop_effect filter(editor::t_drop_effect effect, u32 allowed)
	{
		if (effect & allowed)
			return effect;
		switch (effect)
		{
		case editor::k_drop_effect_copy:
			if (allowed & editor::k_drop_effect_move)
				return editor::k_drop_effect_move;
			break;
		case editor::k_drop_effect_move:
			if (allowed & editor::k_drop_effect_copy)
				return editor::k_drop_effect_copy;
			break;
		case editor::k_drop_effect_none: break;
		}
		return editor::k_drop_effect_none;
	}
}

void editor::t_drag_drop::do_drag_drop(Canvas& canvas, t_data_object data_object, u32 effects,
                                       std::function<void(t_drop_effect effect)> done)
{
	cancel();
	m_canvas = &canvas;
	m_data_object = std::move(data_object);
	m_effects = effects;
	m_done = std::move(done);
	m_start = canvas.pointer();
	m_is_moved = false;
	m_canvas->capture();
}

void editor::t_drag_drop::on_pointer_moved()
{
	auto point = m_canvas->pointer();

	if (!m_is_moved && std::abs(point.x - m_start.x) < 4 && std::abs(point.y - m_start.y) < 4)
		return;
	m_is_moved = true;
	drag();
}

void editor::t_drag_drop::drag()
{
	auto place = find_target(*m_canvas);
	u32 key_state = m_canvas->modifiers();

	if (m_target && m_target != place.target)
		m_target->on_drag_leave();
	m_point = place.point;
	m_effect = k_drop_effect_none;
	if (auto* old_target = std::exchange(m_target, place.target); m_target)
		m_effect = m_target != old_target ? m_target->on_drag_enter(m_data_object, key_state, m_point)
		                                  : m_target->on_drag_over(m_data_object, key_state, m_point);
	m_effect = filter(m_effect, m_effects);
	m_canvas->setCursor(m_effect == k_drop_effect_none ? k_no_entry : k_arrow);
}

void editor::t_drag_drop::on_button_up()
{
	auto effect = k_drop_effect_none;

	if (m_is_moved)
	{
		drag();
		if (auto* target = std::exchange(m_target, nullptr))
		{
			if (m_effect == k_drop_effect_none)
				target->on_drag_leave();
			else if (target->on_drop(m_data_object, m_effect, m_point))
				effect = m_effect;
		}
	}
	end(effect);
}

void editor::t_drag_drop::cancel()
{
	if (is_active())
		end(k_drop_effect_none);
}

void editor::t_drag_drop::end(t_drop_effect effect)
{
	if (auto* target = std::exchange(m_target, nullptr))
		target->on_drag_leave();
	auto* canvas = std::exchange(m_canvas, nullptr);
	auto done = std::exchange(m_done, nullptr);

	canvas->setCursor(k_arrow);
	canvas->releaseCapture();
	m_data_object = {};
	done(effect);
}
