#include "precompiled.h"

#include "discrete_event.h"

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "basic_dialog.h"
#include "enum_operators.h"
#include "player.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	// The version of the script event inside. It has had only one.
	inline int to_base_map_format_version(int)
	{
		return 0;
	}
}

VA(0x00705c60, 0x34)
t_discrete_event::t_discrete_event()
{
}

VA(0x00705ca0, 0xf2)
void t_discrete_event::execute_effects(t_player& player, t_adventure_frame* frame) const
{
	player.gain(m_materials);
	if (!m_message.empty() && !player.is_computer())
	{
		frame->get_map_window()->halt_movement();

		t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(0);

		dialog->add_materials(m_materials, true);
		dialog->set_text(m_message, k_justify_left);
		dialog->add_ok_button();
		dialog->open(false);
		dialog->run_modal(false);
	}
}

VA(0x00705da0, 0x80)
bool t_discrete_event::read(std::streambuf& stream, int version)
{
	if (!t_script_event::read(stream, version) || !read_string16(stream, m_message))
		return false;
	for (t_material i = k_gold; i < k_material_count; enum_incr(i))
		m_materials[i] = get<int>(stream);
	return true;
}

VA(0x00705e20, 0x7d)
bool t_discrete_event::read_from_map(std::streambuf& stream, int map_format_version)
{
	if (!t_script_event::read_from_map(stream, to_base_map_format_version(map_format_version))
	    || !read_string16(stream, m_message))
		return false;
	for (t_material i = k_gold; i < k_material_count; enum_incr(i))
		m_materials[i] = get<int>(stream);
	return true;
}

VA(0x00705ea0, 0xb4)
bool t_discrete_event::write(std::streambuf& stream) const
{
	if (!t_script_event::write(stream) || !write_string16(stream, m_message))
		return false;
	for (t_material i = k_gold; i < k_material_count; enum_incr(i))
		put<int>(stream, m_materials[i]);
	return true;
}
