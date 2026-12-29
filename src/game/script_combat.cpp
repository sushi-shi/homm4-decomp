#include "precompiled.h"

#include "script_combat.h"

#include "adventure_ai.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "combat_context.h"
#include "creature.h"
#include "creature_array.h"
#include "run_combat.h"
#include "script_context.h"
#include "streambuf_operators.h"

namespace
{
	int const k_front_of_backpack = 32000; // what lies behind the end goes to the front
}

// The combat between the creatures of the script, which attack, and the army.
class t_combat_context_script : public t_combat_context
{
public:
	t_combat_context_script(t_creature_array* attacker, t_creature_array* defender, t_adv_map_point const& location,
	                        t_town* town, t_ownable_garrisonable_adv_object const* garrison);

	virtual bool const*           get_are_real_armies() const;
	virtual t_combat_context_type get_type() const;
	virtual void                  on_combat_end(t_combat_result result);
	virtual bool                  read(std::streambuf& stream, t_adventure_map& map, t_saved_combat& saved_combat);
	virtual bool                  write(std::streambuf& stream) const;

	t_combat_result get_result() const;

private:
	t_combat_result m_result;
}; // SIZE(t_combat_context_script, 0xd0)

// Dead in retail (never called): t_script_combat::do_action should ask it.
t_combat_result t_combat_context_script::get_result() const
{
	return m_result;
}

t_script_combat::t_script_combat()
	: m_target(k_script_army_target_this), m_opponents(new t_creature_array)
{
}

// Retail bug: the base is not copied, so the copy has neither of the two actions
// that follow the combat.
t_script_combat::t_script_combat(t_script_combat const& other)
	: m_target(other.m_target), m_opponents(other.m_opponents)
{
}

VA(0x00823fe0, 0xb1)
t_script_combat::~t_script_combat()
{
}

VA(0x008240a0, 0x97)
bool t_script_combat::read(std::streambuf& stream, int version)
{
	if (!t_script_branch_action::read(stream, version))
		return false;
	m_target = get<t_script_army_target>(stream);
	if (version < k_script_version_with_patrol)
		return m_opponents->read_version(stream, 0);
	if (version < k_script_version_with_creature_array_version)
		return m_opponents->read_version(stream, 1);
	return m_opponents->read(stream);
}

VA(0x00824140, 0x7e)
bool t_script_combat::read_from_map(std::streambuf& stream, int version)
{
	return read_script_target_from_map(stream, version, m_target) && m_opponents->read_from_map(stream)
	       && t_script_branch_action::read_from_map(stream, version);
}

VA(0x008241c0, 0x58)
bool t_script_combat::write(std::streambuf& stream) const
{
	if (!t_script_branch_action::write(stream))
		return false;
	put(stream, m_target);
	return m_opponents->write(stream);
}

t_script_combat& t_script_combat::operator=(t_script_combat const& other)
{
	t_script_branch_action::operator=(other);
	m_target = other.m_target;
	m_opponents = other.m_opponents;
	return *this;
}

VA(0x00824220, 0x26)
bool t_script_combat::choose_branch(t_script_context_hero const& context) const
{
	if (context.army == NULL)
		return false;
	return do_action(context.adventure_map, context.army, context.player, context.location);
}

VA(0x00824250, 0x52)
bool t_script_combat::choose_branch(t_script_context_town const& context) const
{
	if (get_target() == k_script_army_target_garrison)
		return do_action(context.adventure_map, context.army, context.army->get_owner(), context.location);
	return do_action(context.adventure_map, context.other_army, context.other_player, context.location);
}

bool t_script_combat::choose_branch(t_script_context_object const& context) const
{
	assert(false);
	return false;
}

VA(0x008242b0, 0x26)
bool t_script_combat::choose_branch(t_script_context_army const& context) const
{
	if (context.army == NULL)
		return false;
	return do_action(context.adventure_map, context.army, context.player, context.location);
}

bool t_script_combat::choose_branch(t_script_context_global const& context) const
{
	assert(false);
	return false;
}

t_combat_context_script::t_combat_context_script(t_creature_array* attacker, t_creature_array* defender,
                                                 t_adv_map_point const& location, t_town* town,
                                                 t_ownable_garrisonable_adv_object const* garrison)
	: t_combat_context(attacker, defender, location, town, garrison)
{
}

t_combat_context_type t_combat_context_script::get_type() const
{
	return k_combat_context_script;
}

bool t_combat_context_script::read(std::streambuf& stream, t_adventure_map& map, t_saved_combat& saved_combat)
{
	assert(false);
	return false;
}

bool t_combat_context_script::write(std::streambuf& stream) const
{
	assert(false);
	return false;
}

VA(0x00824310, 0x6)
bool const* t_combat_context_script::get_are_real_armies() const
{
	DATA_AT(0x00991d78)
	static bool const k_are_real_armies[] = {false, true};

	return k_are_real_armies;
}

VA(0x00824320, 0xd)
void t_combat_context_script::on_combat_end(t_combat_result result)
{
	m_result = result;
}

// Retail bug: the result of the combat is not asked, and the answer is always false. So the second
// action follows, which the campaign editor calls "If Defeated", whoever wins, and the first one,
// "If Victorious", never does. Pandora's box in the third map of the Chaos campaign has 100,000
// gold for the victory over its 24 efreet, and nobody gets them.
//
// Evidence: both returns are `xor al, al`; so are those of 1.0 (0x0079f820) and 2.2 (0x00819bd0).
// Some map makers knew: in the fourth map of the Nature campaign, "Minutes after our victory"
// stands in the second action and the loss of the game in the first.
VA(0x00824330, 0x23c)
bool t_script_combat::do_action(t_adventure_map* map, t_creature_array* army, t_player* player,
                                t_adv_map_point const& point) const
{
	if (map->get_map_window() != NULL)
		map->get_map_window()->halt_movement();
	map->get_ai().halt_movement();

	t_script_context_army army_context(map, army, player, NULL, NULL, NULL, NULL); // Dead in retail (never used): the debug build has it

	if (map->is_game_over())
		return false;

	t_creature_array opponents;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack const& stack = get_opponents()[i];

		if (stack.get_creature_type() == k_creature_none)
			continue;

		t_counted_ptr<t_creature_stack> creature = new t_creature(stack.get_creature_type(), stack.get_number());
		int                             backpack_count = stack.get_backpack_count();

		for (int j = 0; j < backpack_count; j++)
			creature->add_to_backpack(stack.get_backpack_slot(j), k_front_of_backpack);
		opponents.swap(creature, i);
	}

	t_counted_ptr<t_combat_context_script> context;

	context = new t_combat_context_script(&opponents, army, point, NULL, NULL);
	run_combat(*context, false, false);
	return false;
}
