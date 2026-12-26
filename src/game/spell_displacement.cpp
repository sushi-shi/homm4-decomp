#include "precompiled.h"

#include <math.h>
#include <stdlib.h>

// Chosen for the match, not proven: the two classes are named here, in front of the headers that
// use them.
class t_battlefield;
struct t_bitmap_cursor;

#include "angle.h"
#include "animated_window.h"
#include "battlefield.h"
#include "bitmap_cursor.h"
#include "bitmap_group_cache.h"
#include "can_cast.h"
#include "combat_actor_model_cache.h"
#include "combat_spell_registration.h"
#include "combat_spell_single_target.h"
#include "combat_target.h"
#include "direction.h"
#include "handler.h"
#include "mouse_window.h"
#include "spell_actor_animation.h"
#include "translation_animation.h"

// Pushes a creature some cells away from the side of it that the player points at.
class t_spell_displacement : public t_combat_spell_single_target
{
public:
	t_spell_displacement(t_battlefield& battlefield, t_spell spell);

	virtual double          ai_weight(t_combat_creature const& target) const;
	virtual void            begin_remote_casting(t_combat_target_list const& targets);
	virtual void            cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power);
	virtual t_action_list   generate_combat_ai_action_list(t_combat_ai& ai);
	virtual double          get_cancel_weight(t_combat_creature const& target) const;
	virtual void            initiate_remote_casting();
	virtual t_mouse_window* mouse_move(t_screen_point const& point, std::string& help_text);
	virtual bool            left_click(t_screen_point const& point);

protected:
	enum
	{
		k_cursor_count = 16
	};

	void            displace(t_counted_ptr<t_combat_creature> target, t_combat_action_message message);
	t_mouse_window* get_cursor(int direction);

	t_map_point_2d                m_direction; // 10 long
	t_cached_ptr<t_bitmap_group>  m_cursors[k_cursor_count];
	t_counted_ptr<t_mouse_window> m_cursor;
	int                           m_cursor_direction;
}; // SIZE(t_spell_displacement, 0xcc)

DATA_AT(0x00ac71b0)
static t_combat_spell_registration<t_spell_displacement> const k_displacement_registration(k_spell_displacement);

DATA_AT(0x00ac7130)
static t_bitmap_group_cache const k_arrow_cursors[] = {
	t_bitmap_group_cache("cursor.combat.arrow.northeast"),
	t_bitmap_group_cache("cursor.combat.arrow.east_northeast"),
	t_bitmap_group_cache("cursor.combat.arrow.east"),
	t_bitmap_group_cache("cursor.combat.arrow.east_southeast"),
	t_bitmap_group_cache("cursor.combat.arrow.southeast"),
	t_bitmap_group_cache("cursor.combat.arrow.south_southeast"),
	t_bitmap_group_cache("cursor.combat.arrow.south"),
	t_bitmap_group_cache("cursor.combat.arrow.south_southwest"),
	t_bitmap_group_cache("cursor.combat.arrow.southwest"),
	t_bitmap_group_cache("cursor.combat.arrow.west_southwest"),
	t_bitmap_group_cache("cursor.combat.arrow.west"),
	t_bitmap_group_cache("cursor.combat.arrow.west_northwest"),
	t_bitmap_group_cache("cursor.combat.arrow.northwest"),
	t_bitmap_group_cache("cursor.combat.arrow.north_northwest"),
	t_bitmap_group_cache("cursor.combat.arrow.north"),
	t_bitmap_group_cache("cursor.combat.arrow.north_northeast"),
};

VA(0x0085fb40, 0x175)
t_spell_displacement::t_spell_displacement(t_battlefield& battlefield, t_spell spell)
	: t_combat_spell_single_target(battlefield, spell)
{
	int i;

	m_cursor_direction = -1;
	for (i = 0; i < k_cursor_count; i++)
		m_cursors[i] = k_arrow_cursors[i].get();
}

// Retail bug: m_cursor_direction is never set, so each move of the mouse makes a new cursor.
VA(0x0085fdc0, 0x2c2)
t_mouse_window* t_spell_displacement::get_cursor(int direction)
{
	if (direction == m_cursor_direction)
		return m_cursor;

	t_bitmap_cursor cursor;

	cursor.create(m_cursors[direction]);
	m_cursor = cursor.window;

	t_cached_ptr<t_animation> animation = m_battlefield.get_spell_cursor_animation();
	t_screen_point            point;
	t_screen_point            end_point;

	end_point = m_cursors[direction]->find("end_point")->get_rect().top_left();
	point = end_point - animation->get_rect().size() / 2;

	t_window*      window = new t_animated_window(animation, point, 100, cursor.window);
	t_screen_point offset; // Dead in retail (never used); the name is ours

	point = cursor.bitmap_window->get_screen_rect().top_left();
	point = cursor.window->to_client(point);
	cursor.window->set_hot_spot(cursor.window->get_hot_spot() + point);
	return cursor.window;
}

// The last cell in that direction that has room for the creature.
//
// Retail bug: the text says 2 yards, that is 6 cells. This goes up to 8.
VA(0x00860120, 0x17a)
t_map_point_3d find_displacement_destination(t_combat_creature const& creature, t_map_point_2d direction)
{
	int const k_max_displacement = 8; // cells
	int const k_max_distance = k_max_displacement * k_max_displacement;

	t_battlefield& battlefield = creature.get_battlefield();
	t_map_point_2d start = creature.get_cell_position();
	t_map_point_2d sum;
	t_map_point_2d cell;
	t_map_point_2d result;
	bool           is_blocked = false; // Dead in retail (never read); the name is ours
	t_map_point_2d offset;
	int            steps = abs(direction.column);
	int            i;

	if (steps < abs(direction.row))
		steps = abs(direction.row);
	steps <<= 4;
	direction <<= 4;
	result = start;
	for (i = 0; i < k_max_displacement; i++)
	{
		sum += direction;

		offset = sum / steps;
		if (offset.row * offset.row + offset.column * offset.column > k_max_distance)
			break;
		cell = start + offset;
		if (!battlefield.can_place(creature, cell))
			break;
		result = cell;
	}

	t_map_point_3d position(result << 4, 0);

	position.height = battlefield.compute_terrain_height_under_object(creature, position);
	return position;
}

VA(0x008602a0, 0x12e)
void t_spell_displacement::displace(t_counted_ptr<t_combat_creature> target, t_combat_action_message message)
{
	t_map_point_3d                         destination = find_displacement_destination(*target, m_direction);
	t_counted_ptr<t_translation_animation> animation = new t_translation_animation(*target, destination);

	animation->display_action_message(message);
	target->set_animation(animation);
}

DATA_AT(0x00ac7100)
static t_combat_actor_model_cache_set k_models("spells.displacement");

VA(0x008604e0, 0x430)
void t_spell_displacement::cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power)
{
	if (m_battlefield.check_resistance(*m_caster, *target, m_spell))
	{
		double                                 scale = m_battlefield.get_model_scale();
		t_map_point_2d                         position;
		t_handler                              handler;
		int                                    angle = get_angle(m_direction);
		t_combat_action_message                message(*m_caster, get_action_text(false), k_combat_action_message_priority_2);
		t_counted_ptr<t_spell_actor_animation> animation;

		play_sound();

		t_direction     direction = get_direction(angle);
		t_combat_actor* actor = new t_unsaved_combat_actor(&m_battlefield, k_models.get(scale), k_combat_actor_action_cast_spell, direction);

		actor->move(m_battlefield, t_map_point_3d(0, 0, 0));
		position = target->get_footprint_center();
		position -= actor->get_footprint_center();
		position += get_direction_offset(opposite(direction)) * target->get_half_footprint_size();
		m_battlefield.place_object(actor, position);
		handler = add_argument(add_1st_argument(bound_handler(*this, &t_spell_displacement::displace), target), message);
		animation = new t_spell_actor_animation(m_battlefield, *actor, this, handler);
		animation->display_action_message(message);
		actor->set_animation(animation.get());
	}
}

double t_spell_displacement::ai_weight(t_combat_creature const& target) const
{
	return 0.0;
}

double t_spell_displacement::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

t_combat_spell::t_action_list t_spell_displacement::generate_combat_ai_action_list(t_combat_ai& ai)
{
	return t_action_list();
}

VA(0x00860910, 0xdf)
t_mouse_window* t_spell_displacement::mouse_move(t_screen_point const& point, std::string& help_text)
{
	t_combat_creature* target = m_battlefield.creature_hit_test(point);
	t_mouse_window*    cursor;

	m_battlefield.select_target(target);
	cursor = m_battlefield.get_blocked_cursor();
	if (target == 0)
		return cursor;
	cursor = m_battlefield.get_spell_cannot_cast_cursor();
	if (::can_cast(*m_caster, m_spell, *target, &help_text))
	{
		t_map_point_3d position = target->get_footprint_center();
		t_screen_point center = m_battlefield.subcell_to_screen_point(position);
		int            angle = get_map_angle(point, center);
		int            direction = (angle * k_cursor_count + 180) / 360;

		cursor = get_cursor(direction % k_cursor_count);
	}
	return cursor;
}

VA(0x008609f0, 0x14e)
bool t_spell_displacement::left_click(t_screen_point const& point)
{
	t_combat_creature* target = m_battlefield.creature_hit_test(point);

	if (target == 0)
		return false;
	if (!::can_cast(*m_caster, m_spell, *target, 0))
		return false;

	t_map_point_3d position = target->get_footprint_center();
	t_screen_point center = m_battlefield.subcell_to_screen_point(position);
	int            angle = get_map_angle(point, center);

	m_direction.row = -cos(angle * k_pi / 180.0) * 10.0;
	m_direction.column = sin(angle * k_pi / 180.0) * 10.0;
	m_target = target;
	if (!m_is_from_artifact)
		get_caster()->set_default_spell(m_spell);
	m_battlefield.begin_spell(target);
	return true;
}

VA(0x00860b40, 0x16f)
void t_spell_displacement::initiate_remote_casting()
{
	t_combat_target_list targets;

	targets.push_back(m_target);
	targets.push_back(m_direction);
	net_send_spell(targets);
}

VA(0x00860cb0, 0xbe)
void t_spell_displacement::begin_remote_casting(t_combat_target_list const& targets)
{
	t_combat_target_list::const_iterator iterator = targets.begin();

	m_target = iterator->get_creature();
	++iterator;
	m_direction = *iterator->get_position();
	m_battlefield.begin_spell(m_target);
}
