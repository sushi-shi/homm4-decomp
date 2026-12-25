// The artifacts, how good they are and where a hero wears them.
//
// Evidence: the values and the names of the constants follow the tables of keywords
// in artifact_keyword.cpp.
#ifndef ARTIFACT_TYPE_H
#define ARTIFACT_TYPE_H

enum t_artifact_level
{
	k_artifact_item,
	k_artifact_treasure,
	k_artifact_minor,
	k_artifact_major,
	k_artifact_fragment,
	k_artifact_relic,
	k_artifact_divine,
	k_artifact_level_count
};

// The slots of a hero, then the kinds of slots that only the tables of artifacts name.
enum t_artifact_slot
{
	k_artifact_slot_none = -1,
	k_artifact_slot_bow,
	k_artifact_slot_feet,
	k_artifact_slot_head,
	k_artifact_slot_left_ring,
	k_artifact_slot_misc_1,
	k_artifact_slot_misc_2,
	k_artifact_slot_misc_3,
	k_artifact_slot_misc_4,
	k_artifact_slot_neck,
	k_artifact_slot_right_ring,
	k_artifact_slot_left_hand,
	k_artifact_slot_shoulders,
	k_artifact_slot_torso,
	k_artifact_slot_right_hand,
	k_artifact_slot_hero_count, // the slots of a hero end here
	k_artifact_slot_invalid = k_artifact_slot_hero_count,
	k_artifact_slot_both_hands,
	k_artifact_slot_backpack,
	k_artifact_slot_potion,
	k_artifact_slot_miscellaneous,
	k_artifact_slot_ring,
	k_artifact_slot_keyword_count
};

enum t_artifact_type
{
	k_artifact_none = -1,
	k_artifact_adamantine_armor,
	k_artifact_adamantine_shield,
	k_artifact_amulet_of_fear,
	k_artifact_amulet_of_the_undertaker,
	k_artifact_ankh_of_life,
	k_artifact_apprentices_handbook,
	k_artifact_archmages_spellbook, // the game shows it as Archmage's Codex
	k_artifact_armor_of_chaos,
	k_artifact_armor_of_darkness, // the game shows it as Armor of Death
	k_artifact_armor_of_light, // the game shows it as Armor of Life
	k_artifact_armor_of_order,
	k_artifact_arms_of_legion,
	k_artifact_arrow_of_slaying,
	k_artifact_arrow_of_stunning,
	k_artifact_axe,
	k_artifact_axe_of_legends,
	k_artifact_badge_of_courage,
	k_artifact_bag_of_gold,
	k_artifact_binding,
	k_artifact_binding_liquid,
	k_artifact_blank_shield,
	k_artifact_barbarian_throwing_club,
	k_artifact_book_of_enchantment,
	k_artifact_boots_of_levitation,
	k_artifact_boots_of_speed, // the game shows it as Boots of Travel
	k_artifact_bow_of_the_white_stag, // the game shows it as Horned Bow
	k_artifact_brazier_of_sulfur,
	k_artifact_breastplate_of_regeneration,
	k_artifact_brimstone_breastplate,
	k_artifact_caduceus, // the game shows it as Saint Ranan's Staff
	k_artifact_cap_of_knowledge,
	k_artifact_cape_of_protection,
	k_artifact_cart_of_lumber,
	k_artifact_cart_of_ore,
	k_artifact_centaurs_spear,
	k_artifact_chain,
	k_artifact_chainmail,
	k_artifact_chapter_four,
	k_artifact_chapter_one,
	k_artifact_chapter_three,
	k_artifact_chapter_two,
	k_artifact_circlet_of_wisdom,
	k_artifact_cloak_of_confusion, // the game shows it as Cloak of Distraction
	k_artifact_cloud_of_despair,
	k_artifact_compass, // the game shows it as Sextant
	k_artifact_cowl_of_resistance,
	k_artifact_crest_of_valor,
	k_artifact_crossbow,
	k_artifact_crown,
	k_artifact_crown_of_dragon_teeth,
	k_artifact_crown_of_the_mind, // the game shows it as Crown of Enchantment
	k_artifact_crystal_of_light, // the game shows it as Viewing Crystal
	k_artifact_crystal_of_memory,
	k_artifact_cube_of_crystals, // the game shows it as Crystal Figurine
	k_artifact_dark_ruby,
	k_artifact_davids_sling,
	k_artifact_demon_slayer, // the game shows it as Angel's Blade
	k_artifact_demonary,
	k_artifact_dragon_scale_armor,
	k_artifact_dragon_scale_shield,
	k_artifact_druids_chain,
	k_artifact_dwarven_hammer,
	k_artifact_dwarven_shield,
	k_artifact_ebony_key,
	k_artifact_elven_chainmail,
	k_artifact_emerald_longbow,
	k_artifact_equestrians_gloves,
	k_artifact_fire_snake,
	k_artifact_fireproof_boots,
	k_artifact_fizbin_of_misfortune,
	k_artifact_flaming_arrow,
	k_artifact_flaming_sword,
	k_artifact_flask_of_mercury,
	k_artifact_four_leaf_clover,
	k_artifact_gamblers_deck,
	k_artifact_giant_slayer,
	k_artifact_gias_gems, // the game shows it as Gem Casket
	k_artifact_golden_plate_mail,
	k_artifact_greater_ring_of_vulnerability, // the game shows it as Ring of Greater Negation
	k_artifact_greatsword,
	k_artifact_gryphonhearts_plate_mail,
	k_artifact_guildmasters_compendium,
	k_artifact_halberd_of_speed, // the game shows it as Halberd of the Swiftwatch
	k_artifact_hawkins_bow_of_speed, // the game shows it as Bow of the Elf King
	k_artifact_head_of_legion,
	k_artifact_helm_of_command,
	k_artifact_helm_of_power,
	k_artifact_helm_of_vision, // the game shows it as Helm of Seeing
	k_artifact_hideous_mask,
	k_artifact_holy_crown,
	k_artifact_holy_water,
	k_artifact_horseshoe,
	k_artifact_infant_dragon_wings,
	k_artifact_ivory_key,
	k_artifact_journeymans_notebook,
	k_artifact_kreegan_fire, // the game shows it as Demon Fire
	k_artifact_leather_armor,
	k_artifact_left_elephant_tusk,
	k_artifact_left_onyx,
	k_artifact_legs_of_legion,
	k_artifact_leprechauns_ring,
	k_artifact_lesser_ring_of_vulnerability, // the game shows it as Ring of Lesser Negation
	k_artifact_lions_shield_of_courage,
	k_artifact_logbook_of_the_master_sailor,
	k_artifact_longbow,
	k_artifact_longsword,
	k_artifact_mages_robe,
	k_artifact_mages_staff,
	k_artifact_magic_amplifier,
	k_artifact_mahogany_key,
	k_artifact_mantle_of_spell_turning,
	k_artifact_marantheas_mug,
	k_artifact_masters_journal, // the game shows it as Master's Spellbook
	k_artifact_medal_of_honor,
	k_artifact_mind_shield,
	k_artifact_minotaurs_battleax, // the game shows it as Bull Rune Battleaxe
	k_artifact_mirror_of_spell_turning, // the game shows it as Mirror of Revenge
	k_artifact_monks_mace, // the game shows it as Crusader's Mace
	k_artifact_mullichs_helm_of_leadership,
	k_artifact_necklace_of_charm,
	k_artifact_neeners_invulnerable_cloak,
	k_artifact_ogs_sandals, // the game shows it as Surefooted Boots
	k_artifact_orb_of_summoning,
	k_artifact_breeze_the_falcon,
	k_artifact_parchment,
	k_artifact_nomad_blackbow,
	k_artifact_plate_mail,
	k_artifact_poison_arrow,
	k_artifact_poison_ring, // the game shows it as Ring of the Cobra's Eye
	k_artifact_potion_of_cold,
	k_artifact_potion_of_endurance,
	k_artifact_potion_of_fire_resistance,
	k_artifact_potion_of_healing,
	k_artifact_potion_of_health, // the game shows it as Potion of Toughness
	k_artifact_potion_of_luck,
	k_artifact_potion_of_mana,
	k_artifact_potion_of_mirth,
	k_artifact_potion_of_precognition, // the game shows it as Potion of Immortality
	k_artifact_potion_of_quickness,
	k_artifact_potion_of_resistance,
	k_artifact_potion_of_restoration,
	k_artifact_potion_of_speed,
	k_artifact_potion_of_strength,
	k_artifact_purse_of_gold,
	k_artifact_purse_of_pennypinching,
	k_artifact_rams_horn,
	k_artifact_deadwood_staff,
	k_artifact_rhino_horn,
	k_artifact_right_elephant_tusk,
	k_artifact_right_onyx,
	k_artifact_ring_of_elementals,
	k_artifact_ring_of_health,
	k_artifact_ring_of_permanency,
	k_artifact_ring_of_protection,
	k_artifact_ring_of_regeneration,
	k_artifact_ring_of_speed,
	k_artifact_ring_of_strength,
	k_artifact_rising_sun,
	k_artifact_robe_of_the_guardian,
	k_artifact_rod_of_chaos,
	k_artifact_ruby,
	k_artifact_sack_of_gold,
	k_artifact_sandalwood_key,
	k_artifact_sandwalker_sandals,
	k_artifact_sapphire,
	k_artifact_scale_mail_of_strength,
	k_artifact_scroll,
	k_artifact_seamans_hat,
	k_artifact_setting,
	k_artifact_shackles_of_war,
	k_artifact_shield,
	k_artifact_shield_of_chaos,
	k_artifact_shield_of_darkness, // the game shows it as Death Shield
	k_artifact_shield_of_light, // the game shows it as Life Shield
	k_artifact_shield_of_order,
	k_artifact_shield_of_resistance,
	k_artifact_snipers_crossbow,
	k_artifact_snowshoes,
	k_artifact_soul_stealer,
	k_artifact_spiders_silk_arrow,
	k_artifact_staads_scarab_of_summoning, // the game shows it as Scarab of Summoning
	k_artifact_staff_of_death,
	k_artifact_staff_of_enchantment, // the game shows it as Staff of Wizardy
	k_artifact_staff_of_power,
	k_artifact_staff_of_summoning,
	k_artifact_staff_of_the_witch_king, // the game shows it as Mayhem Staff
	k_artifact_statesmans_medal,
	k_artifact_statue_of_legion,
	k_artifact_steadfast_shield,
	k_artifact_supreme_crown_of_the_magi,
	k_artifact_surefooted_boots, // the game shows it as Boots of the Explorer
	k_artifact_swamp_boots, // the game shows it as Boots of the Crocodile
	k_artifact_sword_of_swiftness,
	k_artifact_sword_of_the_gods,
	k_artifact_tavins_sling, // the game shows it as War Sling
	k_artifact_telescope,
	k_artifact_throwing_spear,
	k_artifact_thunder_hammer,
	k_artifact_tome_of_chaos,
	k_artifact_tome_of_death,
	k_artifact_tome_of_life,
	k_artifact_tome_of_nature,
	k_artifact_tome_of_order,
	k_artifact_torso_of_legion,
	k_artifact_tynans_dagger_of_despair,
	k_artifact_unnatural_armor,
	k_artifact_unnatural_shield,
	k_artifact_valders_bow_of_sloth, // the game shows it as Valder's Crossbow of Sloth
	k_artifact_vampiric_amulet,
	k_artifact_vial_of_acid,
	k_artifact_vial_of_blinding_smoke,
	k_artifact_vial_of_choking_gas,
	k_artifact_vial_of_poison,
	k_artifact_vial_of_sulfur,
	k_artifact_victory_banner,
	k_artifact_wand_of_animate_dead,
	k_artifact_wand_of_bless,
	k_artifact_wand_of_curse,
	k_artifact_wand_of_fire,
	k_artifact_wand_of_fireball,
	k_artifact_wand_of_haste,
	k_artifact_wand_of_healing,
	k_artifact_wand_of_ice,
	k_artifact_wand_of_illusion,
	k_artifact_wand_of_weakness,
	k_artifact_warding_robe, // the game shows it as Cloak of Warding
	k_artifact_warlords_ring,
	k_artifact_winged_sandals,
	k_artifact_wizards_ring,
	k_artifact_true_gryphonheart_blade,
	k_artifact_false_gryphonheart_blade,
	k_artifact_grail,
	k_artifact_cloak_of_darkness,
	k_artifact_ring_of_light,
	k_artifact_tiger_armor,
	k_artifact_tiger_helm,
	k_artifact_frost_hammer,
	k_artifact_harmonic_chainmail,
	k_artifact_necklace_of_muses,
	k_artifact_aiffes_mandolin,
	k_artifact_necklace_of_balance,
	k_artifact_flame_of_chaos,
	k_artifact_ice_scales,
	k_artifact_archmages_hat,
	k_artifact_staff_of_disruption,
	k_artifact_wayfaring_boots,
	k_artifact_ring_of_flares,
	k_artifact_angelfeather_cloak,
	k_artifact_type_count
};

#endif
