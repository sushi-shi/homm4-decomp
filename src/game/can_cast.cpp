#include "precompiled.h"

#include "can_cast.h"

#include "battlefield.h"
#include "combat_creature.h"
#include "creature_stack.h"
#include "enum_operators.h"
#include "external_string.h"
#include "format_string.h"
#include "keyword_replacer.h"
#include "replace_keywords.h"
#include "spell_properties.h"
#include "town_properties.h"

DATA_AT(0x00aa60c8)
static t_external_string const k_text_spell_protects("spell_protects.spell_name");
DATA_AT(0x00aa60b0)
static t_external_string const k_text_is_immune_to_magic("immune_to_magic.is.spells");
DATA_AT(0x00aa6098)
static t_external_string const k_text_are_immune_to_magic("immune_to_magic.are.spells");
DATA_AT(0x00aa6080)
static t_external_string const k_text_is_immune_to_fire("immune_to_fire.is.spells");
DATA_AT(0x00aa6068)
static t_external_string const k_text_are_immune_to_fire("immune_to_fire.are.spells");
DATA_AT(0x00aa6050)
static t_external_string const k_text_is_immune_to_cold("immune_to_cold.is.spells");
DATA_AT(0x00aa6038)
static t_external_string const k_text_are_immune_to_cold("immune_to_cold.are.spells");
DATA_AT(0x00aa6020)
static t_external_string const k_text_is_immune_to_harmful("immune_to_harm.is.spells");
DATA_AT(0x00aa6008)
static t_external_string const k_text_are_immune_to_harmful("immune_to_harm.are.spells");
DATA_AT(0x00aa5ff0)
static t_external_string const k_text_is_immune_to_spell("immune_to_spell.is.spells");
DATA_AT(0x00aa5fd8)
static t_external_string const k_text_are_immune_to_spell("immune_to_spell.are.spells");
DATA_AT(0x00aa5fc0)
static t_external_string const k_text_not_mechanical("not_mechanical.spells");
DATA_AT(0x00aa5fa8)
static t_external_string const k_text_not_undead("not_undead.spells");
DATA_AT(0x00aa5f90)
static t_external_string const k_text_not_elemental("not_elemental.spells");
DATA_AT(0x00aa5f78)
static t_external_string const k_text_no_effect("no_effect.spells");
DATA_AT(0x00aa5f60)
static t_external_string const k_text_not_illusion("not_illusion.misc");
// Dead in retail (never used): the next three texts.
DATA_AT(0x00aa5f48)
static t_external_string const k_text_protected("protected.spells");
DATA_AT(0x00aa5f30)
static t_external_string const k_text_is_immune_to_type("immune_to_type.is.spells");
DATA_AT(0x00aa5f18)
static t_external_string const k_text_are_immune_to_type("immune_to_type.are.spells");
DATA_AT(0x00aa5f00)
static t_external_string const k_text_artifact_protection("artifact_protection.misc");
DATA_AT(0x00aa5ee8)
static t_external_string const k_text_is_peaceful("peaceful.is.spells");
DATA_AT(0x00aa5ed0)
static t_external_string const k_text_are_peaceful("peaceful.are.spells");

inline void set_help(std::string* help, std::string const& text)
{
	if (help != NULL)
		*help = text;
}

VA(0x005b57e0, 0x200)
inline void set_help(std::string* help, t_abstract_combat_creature const& creature, std::string const& singular,
                     std::string const& plural)
{
	if (help != NULL)
	{
		if (creature.get_number() == 1)
			*help = singular;
		else
			*help = plural;
	}
}

VA(0x005b0bc0, 0x206)
bool check_song_of_peace(t_combat_creature const& caster, t_spell spell, std::string* help)
{
	if (!caster.is_active(k_spell_song_of_peace))
		return true;
	if (!is_curse(spell) && !is_damage(spell))
		return true;
	set_help(help, caster, k_text_is_peaceful, k_text_are_peaceful);
	if (help != NULL)
		*help = replace_spell_keywords(*help, caster, spell, NULL);
	return false;
}

DATA_AT(0x00aa5eb8)
static t_external_string const k_text_blessing("blessing.spells");
DATA_AT(0x00aa5ea0)
static t_external_string const k_text_curse("curse.spells");
DATA_AT(0x00aa5e88)
static t_external_string const k_text_cannot_sacrifice_hypnotized("cannot_sacrifice_hypnotized.spells");
DATA_AT(0x00aa5e70)
static t_external_string const k_text_has_no_blessings("no_blessings.has.spells");
DATA_AT(0x00aa5e58)
static t_external_string const k_text_have_no_blessings("no_blessings.have.spells");
DATA_AT(0x00aa5e40)
static t_external_string const k_text_has_no_curses("no_curses.has.spells");
DATA_AT(0x00aa5e28)
static t_external_string const k_text_have_no_curses("no_curses.have.spells");
DATA_AT(0x00aa5e10)
static t_external_string const k_text_has_no_spells("no_spells.has.spells");
DATA_AT(0x00aa5df8)
static t_external_string const k_text_have_no_spells("no_spells.have.spells");
DATA_AT(0x00aa5de0)
static t_external_string const k_text_permanently_dead("permanently_dead.spells");
DATA_AT(0x00aa5dc8)
static t_external_string const k_text_not_dead_are("not_dead.are.spells");
DATA_AT(0x00aa5db0)
static t_external_string const k_text_is_not_dead("not_dead.is.spells");
DATA_AT(0x00aa5d98)
static t_external_string const k_text_no_room("no_room.spells");
DATA_AT(0x00aa5d80)
static t_external_string const k_text_too_strong("too_strong.spells");
DATA_AT(0x00aa5d68)
static t_external_string const k_text_create_illusion("create_illusion.spells");
DATA_AT(0x00aa5d50)
static t_external_string const k_text_cant_affect_heroes("cant_affect_heroes.misc");

VA(0x005b1ed0, 0x296)
bool check_illusion(t_abstract_combat_creature const& caster, t_spell spell, t_abstract_combat_creature const& target,
                    std::string* help)
{
	int power = caster.get_spell_power(spell);
	int hit_points = target.get_hit_points();
	int count = (power + hit_points - 1) / hit_points;

	if (target.get_hero() != NULL)
	{
		set_help(help, k_text_cant_affect_heroes);
		return false;
	}
	if (power < hit_points / 2)
	{
		set_help(help, k_text_too_strong);
		return false;
	}
	if (help != NULL)
	{
		if (target.get_hero() == NULL)
			*help = format_string("%i ", count) + target.get_name(false, count);
		else
			*help = target.get_name(false); // Dead in retail (never reached)
		*help = replace_keywords(k_text_create_illusion, "%creatures", *help);
	}
	return true;
}

DATA_AT(0x00aa5d38)
static t_external_string const k_text_evil_only("evil_only.spells");
DATA_AT(0x00aa5d20)
static t_external_string const k_text_drink("drink.spells");
DATA_AT(0x00aa5d08)
static t_external_string const k_text_exists("exists.spells");
DATA_AT(0x00aa5cf0)
static t_external_string const k_text_already_has_ability("already_has_ability.misc");
DATA_AT(0x00aa5cd8)
static t_external_string const k_text_already_have_ability("already_have_ability.misc");

VA(0x005b26c0, 0xba)
bool check_steal_enchantment(t_combat_creature const& caster, t_spell spell)
{
	if (!is_blessing(spell) || is_physical(spell))
		return false;

	t_battlefield&                   battlefield = caster.get_battlefield();
	t_combat_creature_list::iterator creature = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();

	for (; creature != end; creature++)
	{
		if ((*creature)->get_number() == 0)
			continue;
		if ((*creature)->get_controller() != caster.get_controller())
			continue;
		if (can_affect(spell, **creature))
			return true;
	}
	return false;
}

DATA_AT(0x00aa5cc0)
static t_external_string const k_text_cannot_steal_has("cannot_steal.has.spells");
DATA_AT(0x00aa5ca8)
static t_external_string const k_text_cannot_steal_have("cannot_steal.have.spells");
DATA_AT(0x00aa5c90)
static t_external_string const k_text_only_summoned("only_summoned.spells");
DATA_AT(0x00aa5c78)
static t_external_string const k_text_are_not_wounded("not_wounded.are.spells");
DATA_AT(0x00aa5c60)
static t_external_string const k_text_is_not_wounded("not_wounded.is.spells");
DATA_AT(0x00aa5c48)
static t_external_string const k_text_banish_too_weak("banish_too_weak.misc");
DATA_AT(0x00aa5c30)
static t_external_string const k_text_not_summoned("not_summoned.misc");
DATA_AT(0x00aa5c18)
static t_external_string const k_text_not_spellcaster("not_spellcaster.misc");
DATA_AT(0x00aa5c00)
static t_external_string const k_text_flyers_only("flyers_only.spells");
DATA_AT(0x00aa5be8)
static t_external_string const k_text_has_no_spell_points("no_spell_points.has.spells");
DATA_AT(0x00aa5bd0)
static t_external_string const k_text_have_no_spell_points("no_spell_points.have.spells");

VA(0x005b3b40, 0x157)
inline void protective_spell(std::string* help, t_spell spell, std::string const& text)
{
	if (help != NULL)
	{
		*help = text;
		*help = replace_keywords(*help, "%Protective_spell", get_spell_name(spell));
	}
}

VA(0x005b37d0, 0x361)
static bool check_immunity(t_spell spell, t_abstract_combat_creature const& target, std::string* help)
{
	if (target.has_ability(k_ability_spell_vulnerability))
		return true;
	if (target.has_ability(k_ability_magic_immunity))
	{
		set_help(help, target, k_text_is_immune_to_magic, k_text_are_immune_to_magic);
		return false;
	}
	if (target.is_active(k_spell_sanctuary))
	{
		protective_spell(help, k_spell_sanctuary, k_text_spell_protects);
		return false;
	}
	if (target.is_active(k_spell_anti_magic))
	{
		protective_spell(help, k_spell_anti_magic, k_text_spell_protects);
		return false;
	}
	if (is_fire(spell))
	{
		if (target.is_active(k_spell_fire_resistance))
		{
			protective_spell(help, k_spell_fire_resistance, k_text_spell_protects);
			return false;
		}
		if (target.has_ability(k_ability_fire_resistance))
		{
			set_help(help, target, k_text_is_immune_to_fire, k_text_are_immune_to_fire);
			return false;
		}
	}
	if (is_cold(spell))
	{
		if (target.is_active(k_spell_cold_resistance))
		{
			protective_spell(help, k_spell_cold_resistance, k_text_spell_protects);
			return false;
		}
		if (target.has_ability(k_ability_cold_resistance))
		{
			set_help(help, target, k_text_is_immune_to_cold, k_text_are_immune_to_cold);
			return false;
		}
	}
	if (is_fear(spell) && target.has_ability(k_ability_berserk))
	{
		set_help(help, target, k_text_is_immune_to_spell, k_text_are_immune_to_spell);
		return false;
	}
	return true;
}

VA(0x005b3ca0, 0x2d4)
static bool check_creature_type(t_spell spell, t_abstract_combat_creature const* caster,
                                t_abstract_combat_creature const& target, std::string* help)
{
	if (target.has_ability(k_ability_spell_vulnerability))
		return true;
	if (caster != NULL && is_mind(spell) && caster->has_ability(k_ability_negate_mind_immunity))
		return true;
	if (!affects_mechanical(spell) && target.has_ability(k_ability_mechanical))
	{
		if (target.is_active(k_spell_illusionary_ally) || target.is_active(k_spell_clone))
			set_help(help, k_text_not_illusion);
		else
			set_help(help, k_text_not_mechanical);
		return false;
	}
	if (!affects_undead(spell) && target.has_ability(k_ability_undead))
	{
		set_help(help, k_text_not_undead);
		return false;
	}
	if (!affects_elementals(spell) && target.has_ability(k_ability_elemental))
	{
		set_help(help, k_text_not_elemental);
		return false;
	}
	return true;
}

VA(0x005b6240, 0x162)
static bool check_protection(t_spell spell, t_abstract_combat_creature const* caster,
                             t_abstract_combat_creature const& target, std::string* help)
{
	t_town_type alignment = get_spell_alignment(spell); // Dead in retail (never read)

	if (target.has_ability(k_ability_spell_vulnerability))
		return true;
	if (target.has_artifact_immunity(spell, help))
	{
		if (help != NULL)
			*help = replace_keywords(k_text_artifact_protection, "%an_artifact", *help);
		return false;
	}
	return true;
}

VA(0x005b3f80, 0x361)
static bool check_ownership(t_abstract_combat_creature const& caster, t_spell spell,
                            t_abstract_combat_creature const& target, std::string* help)
{
	if (!affects_enemies(spell) && caster.is_hostile(target))
	{
		set_help(help, k_text_blessing);
		return false;
	}
	if (!affects_friends(spell) && caster.is_friendly(target))
	{
		set_help(help, k_text_curse);
		return false;
	}
	if (!caster.is_friendly(target) && caster.is_active(k_spell_song_of_peace)
	    && (is_curse(spell) || is_damage(spell) || is_summoning(spell)))
	{
		set_help(help, caster, k_text_is_peaceful, k_text_are_peaceful);
		return false;
	}
	if (spell == k_spell_sacrifice)
	{
		if (target.belongs_to_defender() != caster.belongs_to_defender())
		{
			set_help(help, k_text_cannot_sacrifice_hypnotized);
			return false;
		}
	}
	else if (spell == k_spell_martyr)
	{
		if (target.get_controller() != caster.get_controller())
		{
			set_help(help, k_text_blessing);
			return false;
		}
	}
	return true;
}

inline bool check_cancellation(t_abstract_combat_creature const& target, std::string* help)
{
	for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (target.is_active(spell) && !is_physical(spell) && target.can_remove(spell)
		    && spell_is(spell, k_spell_property_blessing | k_spell_property_summoning))
			return true;
	}
	set_help(help, target, k_text_has_no_blessings, k_text_have_no_blessings);
	return false;
}

inline bool check_exorcism(t_abstract_combat_creature const& target, std::string* help)
{
	for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (target.is_active(spell) && !is_physical(spell) && target.can_remove(spell) && is_curse(spell))
			return true;
	}
	set_help(help, target, k_text_has_no_curses, k_text_have_no_curses);
	return false;
}

inline bool check_dispel(t_abstract_combat_creature const& target, std::string* help)
{
	for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (target.is_active(spell) && !is_physical(spell) && target.can_remove(spell))
			return true;
	}
	set_help(help, target, k_text_has_no_spells, k_text_have_no_spells);
	return false;
}

VA(0x005b42f0, 0x24b)
inline bool check_bodies(t_abstract_combat_creature const& target, std::string* help)
{
	if (target.get_salvageable_bodies() == 0)
	{
		if (target.get_permanent_deaths() > 0)
			set_help(help, k_text_permanently_dead);
		else
			set_help(help, target, k_text_is_not_dead, k_text_not_dead_are);
		return false;
	}
	return true;
}

// Retail bug: the answers for a creature without a wound are the wrong way round, a
// curse forbids the spell.
inline bool check_divine_intervention(t_abstract_combat_creature const& target)
{
	if (target.get_number() == 0)
		return target.get_hero() != NULL;
	if (target.get_wounds() == 0)
	{
		for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
		{
			if (target.is_active(spell) && is_curse(spell))
				return false;
		}
	}
	return true;
}

VA(0x005b4540, 0x280)
inline bool check_resurrection(t_battlefield& battlefield, t_combat_creature const& target, std::string* help)
{
	if (!check_bodies(target, help))
		return false;
	if (target.get_number() > 0)
		return true;
	if (!battlefield.can_place(target, target.get_cell_position()))
	{
		set_help(help, k_text_no_room);
		return false;
	}
	return true;
}

VA(0x005b47c0, 0x23b)
static bool check_steal_enchantment(t_combat_creature const& caster, t_combat_creature const& target, std::string* help)
{
	t_spell_list const&          spells = target.get_active_spells();
	t_spell_list::const_iterator spell = spells.begin();
	t_spell_list::const_iterator end = spells.end();

	for (; spell != end; spell++)
	{
		assert(target.is_active(*spell));
		if (!target.can_remove(*spell))
			continue;
		if (check_steal_enchantment(caster, *spell))
			return true;
	}
	set_help(help, target, k_text_cannot_steal_has, k_text_cannot_steal_have);
	return false;
}

static bool check_holy_water(t_abstract_combat_creature const* caster, t_abstract_combat_creature const& target,
                             std::string* help)
{
	if (caster == NULL)
		return true;
	if (caster->is_hostile(target))
	{
		if (target.get_alignment() != k_town_death && !target.has_ability(k_ability_undead))
		{
			set_help(help, k_text_evil_only);
			return false;
		}
		return true;
	}
	if (caster != &target)
	{
		set_help(help, k_text_drink);
		return false;
	}
	if (caster->is_active(k_spell_bless) && caster->is_active(k_spell_protection_from_death))
	{
		set_help(help, k_text_exists);
		return false;
	}
	return true;
}

static bool check_drain_life(t_abstract_combat_creature const* caster, t_abstract_combat_creature const& target)
{
	t_town_type alignment = target.get_alignment();

	if (alignment != k_town_life && alignment != k_town_nature)
		return false;
	if (caster == &target)
		return false;
	return true;
}

VA(0x005b4a00, 0xd7d)
static bool check_spell(t_abstract_combat_creature const* caster, t_spell spell, t_abstract_combat_creature const& target,
                        std::string* help)
{
	switch (spell)
	{
	case k_spell_animate_dead:
	case k_spell_death_call:
	case k_spell_raise_ghost:
	case k_spell_raise_skeletons:
	case k_spell_raise_vampires:
		if (target.is_active(k_spell_sacred_ground) && !target.has_ability(k_ability_spell_vulnerability))
		{
			protective_spell(help, k_spell_sacred_ground, k_text_spell_protects);
			return false;
		}
		if (target.get_hero() != NULL)
		{
			set_help(help, k_text_cant_affect_heroes);
			return false;
		}
		return check_bodies(target, help);
	case k_spell_armageddon:
		// Its text says "all targets", but the caster is spared.
		if (&target == caster)
			return false;
		return true;
	case k_spell_banish:
		if (!target.is_summoned())
		{
			set_help(help, k_text_only_summoned);
			return false;
		}
		if (caster != NULL)
		{
			if (target.get_hit_points()
			    > target.modify_spell_damage(caster, caster->get_spell_power(spell), spell))
			{
				set_help(help, k_text_banish_too_weak);
				return false;
			}
		}
		break;
	case k_spell_bless:
	case k_spell_curse:
	case k_spell_mass_bless:
	case k_spell_mass_curse:
		if (target.get_creature_stack()->get_damage_low() == target.get_creature_stack()->get_damage_high())
		{
			set_help(help, k_text_no_effect);
			return false;
		}
		break;
	case k_spell_bind_flyer:
		if (!target.has_ability(k_ability_flying))
		{
			set_help(help, k_text_flyers_only);
			return false;
		}
		break;
	case k_spell_bind_wound:
		if (target.get_wounds() == 0)
		{
			set_help(help, target, k_text_is_not_wounded, k_text_are_not_wounded);
			return false;
		}
		break;
	case k_spell_blind:
	case k_spell_stone_gaze:
		if (target.has_ability(k_ability_blind) && !target.has_ability(k_ability_spell_vulnerability))
		{
			set_help(help, target, k_text_is_immune_to_spell, k_text_are_immune_to_spell);
			return false;
		}
		break;
	case k_spell_cancellation:
	case k_spell_mass_cancellation:
		return check_cancellation(target, help);
	case k_spell_dispel:
	case k_spell_mass_dispel:
		return check_dispel(target, help);
	case k_spell_displacement:
		if (target.is_active(k_spell_binding))
		{
			protective_spell(help, k_spell_binding, k_text_spell_protects);
			return false;
		}
		break;
	case k_spell_divine_intervention:
		return check_divine_intervention(target);
	case k_spell_divine_retribution:
	case k_spell_holy_word:
		if (target.get_hero() != NULL)
		{
			set_help(help, k_text_cant_affect_heroes);
			return false;
		}
		if (target.get_alignment() != k_town_death && !target.has_ability(k_ability_undead))
		{
			set_help(help, k_text_evil_only);
			return false;
		}
		break;
	case k_spell_evil_hour:
	case k_spell_prayer:
		return target.get_alignment() == k_town_life;
	case k_spell_exorcism:
	case k_spell_mass_exorcism:
		return check_exorcism(target, help);
	case k_spell_fear:
		if (target.has_ability(k_ability_panic) || target.has_ability(k_ability_no_retaliation))
		{
			set_help(help, target, k_text_already_has_ability, k_text_already_have_ability);
			return false;
		}
		break;
	case k_spell_flight:
		if (target.has_ability(k_ability_flying))
		{
			set_help(help, target, k_text_already_has_ability, k_text_already_have_ability);
			return false;
		}
		break;
	case k_spell_forgetfulness:
	case k_spell_greater_forgetfulness:
	case k_spell_mass_precision:
	case k_spell_precision:
		if (!target.has_ability(k_ability_ranged))
		{
			set_help(help, k_text_no_effect);
			return false;
		}
		break;
	case k_spell_frozen:
	{
		t_creature_type type = target.get_creature_type();

		if (type == k_creature_fire_elemental || type == k_creature_phoenix)
			return false;
		break;
	}
	case k_spell_heal:
	case k_spell_mass_healing:
		if (target.get_wounds() == 0 && !target.is_active(k_spell_poison) && !target.is_active(k_spell_stun)
		    && !target.is_active(k_spell_plague))
		{
			set_help(help, target, k_text_is_not_wounded, k_text_are_not_wounded);
			return false;
		}
		break;
	case k_spell_holy_water:
		return check_holy_water(caster, target, help);
	case k_spell_clone:
	case k_spell_illusionary_ally:
		if (caster == NULL)
			return true;
		return check_illusion(*caster, spell, target, help);
	case k_spell_life_drain:
		return check_drain_life(caster, target);
	case k_spell_morale:
		if (target.is_active(k_spell_spiritual_fervor))
		{
			set_help(help, k_text_exists);
			return false;
		}
		return true;
	case k_spell_mana_flare:
		return target.get_maximum_spell_points() > 0;
	case k_spell_mana_leech:
	case k_spell_power_drain:
	case k_spell_spell_shackle:
		if (target.get_maximum_spell_points() == 0)
		{
			set_help(help, k_text_not_spellcaster);
			return false;
		}
		if (target.get_spell_points() == 0)
		{
			set_help(help, target, k_text_has_no_spell_points, k_text_have_no_spell_points);
			return false;
		}
		return true;
	case k_spell_plague:
		return target.get_alignment() != k_town_death;
	case k_spell_protection_from_chaos:
		if (target.has_ability(k_ability_chaos_protection))
		{
			set_help(help, target, k_text_already_has_ability, k_text_already_have_ability);
			return false;
		}
		break;
	case k_spell_protection_from_death:
		if (target.has_ability(k_ability_death_protection))
		{
			set_help(help, target, k_text_already_has_ability, k_text_already_have_ability);
			return false;
		}
		break;
	case k_spell_protection_from_life:
		if (target.has_ability(k_ability_life_protection))
		{
			set_help(help, target, k_text_already_has_ability, k_text_already_have_ability);
			return false;
		}
		break;
	case k_spell_sacrifice:
		if (target.get_hero() != NULL)
		{
			set_help(help, k_text_cant_affect_heroes);
			return false;
		}
		if (target.is_summoned())
		{
			set_help(help, k_text_not_summoned);
			return false;
		}
		return true;
	case k_spell_vampiric_touch:
		if (target.has_ability(k_ability_vampire))
		{
			set_help(help, target, k_text_already_has_ability, k_text_already_have_ability);
			return false;
		}
		return true;
	}
	return true;
}

VA(0x005b59e0, 0x321)
static bool check_resistance(t_abstract_combat_creature const* caster, t_spell spell,
                             t_abstract_combat_creature const& target, std::string* help)
{
	if (caster != NULL && !caster->is_hostile(target))
		return true;
	if (target.has_ability(k_ability_spell_vulnerability))
		return true;
	if (caster != NULL && caster->has_ability(k_ability_ignore_magic_resistance)
	    && !target.has_ability(k_ability_magic_immunity))
		return true;
	if (can_resist(spell) || is_damage(spell)
	    || (can_resist_if_enemy(spell) && caster != NULL
	        && caster->controlled_by(false) != target.controlled_by(false)))
	{
		if (target.get_magic_resistance(spell) >= 100)
		{
			set_help(help, target, k_text_is_immune_to_harmful, k_text_are_immune_to_harmful);
			return false;
		}
	}
	return true;
}

// Retail bug: the power of the old spell is looked up under the number of the new one, not of its
// effect. Immortality has the effect of the Guardian Angel and finds 0 there, so it can be cast on
// a creature that has a stronger Guardian Angel, which it replaces.
VA(0x005b5d10, 0x1e1)
static bool check_existing(t_abstract_combat_creature const* caster, t_spell spell,
                           t_abstract_combat_creature const& target, std::string* help)
{
	if (spell >= k_spell_count)
		return true;

	t_spell effect = translate_spell(spell);

	if (effect == k_spell_hypnotize || effect == k_spell_short_hypnotism)
		return true;
	if (target.is_active(effect))
	{
		if (effect == k_spell_acid && target.get_number() == 0)
			return true;
		if (caster != NULL && caster->get_spell_power(effect) > target.get_effect_power(spell))
			return true;
		set_help(help, k_text_exists);
		return false;
	}
	return true;
}

static bool can_affect_target(t_abstract_combat_creature const* caster, t_spell spell,
                              t_abstract_combat_creature const& target, std::string* help)
{
	bool result = check_immunity(spell, target, help);

	result = result && check_creature_type(spell, caster, target, help);
	result = result && check_protection(spell, caster, target, help);
	result = result && check_spell(caster, spell, target, help);
	result = result && check_resistance(caster, spell, target, help);
	result = result && check_existing(caster, spell, target, help);
	if (caster != NULL)
		result = result && check_ownership(*caster, spell, target, help);
	return result;
}

static bool check_specific_spell(t_battlefield& battlefield, t_combat_creature const* caster, t_spell spell,
                                 t_combat_creature const& target, std::string* help)
{
	switch (spell)
	{
	case k_spell_divine_intervention:
		if (target.get_number() == 0)
			return check_resurrection(battlefield, target, help);
		break;
	case k_spell_rebirth:
	case k_spell_resurrection:
	case k_spell_sacrifice_client:
		return check_resurrection(battlefield, target, help);
	case k_spell_steal_all_enchantments:
	case k_spell_steal_enchantment:
		if (caster != NULL)
			return check_steal_enchantment(*caster, target, help);
		break;
	}
	return true;
}

VA(0x005b3330, 0x499)
static bool can_affect(t_combat_creature const* caster, t_spell spell, t_combat_creature const& target, std::string* help)
{
	t_battlefield& battlefield = target.get_battlefield();

	if (target.get_number() == 0 && !targets_bodies(spell))
	{
		set_help(help, "");
		return false;
	}
	if ((spell == k_spell_dispel || spell == k_spell_cancellation)
	    && (target.is_active(k_spell_animate_dead) || target.is_active(k_spell_death_call)
	        || target.is_active(k_spell_illusionary_ally) || target.is_active(k_spell_clone)))
		return true;

	bool result = can_affect_target(caster, spell, target, help);

	result = result && check_specific_spell(battlefield, caster, spell, target, help);
	return result;
}

VA(0x005b5f00, 0x33f)
bool can_affect_target(t_abstract_combat_creature const& caster, t_spell spell, t_abstract_combat_creature const& target)
{
	return can_affect_target(&caster, spell, target, NULL);
}

VA(0x005b63b0, 0x17)
bool can_affect(t_spell spell, t_combat_creature const& target)
{
	return can_affect(NULL, spell, target, NULL);
}

VA(0x005b63d0, 0x1a)
bool can_affect(t_combat_creature const& caster, t_spell spell, t_combat_creature const& target)
{
	return can_affect(&caster, spell, target, NULL);
}

DATA_AT(0x00aa5bb8)
static t_external_string const k_text_is_cowardly("cowardly.is.spells");
DATA_AT(0x00aa5ba0)
static t_external_string const k_text_are_cowardly("cowardly.are.spells");

VA(0x005b6610, 0x538)
std::string replace_spell_keywords(std::string const& text, t_combat_creature const& caster, t_spell spell,
                                   t_combat_creature const* target)
{
	t_keyword_replacer replacer;
	std::string        caster_name = caster.get_name(true);
	t_town_type        alignment = get_spell_alignment(spell);

	replacer.add_keyword("%the_caster", caster_name);
	replacer.add_keyword("%the_casters", caster_name);
	replacer.add_keyword("%spell_name", get_spell_name(spell));
	if (target != NULL)
	{
		std::string target_name;

		target_name = target->get_name(true);
		replacer.add_keyword("%the_creatures", target_name);
		replacer.add_keyword("%the_creature", target_name);
		replacer.add_keyword("%creatures", target->get_name(false));
	}
	replacer.add_keyword("%magic_type", get_alignment_name(alignment));
	return replacer(text);
}

DATA_AT(0x00aa5b88)
extern t_external_string const k_text_cannot_see("cannot_see.spells");

static bool can_see(t_combat_creature const& caster, t_spell spell, t_combat_creature const& target, std::string* help)
{
	if (!is_line_of_sight(spell))
		return true;

	t_battlefield& battlefield = caster.get_battlefield();

	if (!battlefield.can_see(caster, target))
	{
		set_help(help, k_text_cannot_see);
		return false;
	}
	return true;
}

VA(0x005b6c60, 0x19a)
bool check_line_of_sight(t_combat_creature const& caster, t_spell spell, t_combat_creature const& target, std::string* help)
{
	if (can_see(caster, spell, target, help))
		return true;
	if (help != NULL)
		*help = replace_spell_keywords(*help, caster, spell, &target);
	return false;
}

DATA_AT(0x00aa5b70)
extern t_external_string const k_text_cannot_see_cell("cannot_see_cell.spells");

VA(0x005b6f10, 0x23b)
bool check_line_of_sight(t_combat_creature const& caster, t_spell spell, t_map_point_2d const& target, std::string* help)
{
	t_battlefield& battlefield = caster.get_battlefield();

	if (battlefield.can_see_cell(caster, target))
		return true;
	set_help(help, k_text_cannot_see_cell);
	if (help != NULL)
		*help = replace_spell_keywords(*help, caster, spell, NULL);
	return false;
}

DATA_AT(0x00aa5b58)
extern t_external_string const k_text_no_enemies("no_enemies.spells");
DATA_AT(0x00aa5b40)
extern t_external_string const k_text_cast_spell("cast_spell.spells");

VA(0x005b7370, 0x1d9)
bool contains_enemies(t_combat_creature const& caster, t_spell spell, t_combat_creature_list const& creatures,
                      std::string* help)
{
	t_combat_creature_list::const_iterator creature = creatures.begin();
	t_combat_creature_list::const_iterator end = creatures.end();
	bool                                   result = false;

	set_help(help, k_text_no_enemies);
	for (; creature != end; creature++)
	{
		if (!caster.is_friendly(**creature))
		{
			result = true;
			set_help(help, k_text_cast_spell);
			break;
		}
	}
	if (help != NULL)
		*help = replace_spell_keywords(*help, caster, spell, NULL);
	return result;
}

DATA_AT(0x00aa5b28)
static t_external_string const k_text_cast_on("cast_on.spells");

static bool check_target_ownership(t_combat_creature const& caster, t_spell spell, t_combat_creature const& target,
                                   std::string* help)
{
	if (!is_curse(spell) && !is_damage(spell) && !is_summoning(spell) && caster.is_hostile(target))
	{
		set_help(help, k_text_blessing);
		return false;
	}
	if (!is_blessing(spell) && !is_summoning(spell) && caster.is_friendly(target))
	{
		set_help(help, k_text_curse);
		return false;
	}
	if (!caster.is_friendly(target) && caster.check_cowardice(target))
	{
		set_help(help, caster, k_text_is_cowardly, k_text_are_cowardly);
		return false;
	}
	return true;
}

VA(0x005b7660, 0x2eb)
bool can_cast(t_combat_creature const& caster, t_spell spell, t_combat_creature const& target, std::string* help)
{
	if (help != NULL)
		*help = k_text_cast_on;

	bool result = can_affect(&caster, spell, target, help);

	result = result && check_target_ownership(caster, spell, target, help);
	result = result && can_see(caster, spell, target, help);
	if (help != NULL)
		*help = replace_spell_keywords(*help, caster, spell, &target);
	return result;
}
