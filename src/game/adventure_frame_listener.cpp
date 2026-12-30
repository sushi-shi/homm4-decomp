#include "precompiled.h"

#include "adventure_frame_listener.h"

#include "adventure_frame.h"

t_adventure_frame_listener::t_adventure_frame_listener(t_adventure_frame* frame) : m_frame(frame)
{
	frame->add_listener(this);
}

t_adventure_frame_listener::~t_adventure_frame_listener()
{
	if (m_frame != NULL)
		m_frame->remove_listener(this);
}

void t_adventure_frame_listener::on_frame_closed()
{
	if (m_frame != NULL)
		m_frame->remove_listener(this);
	m_frame = NULL;
}

void t_adventure_frame_listener::on_armies_changed()
{
}

void t_adventure_frame_listener::on_materials_changed()
{
}

void t_adventure_frame_listener::on_towns_changed()
{
}

void t_adventure_frame_listener::close_dialog()
{
}

void t_adventure_frame_listener::stop_listening()
{
	if (m_frame != NULL)
		m_frame->remove_listener(this);
}
