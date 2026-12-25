#include "precompiled.h"
#include "drag_artifact.h"
#include "artifact_icon.h"
#include "artifact_properties.h"
#include "bitmap_layer.h"
#include "bitmap_layer_cache_window.h"
#include "cached_ptr.h"
#include "creature_stack.h"

#include "va.h"

VA(0x00705fa0, 0x212)
t_drag_artifact_source::t_drag_artifact_source(t_screen_rect const& rect, t_artifact_slot slot,
                                               t_drag_artifact_source_holder* holder, t_window* parent)
	: t_window(rect, k_transparent, parent), m_slot(slot), m_holder(holder)
{
	m_icon = new t_artifact_icon(t_artifact(), t_screen_point(0, 0), this);
}

VA(0x00706390, 0xd7)
void t_drag_artifact_source::set(t_artifact const& artifact, t_creature_stack* stack, int backpack_slot)
{
	m_artifact = artifact;
	m_backpack_slot = backpack_slot;
	m_stack = stack;
	m_icon->set_artifact(artifact);
}

VA(0x00706470, 0xab)
bool t_drag_artifact_source::accept_drag(t_drag_object* object, t_mouse_event const& event)
{
	t_counted_ptr<t_drag_artifact> drag = dynamic_cast<t_drag_artifact*>(object);

	if (drag != 0)
	{
		m_holder->accept_artifact_drag(drag, this);
		return true;
	}
	return t_window::accept_drag(object, event);
}

VA(0x00706520, 0x242)
void t_drag_artifact_source::restore(t_artifact const& artifact)
{
	m_artifact = artifact;
	m_holder->restore(this);
}

void t_drag_artifact_source::drag_accepted(t_window* window)
{
	m_holder->artifact_accepted(this, window);
}

VA(0x00706770, 0x1a)
void t_drag_artifact_source::drag_event(t_mouse_event const& event)
{
	if (m_artifact.get_icon() == k_artifact_none)
		return;
	m_holder->begin_artifact_drag(this);
}

void t_drag_artifact_source::update()
{
	m_holder->update_artifacts();
}

VA(0x00706790, 0x19d)
t_drag_artifact::t_drag_artifact(t_artifact const& artifact, t_drag_artifact_source* source)
	: t_drag_object(t_screen_point(0, 0)), m_source(source), m_artifact(artifact)
{
	t_cached_ptr<t_bitmap_layer> icon = get_icon(artifact.get_icon());
	t_screen_rect                rect = icon->get_rect();

	set_hot_spot(t_screen_point(rect.right / 2, rect.bottom / 2));
	t_window* window = new t_bitmap_layer_cache_window(icon, t_screen_point(0, 0), this, true); // the parent keeps it
}

VA(0x00706960, 0x1be)
t_drag_artifact::~t_drag_artifact()
{
	if (m_artifact.get_icon() != k_artifact_none)
		m_source->restore(m_artifact);
	m_source->update();
}

VA(0x00706b20, 0x163)
void t_drag_artifact::accepted(t_window* window)
{
	m_artifact = t_artifact();
	m_source->drag_accepted(window);
}

VA(0x00706c90, 0x7)
t_window* t_drag_artifact::get_drag_source() const
{
	return m_source;
}
