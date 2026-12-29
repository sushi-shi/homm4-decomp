#include "precompiled.h"

#include "stationary_adventure_object.h"

#include "adv_object_icon_type.h"
#include "adv_object_model.h"
#include "adv_object_strings.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "mouse_event.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "streambuf_operators.h"

namespace
{
	// The subtypes of a bridge, by their keywords in adv_object_type.cpp.
	enum t_bridge_type
	{
		k_bridge_span,
		k_bridge_ramp
	};
}

VA(0x00875c70, 0x2a)
std::string t_stationary_adventure_object::get_name() const
{
	return ::get_name(get_type());
}

VA(0x00875ca0, 0xc)
t_qualified_adv_object_type const& t_stationary_adventure_object::get_type() const
{
	return get_model().get_qualified_type();
}

VA(0x00875cb0, 0xc)
int t_stationary_adventure_object::get_major_subtype() const
{
	return get_type().major_subtype();
}

VA(0x00875cc0, 0xc)
int t_stationary_adventure_object::get_minor_subtype() const
{
	return get_type().minor_subtype();
}

t_qualified_adv_object_type const& t_stationary_adventure_object::get_model_type() const
{
	return get_model().get_qualified_type();
}

VA(0x00875cd0, 0x1e1)
std::string t_stationary_adventure_object::get_text(std::string const& key) const
{
	return replace_keywords(get_string(get_type(), key), "%object_name", get_string(get_type(), "name"));
}

VA(0x00875ec0, 0x230)
void t_stationary_adventure_object::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	std::string text = get_string(get_type(), "help");

	if (text.empty())
		return;
	text = replace_keywords(text, "%object_name", get_name());
	show_popup_text(text, event.screen_point);
}

VA(0x008760f0, 0xd2)
t_screen_point t_stationary_adventure_object::get_dialog_bottom(t_level_map_point_2d const& point) const
{
	t_adventure_map*             map = get_map();
	t_adventure_map_window*      window = map->get_map_window();
	t_level_map_point_2d         position;
	t_screen_point               result;

	position = get_position();
	result = map->get_screen_point(point) - window->get_view_pos();
	result.y -= map->compute_height(*this, position);
	result.y -= 64;
	return result;
}

VA(0x008761d0, 0x16)
bool t_stationary_adventure_object::is_bridge() const
{
	return get_type().get() == k_adv_object_bridge;
}

bool t_stationary_adventure_object::is_deleted_by_deletion_marker() const
{
	return true;
}

VA(0x008761f0, 0x22)
bool t_stationary_adventure_object::is_ramp() const
{
	t_qualified_adv_object_type const& type = get_type();

	return type.get() == k_adv_object_bridge && type.major_subtype() == k_bridge_ramp;
}

VA(0x00876220, 0x19)
int t_stationary_adventure_object::get_subimage_depth_offset(int subimage) const
{
	int result = t_abstract_stationary_adv_object::get_subimage_depth_offset(subimage);

	if (m_position.on_bridge)
		result--;
	return result;
}

VA(0x00876240, 0x11f)
bool t_stationary_adventure_object::write_object(std::streambuf& stream) const
{
	put<bool>(stream, false); // no army
	write_string16(stream, get_model_name());
	::write(stream, get_type());
	return write(stream);
}

bool t_stationary_adventure_object::write(std::streambuf& stream) const
{
	return true;
}

VA(0x00876360, 0x5)
bool t_stationary_adventure_object::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	return true;
}

VA(0x00876370, 0x15)
t_adv_object_icon_type t_stationary_adventure_object::get_icon_type() const
{
	return ::get_icon_type(get_type());
}
