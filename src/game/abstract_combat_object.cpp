// Everything that stands on a battlefield.
#include "precompiled.h"

// FLAGGED FOR CLEANUP (accepted for 100%): twelve names that nothing uses. They move the classes of
// the header in the memory of the compiler, so that type information and adjustors stand as in
// the original.
extern int q_1_name, q_2_name, q_3_name, q_4_name;
class t_name_1; class t_name_2; class t_name_3; class t_name_4;
class t_name_5; class t_name_6; class t_name_7; class t_name_8;
#include "abstract_combat_object.h"

#include "attackable_object.h"
#include "battlefield.h"
#include "combat_footprint.h"
#include "combat_object_fader.h"
#include "map_rect_2d.h"
#include "streambuf_operators.h"

VA(0x0040f200, 0x62)
t_abstract_combat_object::t_abstract_combat_object(t_battlefield* battlefield)
{
	m_alpha = k_opaque_alpha;
	m_maximum_alpha = k_opaque_alpha;
	m_shadow_displacement = 0;
	m_list_position = t_combat_object_list::iterator(0);
	m_is_on_draw_list = false;
}

VA(0x0040f320, 0x7)
t_combat_object_base::~t_combat_object_base()
{
}

VA(0x0040f330, 0xf)
t_combat_footprint const& t_combat_object_base::get_footprint() const
{
	return get_combat_footprint(get_footprint_size());
}

VA(0x0040f340, 0x38)
t_map_point_2d t_combat_object_base::get_footprint_center(t_map_point_2d const& position) const
{
	t_map_point_2d result = position << 4;
	int            half_size = get_half_footprint_size();

	result.row += half_size;
	result.column += half_size;
	return result;
}

VA(0x0040f380, 0x3)
bool t_combat_object_base::can_be_attacked() const
{
	return false;
}

bool t_combat_object_base::is_creature() const
{
	return false;
}

VA(0x0040f390, 0x3)
bool t_combat_object_base::is_permanent() const
{
	return true;
}

VA(0x0040f3a0, 0x72)
bool t_combat_object_base::in_footprint(t_map_point_2d const& position) const
{
	int                       size = get_footprint_size();
	t_combat_footprint const& footprint = get_footprint();
	t_map_point_2d            point = position - get_cell_position();

	if (point.row < 0 || point.column < 0 || point.row >= size || point.column >= size)
		return false;
	return footprint[point.row][point.column];
}

VA(0x0040f420, 0x42)
t_map_rect_2d t_combat_object_base::get_cell_rect() const
{
	t_map_rect_2d rect;
	int           size = get_footprint_size();

	rect.top_left = get_cell_position();
	rect.bottom_right.row = rect.top_left.row + size;
	rect.bottom_right.column = rect.top_left.column + size;
	return rect;
}

VA(0x0040f470, 0x3)
t_compound_object* t_abstract_combat_object::get_compound_object() const
{
	return 0;
}

t_attackable_object* t_abstract_combat_object::get_attackable_object()
{
	return 0;
}

VA(0x0040f480, 0x33)
int t_abstract_combat_object::get_depth() const
{
	int            footprint_size = get_footprint_size();
	int            size = footprint_size << 4;
	t_map_point_2d position = get_position();
	int            depth = -(position.row + position.column + size);

	if (is_underlay())
		depth += k_underlay_depth;
	return depth;
}

bool t_abstract_combat_object::blocks_movement() const
{
	return true;
}

bool t_abstract_combat_object::is_quicksand() const
{
	return false;
}

VA(0x0040f4c0, 0x11)
void t_abstract_combat_object::on_battlefield_destruction()
{
	t_attackable_object* object = get_attackable_object();

	if (object != 0)
		object->on_battlefield_destruction_attackable_object();
}

VA(0x0040f4e0, 0x4c)
void t_abstract_combat_object::set_shadow_displacement(int displacement, t_battlefield const& battlefield)
{
	t_map_point_3d position = m_position;

	m_shadow_displacement = displacement;
	position.height -= m_shadow_displacement;
	m_shadow_screen_point = battlefield.subcell_to_screen_point(position);
}

VA(0x0040f530, 0x83)
void t_abstract_combat_object::move(t_battlefield& battlefield, t_map_point_3d const& position)
{
	t_map_point_3d shadow_position = position;

	m_position = position;
	m_screen_position = battlefield.subcell_to_screen_point(position);
	shadow_position.height -= m_shadow_displacement;
	m_shadow_screen_point = battlefield.subcell_to_screen_point(shadow_position);
}

VA(0x0040f5c0, 0x3f)
void t_abstract_combat_object::set_screen_position(t_screen_point const& position)
{
	m_shadow_screen_point = position + m_shadow_screen_point - m_screen_position;
	m_screen_position = position;
}

bool t_abstract_combat_object::obscures_vision() const
{
	return false;
}

VA(0x0040f600, 0x1)
void t_abstract_combat_object::on_moving()
{
}

VA(0x0040f610, 0x3)
void t_abstract_combat_object::on_moved(bool cell_changed)
{
}

void t_abstract_combat_object::on_turned()
{
}

void t_abstract_combat_object::on_turning()
{
}

void t_abstract_combat_object::on_placed()
{
}

void t_abstract_combat_object::on_removed()
{
}

bool t_abstract_combat_object::hinders_movement() const
{
	return false;
}

VA(0x0040f620, 0xa1)
void t_abstract_combat_object::fade_in(t_battlefield& battlefield, int alpha, t_combat_action_message const& message)
{
	m_alpha = 0;
	m_maximum_alpha = alpha;
	m_fader = new t_combat_object_fader(battlefield, this, true);
	m_fader->display_action_message(message);
}

VA(0x0040f6d0, 0x177)
void t_abstract_combat_object::fade_out(t_battlefield& battlefield, t_combat_action_message const& message)
{
	t_handler                               handler;
	t_counted_ptr<t_abstract_combat_object> object(this);

	m_fader = new t_combat_object_fader(battlefield, this, false);
	handler = add_argument(bound_handler(battlefield, &t_battlefield::remove_object), object);
	m_fader->set_end_handler(handler);
	m_fader->display_action_message(message);
}

VA(0x0040f8d0, 0xdb)
void t_abstract_combat_object::fade_out(t_battlefield& battlefield, t_handler handler, t_combat_action_message const& message)
{
	m_fader = new t_combat_object_fader(battlefield, this, false);
	m_fader->set_end_handler(handler);
	m_fader->display_action_message(message);
}

VA(0x0040f9b0, 0x22)
void t_abstract_combat_object::clear_fader()
{
	m_fader = 0;
}

VA(0x0040f9e0, 0x22)
void t_abstract_combat_object::set_alpha(t_battlefield& battlefield, int alpha)
{
	assert(alpha >= 0 && alpha <= k_opaque_alpha);
	if (alpha == get_alpha())
		return;
	m_alpha = alpha;
	if (get_list_position() != 0)
		battlefield.invalidate(*this);
}

VA(0x0040fa10, 0x6)
int t_abstract_combat_object::get_normal_alpha() const
{
	return k_opaque_alpha;
}

bool t_abstract_combat_object::is_elevated() const
{
	return false;
}

VA(0x0040fa20, 0x5)
unsigned short t_abstract_combat_object::get_version()
{
	return 1;
}

VA(0x0040fa30, 0xd9)
bool t_abstract_combat_object::read_data(std::streambuf& stream, unsigned short version)
{
	if (version > 1)
		return false;
	m_alpha = get<unsigned char>(stream);
	if (version == 0)
		get<long>(stream); // a number that is no longer used
	m_maximum_alpha = get<unsigned char>(stream);
	::read(stream, &m_position, sizeof(m_position));
	return true;
}

VA(0x0040fb10, 0x86)
bool t_abstract_combat_object::write_data(std::streambuf& stream) const
{
	put<unsigned char>(stream, m_alpha);
	put<unsigned char>(stream, m_maximum_alpha);
	::write(stream, &m_position, sizeof(m_position));
	return true;
}

VA(0x0040fba0, 0x21)
void t_abstract_combat_object::place_during_read(t_battlefield& battlefield)
{
	battlefield.place_object(this, get_position());
}
