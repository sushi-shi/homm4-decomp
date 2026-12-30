#include "precompiled.h"

#include "abstract_combat_creature.h"
#include "artifact.h"
#include "battlefield_size.h"
#include "bitmap_layer.h"
#include "cached_ptr.h"
#include "creature_ability.h"
#include "creature_array.h"
#include "creature_stack.h"
#include "hero.h"
#include "spell_properties.h"
#include "streambuf_operators.h"

int const k_version = 1;

bool t_abstract_target::belongs_to(bool defender) const
{
	return false;
}

bool t_abstract_target::controlled_by(bool defender) const
{
	return false;
}

bool t_abstract_target::is_active(t_spell spell) const
{
	return false;
}

t_abstract_combat_creature::t_abstract_combat_creature()
{
	m_original_place = t_creature_array::k_no_slot;
	m_belongs_to_defender = false;
	m_has_retaliated = false;
	m_has_moved = false;
	m_number = 0;
	m_permanent_deaths = 0;
	m_shots = 0;
	m_spell_points = 0;
	m_magic_resistance = 0;
}

t_abstract_combat_creature::t_abstract_combat_creature(t_creature_stack* stack, int place, bool defender, int magic_dampener)
{
	m_creature_stack = stack;
	m_original_place = place;
	m_belongs_to_defender = defender;
	m_has_retaliated = false;
	m_has_moved = false;
	m_number = stack->get_number();
	m_permanent_deaths = 0;
	m_shots = stack->get_shots();
	m_spell_points = stack->get_spell_points();
	m_magic_resistance = stack->get_magic_resistance(magic_dampener, k_spell_none);
}

void t_abstract_combat_creature::add_immunity(t_artifact_spell_immunity const& immunity)
{
	t_immunity_map::iterator other;

	other = m_spell_immunities.find(immunity.spell);
	if (other != m_spell_immunities.end())
		return;
	m_spell_immunities[immunity.spell] = immunity;
}

bool t_abstract_combat_creature::belongs_to(bool defender) const
{
	return belongs_to_defender() == defender;
}

bool t_abstract_combat_creature::controlled_by(bool defender) const
{
	return get_controller() == defender;
}

bool t_abstract_combat_creature::can_cast(t_spell spell) const
{
	return knows_spell(spell) && m_spell_points >= get_spell_cost(spell);
}

t_town_type t_abstract_combat_creature::get_alignment() const
{
	return m_creature_stack->get_alignment();
}

static t_artifact const k_no_artifact;

// Summoned creatures have no artifacts.
t_artifact const& t_abstract_combat_creature::get_artifact(t_artifact_slot slot) const
{
	if (is_summoned())
		return k_no_artifact;
	return m_creature_stack->get_artifact(slot);
}

int t_abstract_combat_creature::get_backpack_count() const
{
	if (is_summoned())
		return 0;
	return m_creature_stack->get_backpack_count();
}

t_hero const* t_abstract_combat_creature::get_const_hero() const
{
	return m_creature_stack->get_hero();
}

bool t_abstract_combat_creature::get_controller() const
{
	return m_belongs_to_defender;
}

t_artifact const& t_abstract_combat_creature::get_backpack_slot(int index) const
{
	return m_creature_stack->get_backpack_slot(index);
}

int t_abstract_combat_creature::get_combat_movement() const
{
	return m_creature_stack->get_combat_movement();
}

t_creature_stack* t_abstract_combat_creature::get_creature_stack() const
{
	return m_creature_stack;
}

t_creature_type t_abstract_combat_creature::get_creature_type() const
{
	return m_creature_stack->get_creature_type();
}

int t_abstract_combat_creature::get_damage_low() const
{
	return m_creature_stack->get_damage_low();
}

int t_abstract_combat_creature::get_damage_high() const
{
	return m_creature_stack->get_damage_high();
}

float t_abstract_combat_creature::get_defense_basic(bool ranged) const
{
	return m_creature_stack->get_defense_basic(ranged);
}

float t_abstract_combat_creature::get_defense_bonus(bool ranged) const
{
	return m_creature_stack->get_defense_bonus(ranged);
}

float t_abstract_combat_creature::get_defense_reduction(bool ranged) const
{
	return m_creature_stack->get_defense_reduction(ranged);
}

int t_abstract_combat_creature::get_experience_value(int count) const
{
	if (count < 0)
		count = m_number;
	return m_creature_stack->get_experience_value(count);
}

int t_abstract_combat_creature::get_hit_points() const
{
	return m_creature_stack->get_hit_points();
}

int t_abstract_combat_creature::get_leadership_morale_bonus() const
{
	return m_creature_stack->get_leadership_morale_bonus();
}

int t_abstract_combat_creature::get_leadership_luck_bonus() const
{
	return m_creature_stack->get_leadership_luck_bonus();
}

int t_abstract_combat_creature::get_luck() const
{
	return m_creature_stack->get_luck();
}

int t_abstract_combat_creature::get_magic_resistance(t_spell spell) const
{
	int chance = 100 - m_magic_resistance; // in percent: that a spell works, or the part of its damage that gets through

	if (has_ability(k_ability_spell_vulnerability))
		return 0;
	if (is_active(k_spell_magic_resistance))
		chance -= chance >> 1;
	if (spell != k_spell_none)
	{
		switch (get_spell_alignment(spell))
		{
		case k_town_life:
			if (has_ability(k_ability_life_protection))
				chance -= chance >> 1;
			break;
		case k_town_order:
			if (is_active(k_spell_protection_from_order))
				chance -= chance >> 1;
			break;
		case k_town_death:
			if (has_ability(k_ability_death_protection))
				chance -= chance >> 1;
			break;
		case k_town_chaos:
			if (has_ability(k_ability_chaos_protection))
				chance -= chance >> 1;
			break;
		case k_town_nature:
			if (is_active(k_spell_protection_from_nature))
				chance -= chance >> 1;
			break;
		}
	}
	if (chance <= 0)
		return 100;
	return 100 - chance;
}

std::string t_abstract_combat_creature::get_name(bool with_article, int count) const
{
	if (count < 0)
		count = m_number;
	return m_creature_stack->get_name(with_article, count);
}

int t_abstract_combat_creature::get_number() const
{
	return m_number;
}

int t_abstract_combat_creature::get_maximum_spell_points() const
{
	return m_creature_stack->get_maximum_spell_points();
}

float t_abstract_combat_creature::get_offense(bool ranged) const
{
	return m_creature_stack->get_offense(ranged);
}

int t_abstract_combat_creature::get_original_number() const
{
	return m_creature_stack->get_number();
}

t_skill_mastery t_abstract_combat_creature::get_skill(t_skill_type skill) const
{
	return m_creature_stack->get_skill(skill);
}

// The flag is not handed on: a hero that is marked as dead looks dead.
t_cached_ptr<t_bitmap_layer> t_abstract_combat_creature::get_portrait(int size, bool as_living) const
{
	return m_creature_stack->get_portrait(size, false);
}

int t_abstract_combat_creature::get_speed() const
{
	return m_creature_stack->get_speed();
}

int t_abstract_combat_creature::get_spell_points() const
{
	return m_spell_points;
}

int t_abstract_combat_creature::get_shots() const
{
	return m_shots;
}

int t_abstract_combat_creature::get_spell_cost(t_spell spell) const
{
	return m_creature_stack->get_spell_cost(spell);
}

int t_abstract_combat_creature::get_spell_power(t_spell spell, int number) const
{
	return get_spell_power(spell, get_grail_data(), number);
}

int t_abstract_combat_creature::get_spell_power(t_spell spell, t_abstract_grail_data_source const& grail_data, int number) const
{
	return m_creature_stack->get_spell_power(spell, grail_data, m_number); // not the number that the caller gave
}

bool t_abstract_combat_creature::has_ability(t_creature_ability ability) const
{
	return m_creature_stack->has_ability(ability);
}

// Sets the name of the artifact that gives the immunity, if a string is given.
bool t_abstract_combat_creature::has_artifact_immunity(t_spell spell, std::string* artifact_name) const
{
	t_immunity_map::const_iterator immunity;

	immunity = m_spell_immunities.find(spell);
	if (immunity == m_spell_immunities.end())
		immunity = m_influence_immunities.find(spell);
	if (immunity == m_influence_immunities.end())
		return false;
	if (artifact_name != NULL)
		*artifact_name = immunity->second.artifact_name;
	return true;
}

bool t_abstract_combat_creature::is_friendly(t_abstract_target const& target) const
{
	if (&target == this)
		return true;
	if (is_active(k_spell_berserk) || target.is_active(k_spell_berserk))
		return false;
	return target.controlled_by(get_controller()) && target.belongs_to(get_controller());
}

bool t_abstract_combat_creature::is_hostile(t_abstract_target const& target) const
{
	if (&target == this)
		return false;
	return !target.controlled_by(get_controller()) && !target.belongs_to(get_controller());
}

bool t_abstract_combat_creature::knows_spell(t_spell spell) const
{
	return m_creature_stack->knows_spell(spell);
}

int t_abstract_combat_creature::modify_spell_damage(t_abstract_combat_creature const* caster, int damage, t_spell spell) const
{
	int resistance;

	if (caster != NULL && caster->has_ability(k_ability_ignore_magic_resistance))
		resistance = 0;
	else if (caster != NULL && caster->has_ability(k_ability_ignore_wards))
		resistance = get_magic_resistance(k_spell_none);
	else
		resistance = get_magic_resistance(spell);
	if (resistance >= 100)
		return 0;
	damage = (damage * (100 - resistance) + 99) / 100;
	if (is_active(k_spell_evil_hour))
		damage += damage >> 2;
	return damage;
}

// Adds what the creature lost to the army of its side in `losses`.
void t_abstract_combat_creature::record_losses(t_creature_array* losses) const
{
	if (is_summoned())
		return;

	int count = get_original_number() - get_number();

	if (count <= 0)
		return;

	t_counted_ptr<t_creature_stack> stack = get_creature_stack();
	t_creature_array&               army = losses[m_belongs_to_defender];

	if (get_hero() != NULL)
		army.add(stack, t_creature_array::k_any_slot);
	else
		army.add(get_creature_type(), count);
}

t_artifact t_abstract_combat_creature::remove_backpack(int index)
{
	return m_creature_stack->remove_backpack(index);
}

void t_abstract_combat_creature::update_original_army(t_creature_array** armies)
{
	if (m_original_place >= 0)
		do_update_original_army(armies);
}

// A stack of which nobody is left gives its artifacts away. A dead hero keeps them.
void t_abstract_combat_creature::redistribute_artifacts(t_creature_array** armies, t_artifact_list& artifacts)
{
	if (is_summoned() || m_number > 0 || get_hero() != NULL)
		return;

	t_creature_array* army = armies[m_belongs_to_defender];

	m_creature_stack->redistribute_artifacts(*army, artifacts);
}

void t_abstract_combat_creature::do_update_original_army(t_creature_array** armies)
{
	t_creature_array& army = *armies[m_belongs_to_defender];
	int               number = army[m_original_place].get_number();
	t_hero*           hero = army[m_original_place].get_hero();

	if (hero != NULL)
	{
		hero->set_wounds(get_wounds());
		hero->set_spell_points(get_spell_points());
		assert(m_creature_stack->get_number() == 1);
	}
	if (m_number >= number)
		return;
	if (hero != NULL)
	{
		hero->set_dead(true);
		hero->set_wounds(hero->get_hit_points());
	}
	else
	{
		int losses = number - m_number;

		army.remove(losses, m_original_place);
	}
}

static bool read_immunity_map(std::streambuf& stream, t_abstract_combat_creature::t_immunity_map& map)
{
	int                       count = get<unsigned short>(stream);
	t_artifact_spell_immunity immunity;
	t_spell                   spell;

	map.clear();
	while (count-- != 0)
	{
		spell = t_spell(get<short>(stream));
		immunity.spell = t_spell(get<short>(stream));
		if (!read_string16(stream, immunity.artifact_name))
			return false;
		map.insert(std::make_pair(spell, immunity));
	}
	return true;
}

static bool write_immunity_map(std::streambuf& stream, t_abstract_combat_creature::t_immunity_map const& map)
{
	t_abstract_combat_creature::t_immunity_map::const_iterator immunity = map.begin();
	t_abstract_combat_creature::t_immunity_map::const_iterator end = map.end();

	put<unsigned short>(stream, map.size());
	for (; immunity != end; ++immunity)
	{
		put<short>(stream, immunity->first);
		put<short>(stream, immunity->second.spell);
		if (!write_string16(stream, immunity->second.artifact_name))
			return false;
	}
	return true;
}

bool t_abstract_combat_creature::read(std::streambuf& stream)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_version)
		return false;
	m_belongs_to_defender = get<unsigned char>(stream) != 0;
	m_has_moved = get<unsigned char>(stream) != 0;
	m_has_retaliated = get<unsigned char>(stream) != 0;
	m_magic_resistance = get<short>(stream);
	m_number = get<unsigned long>(stream);
	m_original_place = get<signed char>(stream);
	m_permanent_deaths = get<unsigned long>(stream);
	m_shots = get<unsigned short>(stream);
	if (!read_immunity_map(stream, m_spell_immunities))
		return false;
	m_spell_points = get<unsigned long>(stream);
	::read(stream, m_spell_effects, sizeof(m_spell_effects));
	if (version < 1)
		m_wounds = 0;
	else
		m_wounds = get<unsigned long>(stream);
	return read_immunity_map(stream, m_influence_immunities);
}

// Retail bug: the immunities of the creature itself are written twice, also where `read` expects
// those of the artifacts of others. After loading, these are gone until check_influences collects
// them again.
bool t_abstract_combat_creature::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, k_version);
	put<unsigned char>(stream, m_belongs_to_defender);
	put<unsigned char>(stream, m_has_moved);
	put<unsigned char>(stream, m_has_retaliated);
	put<short>(stream, m_magic_resistance);
	put<unsigned long>(stream, m_number);
	put<signed char>(stream, m_original_place);
	put<unsigned long>(stream, m_permanent_deaths);
	put<unsigned short>(stream, m_shots);
	if (!write_immunity_map(stream, m_spell_immunities))
		return false;
	put<unsigned long>(stream, m_spell_points);
	::write(stream, m_spell_effects, sizeof(m_spell_effects));
	put<unsigned long>(stream, m_wounds);
	return write_immunity_map(stream, m_spell_immunities);
}
