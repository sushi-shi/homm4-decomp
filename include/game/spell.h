// The spells, in the order in which maps and saved games number them.
//
// The first k_spell_count are the ones that a spell book, a shrine or a creature can have. Then
// come effects that other spells leave behind, and the potions.
//
// Evidence: the table of keywords at 0x00994ac0 has a name for each number. Sets of spells
// and the table of combat spell factories have 188 places. The names of the constants are
// ours, after the keywords.
#ifndef SPELL_H
#define SPELL_H

enum t_spell
{
	k_spell_none = -1,
	k_spell_acid,
	k_spell_aging,
	k_spell_animate_dead,
	k_spell_anti_magic,
	k_spell_armageddon,
	k_spell_banish,
	k_spell_berserk,
	k_spell_bind_flyer,
	k_spell_bind_wound,
	k_spell_binding,
	k_spell_bless,
	k_spell_blind,
	k_spell_bloodfrenzy,
	k_spell_bloodlust,
	k_spell_burning_hands, // the game shows it as Sparks
	k_spell_cancellation,
	k_spell_celestial_armor, // the game shows it as Heavenly Shield
	k_spell_chain_lightning,
	k_spell_clone, // the game shows it as Phantom Image
	k_spell_cloud_of_confusion,
	k_spell_cold_resistance,
	k_spell_confusion,
	k_spell_cowardice,
	k_spell_curse,
	k_spell_death_call,
	k_spell_despair,
	k_spell_disintegrate,
	k_spell_dispel,
	k_spell_displacement,
	k_spell_divine_aura, // the game shows it as Celestial Armor
	k_spell_divine_intervention,
	k_spell_divine_protection, // the game shows it as Defender
	k_spell_divine_retribution, // the game shows it as Holy Shout
	k_spell_dragon_strength,
	k_spell_evil_hour, // the game shows it as Unholy Song
	k_spell_exorcism,
	k_spell_fear,
	k_spell_fear_effect,
	k_spell_fire_aura_effect,
	k_spell_fire_bolt,
	k_spell_fire_resistance,
	k_spell_fire_ring,
	k_spell_fire_shield,
	k_spell_fireball,
	k_spell_firebreathing, // the game shows it as Fire Aura
	k_spell_first_strike,
	k_spell_flight,
	k_spell_forgetfulness,
	k_spell_fortune,
	k_spell_freeze, // the game shows it as Freezing Attack
	k_spell_choking_gas,
	k_spell_giant_strength,
	k_spell_greater_forgetfulness, // the game shows it as Mass Forgetfulness
	k_spell_guardian_angel,
	k_spell_hand_of_death,
	k_spell_haste,
	k_spell_heal,
	k_spell_health_boost, // the game shows it as Health
	k_spell_holy_armor, // the game shows it as Spiritual Armor
	k_spell_holy_retribution, // the game shows it as Retribution
	k_spell_holy_water,
	k_spell_holy_word,
	k_spell_hypnotize,
	k_spell_ice_bolt,
	k_spell_illusionary_ally, // the game shows it as Create Illusion
	k_spell_implosion,
	k_spell_inferno,
	k_spell_kreegan_fire, // the game shows it as Demon Fire
	k_spell_life_drain,
	k_spell_lightning,
	k_spell_luck,
	k_spell_magic_arrow,
	k_spell_magic_fist,
	k_spell_magic_leech,
	k_spell_magic_mirror,
	k_spell_magic_resistance,
	k_spell_mana,
	k_spell_mana_flare,
	k_spell_mana_leech,
	k_spell_martyr,
	k_spell_mass_bless,
	k_spell_mass_cancellation,
	k_spell_mass_curse,
	k_spell_mass_dispel,
	k_spell_mass_exorcism,
	k_spell_mass_first_strike,
	k_spell_mass_fortune,
	k_spell_mass_haste, // the game shows it as Mass Speed
	k_spell_mass_healing,
	k_spell_mass_misfortune,
	k_spell_mass_precision,
	k_spell_mass_protection_from_chaos, // the game shows it as Mass Chaos Ward
	k_spell_mass_protection_from_death, // the game shows it as Mass Death Ward
	k_spell_mass_protection_from_nature, // the game shows it as Mass Nature Ward
	k_spell_mass_protection_from_order, // the game shows it as Mass Order Ward
	k_spell_mass_slayer,
	k_spell_mass_slow,
	k_spell_mass_snake_strike,
	k_spell_mass_sorrow,
	k_spell_mass_spiritual_fervor, // the game shows it as Mass Fervor
	k_spell_mass_weakness,
	k_spell_mire,
	k_spell_misfortune,
	k_spell_morale,
	k_spell_nature_haste, // the game shows it as Speed
	k_spell_order_slow, // the game shows it as Slow
	k_spell_pain_mirror,
	k_spell_panic,
	k_spell_pathfinding,
	k_spell_blur,
	k_spell_plague,
	k_spell_poison,
	k_spell_poison_attack,
	k_spell_power_drain,
	k_spell_prayer,
	k_spell_precision,
	k_spell_immortality,
	k_spell_protection_from_chaos, // the game shows it as Chaos Ward
	k_spell_protection_from_death, // the game shows it as Death Ward
	k_spell_protection_from_life, // the game shows it as Life Ward
	k_spell_protection_from_nature, // the game shows it as Nature Ward
	k_spell_protection_from_order, // the game shows it as Order Ward
	k_spell_quickness,
	k_spell_quicksand,
	k_spell_raise_ghost,
	k_spell_raise_skeletons,
	k_spell_raise_vampires,
	k_spell_mass_blur,
	k_spell_ray_of_suffering, // the game shows it as Disrupting Ray
	k_spell_rebirth,
	k_spell_reflexes,
	k_spell_regeneration,
	k_spell_endurance,
	k_spell_resurrection,
	k_spell_rock_growth,
	k_spell_sacred_ground, // the game shows it as Necromancy Ward
	k_spell_sacrifice,
	k_spell_sanctuary,
	k_spell_short_hypnotism, // the game shows it as Charm
	k_spell_simple_healing, // the game shows it as Heal
	k_spell_slayer,
	k_spell_slow, // the game shows it as Fatigue
	k_spell_smoke,
	k_spell_snake_strike,
	k_spell_song_of_peace,
	k_spell_sorrow,
	k_spell_speed, // the game shows it as Speed Potion
	k_spell_spell_shackle,
	k_spell_spiritual_fervor, // the game shows it as Mirth
	k_spell_steal_all_enchantments,
	k_spell_steal_enchantment,
	k_spell_stoneskin,
	k_spell_stone_gaze,
	k_spell_strength,
	k_spell_stun,
	k_spell_summon_elf,
	k_spell_summon_tiger,
	k_spell_summon_air_elemental,
	k_spell_summon_boat, // the game shows it as Summon Ship
	k_spell_summon_cerberus,
	k_spell_summon_demon, // the game shows it as Summon Ice Demon, like k_spell_summon_ice_demon
	k_spell_summon_venom_spawn,
	k_spell_summon_devils,
	k_spell_summon_earth_elemental,
	k_spell_summon_faerie_dragon,
	k_spell_summon_fire_elemental,
	k_spell_summon_griffin,
	k_spell_summon_ice_demon,
	k_spell_summon_imps,
	k_spell_summon_leprechaun,
	k_spell_summon_mantis,
	k_spell_summon_phoenix,
	k_spell_summon_satyr,
	k_spell_summon_sprite,
	k_spell_summon_stinkbug, // the game shows it as Wasp Swarm
	k_spell_summon_unicorn,
	k_spell_summon_water_elemental,
	k_spell_summon_wolf,
	k_spell_teleport,
	k_spell_terrain_walk,
	k_spell_terror,
	k_spell_town_gate,
	k_spell_vampiric_touch,
	k_spell_visions,
	k_spell_water_walk,
	k_spell_weakness,
	k_spell_frozen,
	k_spell_summon_waspwort,
	k_spell_count,

	k_spell_berserk_effect = k_spell_count,
	k_spell_block,
	k_spell_devour,
	k_spell_robe_of_the_guardian,
	k_spell_hypnotize_effect,
	k_spell_martyr_client,
	k_spell_sacrifice_client, // the game shows it as Sacrifice
	k_spell_vampirism,
	k_spell_acid_potion,
	k_spell_binding_potion,
	k_spell_cold_potion,
	k_spell_despair_potion,
	k_spell_endurance_potion,
	k_spell_fire_potion,
	k_spell_fire_resistance_potion,
	k_spell_gas_potion,
	k_spell_healing_potion,
	k_spell_health_potion,
	k_spell_holy_water_potion,
	k_spell_luck_potion,
	k_spell_mana_potion,
	k_spell_mirth_potion,
	k_spell_poison_potion,
	k_spell_precognition_potion,
	k_spell_quickness_potion,
	k_spell_resistance_potion,
	k_spell_restoration_potion,
	k_spell_smoke_potion,
	k_spell_speed_potion,
	k_spell_strength_potion,
	k_spell_effect_count
};

#endif
