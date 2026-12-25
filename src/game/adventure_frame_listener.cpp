// Something that has to know what happens to the adventure frame.
#include "precompiled.h"

#include "adventure_frame_listener.h"

#include "adventure_frame.h"
#include "va.h"

VA(0x004ca8f0, 0x1c)
t_adventure_frame_listener::t_adventure_frame_listener(t_adventure_frame* frame) : m_frame(frame)
{
	frame->add_listener(this);
}

VA(0x004ca940, 0x16)
t_adventure_frame_listener::~t_adventure_frame_listener()
{
	if (m_frame != 0)
		m_frame->remove_listener(this);
}

VA(0x004ca960, 0x19)
void t_adventure_frame_listener::on_frame_closed()
{
	if (m_frame != 0)
		m_frame->remove_listener(this);
	m_frame = 0;
}

VA(0x004ca980, 0x10)
void t_adventure_frame_listener::stop_listening()
{
	if (m_frame != 0)
		m_frame->remove_listener(this);
}

// Evidence: this function and the next three are folded with the ordinary ones at 0x0040f600, so
// none is an inline function.
void t_adventure_frame_listener::close_dialog()
{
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
