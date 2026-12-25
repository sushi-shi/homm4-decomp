// An artifact that hangs on the mouse, and the place in a window that it was taken from.
#ifndef DRAG_ARTIFACT_H
#define DRAG_ARTIFACT_H

#include "artifact.h"
#include "artifact_type.h"
#include "counted_ptr.h"
#include "drag_object.h"
#include "window.h"

class t_artifact_icon;
class t_creature_stack;
class t_drag_artifact;
class t_drag_artifact_source;

class t_drag_artifact_source_holder
{
public:
	virtual ~t_drag_artifact_source_holder()
	{
	}

	virtual void accept_artifact_drag(t_drag_artifact* drag, t_drag_artifact_source* source) = 0;
	virtual void artifact_accepted(t_drag_artifact_source* source, t_window* window) = 0;
	virtual void begin_artifact_drag(t_drag_artifact_source* source) = 0;
	virtual void restore(t_drag_artifact_source* source) = 0;
	virtual void update_artifacts() = 0;
}; // SIZE(t_drag_artifact_source_holder, 0x4)

class t_drag_artifact_source : public t_window
{
public:
	t_drag_artifact_source(t_screen_rect const& rect, t_artifact_slot slot, t_drag_artifact_source_holder* holder,
	                       t_window* parent);

	virtual bool      accept_drag(t_drag_object* object, t_mouse_event const& event);
	void              drag_accepted(t_window* window);
	void              update();
	virtual void      drag_event(t_mouse_event const& event);
	t_artifact const& get_artifact() const
	{
		return m_artifact;
	}
	int get_backpack_slot() const
	{
		return m_backpack_slot;
	}
	t_artifact_slot get_slot() const
	{
		return m_slot;
	}
	t_creature_stack* get_stack() const
	{
		return m_stack;
	}
	void restore(t_artifact const& artifact);
	void set(t_artifact const& artifact, t_creature_stack* stack, int backpack_slot);

protected:
	t_artifact                      m_artifact;
	int                             m_backpack_slot;
	t_artifact_slot                 m_slot;
	t_counted_ptr<t_creature_stack> m_stack;
	t_drag_artifact_source_holder*  m_holder;
	t_counted_ptr<t_artifact_icon>  m_icon;
}; // SIZE(t_drag_artifact_source, 0x134)

class t_drag_artifact : public t_drag_object
{
public:
	t_drag_artifact(t_artifact const& artifact, t_drag_artifact_source* source);
	virtual ~t_drag_artifact();

	virtual void accepted(t_window* window);
	t_artifact&  get_artifact()
	{
		return m_artifact;
	}
	virtual t_window*                     get_drag_source() const;
	t_counted_ptr<t_drag_artifact_source> get_source()
	{
		return m_source;
	}

protected:
	t_counted_ptr<t_drag_artifact_source> m_source;
	t_artifact                            m_artifact;
}; // SIZE(t_drag_artifact, 0x12c)

#endif
