#include "precompiled.h"

// Chosen for the match, not proven: the class is named here, in front of the header that uses it.
class t_qualified_adv_object_type;

#include "adv_artifact.h"

#include <assert.h>

#include "adv_object_model.h"
#include "adventure_ai.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "adventure_sounds.h"
#include "ai_value.h"
#include "army.h"
#include "artifact_properties.h"
#include "basic_dialog.h"
#include "bitmap_layer.h"
#include "creature_array.h"
#include "default_artifacts.h"
#include "elements_of.h"
#include "format_string.h"
#include "map_renderer.h"
#include "minimum_maximum.h"
#include "mouse_event.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "progress_handler.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"
#include "string_pair.h"

namespace
{
	DATA_AT(0x00972270)
	float const k_minimum_value = 250.0f;

	// The model of each artifact.
	DATA_AT(0x00972278)
	t_char_ptr_pair const k_amulet_names[] = {
		{k_artifact_amulet_of_fear, "amulet of fear"},
		{k_artifact_amulet_of_the_undertaker, "amulet of the undertaker"},
		{k_artifact_ankh_of_life, "anhk of life"},
		{k_artifact_fizbin_of_misfortune, "collar of misfortune"},
		{k_artifact_druids_chain, "Druids chain"},
		{k_artifact_medal_of_honor, "medal of honor"},
		{k_artifact_mirror_of_spell_turning, "mirror revenge"},
		{k_artifact_necklace_of_charm, "neckless of charm"},
		{k_artifact_staads_scarab_of_summoning, "scarab summoning"},
		{k_artifact_statesmans_medal, "statesmans medal"},
	};

	DATA_AT(0x009722c8)
	t_char_ptr_pair const k_armor_names[] = {
		{k_artifact_adamantine_armor, "adamantine armor"},
		{k_artifact_armor_of_chaos, "armor of chaos"},
		{k_artifact_armor_of_darkness, "armor of death"},
		{k_artifact_armor_of_light, "armor of light"},
		{k_artifact_armor_of_order, "armor of order"},
		{k_artifact_breastplate_of_regeneration, "breastplate of regeneration"},
		{k_artifact_brimstone_breastplate, "brimstone breastplate"},
		{k_artifact_chainmail, "chain mail"},
		{k_artifact_dragon_scale_armor, "dragonscale armor"},
		{k_artifact_elven_chainmail, "elven chainmail"},
		{k_artifact_golden_plate_mail, "golden platemail"},
		{k_artifact_gryphonhearts_plate_mail, "gryphonhearts platemail"},
		{k_artifact_leather_armor, "leather"},
		{k_artifact_plate_mail, "plate mail"},
		{k_artifact_scale_mail_of_strength, "scalemail of strength"},
		{k_artifact_unnatural_armor, "unnatural armor"},
	};

	DATA_AT(0x00972348)
	t_char_ptr_pair const k_boot_names[] = {
		{k_artifact_boots_of_levitation, "boots of levitation"},
		{k_artifact_surefooted_boots, "boots of the explorer"},
		{k_artifact_boots_of_speed, "boots of travel"},
		{k_artifact_swamp_boots, "crocodile"},
		{k_artifact_fireproof_boots, "FireProofBoots"},
		{k_artifact_sandwalker_sandals, "Sandwalker Sandals"},
		{k_artifact_snowshoes, "Snow Shoes"},
		{k_artifact_ogs_sandals, "Surefooted_boots"},
		{k_artifact_winged_sandals, "Winged Sandals"},
	};

	DATA_AT(0x00972390)
	t_char_ptr_pair const k_bow_names[] = {
		{k_artifact_hawkins_bow_of_speed, "bow of the elf king"},
		{k_artifact_crossbow, "crossbow"},
		{k_artifact_davids_sling, "davids sling"},
		{k_artifact_longbow, "longbow"},
		{k_artifact_snipers_crossbow, "sniper's crossbow"},
		{k_artifact_valders_bow_of_sloth, "valders bow of sloth"},
		{k_artifact_tavins_sling, "war sling"},
		{k_artifact_emerald_longbow, "emerald_longbow"},
	};

	DATA_AT(0x009723d0)
	t_char_ptr_pair const k_cloak_names[] = {
		{k_artifact_cape_of_protection, "cape of protection"},
		{k_artifact_cloak_of_confusion, "cloak of distraction"},
		{k_artifact_cowl_of_resistance, "cowl of resistance"},
		{k_artifact_mages_robe, "mages robes"},
		{k_artifact_mantle_of_spell_turning, "mantle of spell turning"},
		{k_artifact_neeners_invulnerable_cloak, "neeners"},
		{k_artifact_robe_of_the_guardian, "robe of the guardian"},
		{k_artifact_warding_robe, "warding robe"},
	};

	DATA_AT(0x00972410)
	t_char_ptr_pair const k_helm_names[] = {
		{k_artifact_cap_of_knowledge, "cap of knowledge"},
		{k_artifact_circlet_of_wisdom, "circlet of wisdom"},
		{k_artifact_crown_of_the_mind, "crown of the mind"},
		{k_artifact_helm_of_command, "helm of command"},
		{k_artifact_helm_of_power, "helm of power"},
		{k_artifact_helm_of_vision, "helm of vision"},
		{k_artifact_seamans_hat, "helm_seamans hat"},
		{k_artifact_supreme_crown_of_the_magi, "helm_supreme crown of the magi"},
		{k_artifact_hideous_mask, "hideous mask"},
		{k_artifact_mullichs_helm_of_leadership, "leadership"},
		{k_artifact_magic_amplifier, "magic amplifier"},
		{k_artifact_mind_shield, "mind shield"},
	};

	DATA_AT(0x00972470)
	t_char_ptr_pair const k_item_names[] = {
		{k_artifact_equestrians_gloves, "Equestrian gloves"},
		{k_artifact_telescope, "telescope"},
	};

	DATA_AT(0x00972480)
	t_char_ptr_pair const k_miscellaneous_names[] = {
		{k_artifact_arms_of_legion, "arms of legion"},
		{k_artifact_arrow_of_slaying, "arrow of slaying"},
		{k_artifact_arrow_of_stunning, "arrow of stunning"},
		{k_artifact_badge_of_courage, "badge of courage"},
		{k_artifact_bag_of_gold, "bag of gold"},
		{k_artifact_brazier_of_sulfur, "brazier of sulfur"},
		{k_artifact_breeze_the_falcon, "breeze_falcon"},
		{k_artifact_cart_of_lumber, "cart of lumber"},
		{k_artifact_cart_of_ore, "cart of ore"},
		{k_artifact_crest_of_valor, "crest of valor"},
		{k_artifact_crystal_of_memory, "crystal of memory"},
		{k_artifact_cube_of_crystals, "crystal_figurine"},
		{k_artifact_flaming_arrow, "flaming arrow"},
		{k_artifact_flask_of_mercury, "flask of mercury"},
		{k_artifact_four_leaf_clover, "four leaf clover"},
		{k_artifact_gamblers_deck, "gamblers deck"},
		{k_artifact_gias_gems, "gem casket"},
		{k_artifact_head_of_legion, "head of legion"},
		{k_artifact_horseshoe, "horseshoe"},
		{k_artifact_legs_of_legion, "legs of legion"},
		{k_artifact_marantheas_mug, "marantheas mug of mirth"},
		{k_artifact_poison_arrow, "poison arrow"},
		{k_artifact_purse_of_gold, "purse of gold"},
		{k_artifact_purse_of_pennypinching, "purse of PennyPinching"},
		{k_artifact_sack_of_gold, "sack of gold"},
		{k_artifact_compass, "sextant"},
		{k_artifact_shackles_of_war, "shackles of war"},
		{k_artifact_spiders_silk_arrow, "spiders silk"},
		{k_artifact_statue_of_legion, "statue of legion"},
		{k_artifact_torso_of_legion, "torso of legion"},
		{k_artifact_victory_banner, "victory banner"},
		{k_artifact_crystal_of_light, "viewing crystal"},
		{k_artifact_grail, "grail"},
	};

	DATA_AT(0x00972588)
	t_char_ptr_pair const k_potion_names[] = {
		{k_artifact_holy_water, "holy water"},
		{k_artifact_potion_of_cold, "potion of cold"},
		{k_artifact_potion_of_endurance, "potion of endurance"},
		{k_artifact_potion_of_fire_resistance, "potion of fire resistance"},
		{k_artifact_potion_of_healing, "potion of healing"},
		{k_artifact_potion_of_health, "potion of health"},
		{k_artifact_potion_of_luck, "potion of luck"},
		{k_artifact_potion_of_mana, "potion of mana"},
		{k_artifact_potion_of_mirth, "potion of mirth"},
		{k_artifact_potion_of_precognition, "potion of precognition"},
		{k_artifact_potion_of_quickness, "potion of quickness"},
		{k_artifact_potion_of_resistance, "potion of resistance"},
		{k_artifact_potion_of_restoration, "potion of restoration"},
		{k_artifact_potion_of_speed, "potion of speed"},
		{k_artifact_potion_of_strength, "potion of strength"},
		{k_artifact_vial_of_acid, "vial of acid"},
		{k_artifact_binding_liquid, "vial of binding liquid"},
		{k_artifact_vial_of_blinding_smoke, "vial of blinding smoke"},
		{k_artifact_vial_of_choking_gas, "vial of choking gas"},
		{k_artifact_cloud_of_despair, "vial of cloud of despair"},
		{k_artifact_kreegan_fire, "vial of kreegan fire"},
		{k_artifact_vial_of_poison, "vial of poison"},
	};

	DATA_AT(0x00972638)
	t_char_ptr_pair const k_ring_names[] = {
		{k_artifact_leprechauns_ring, "leprechauns ring"},
		{k_artifact_lesser_ring_of_vulnerability, "lesser ring of vulnerability"},
		{k_artifact_poison_ring, "poison ring"},
		{k_artifact_ring_of_health, "ring of health"},
		{k_artifact_ring_of_permanency, "ring of permanency"},
		{k_artifact_ring_of_protection, "ring of protection"},
		{k_artifact_ring_of_regeneration, "ring of regeneration"},
		{k_artifact_ring_of_speed, "ring of speed"},
		{k_artifact_ring_of_strength, "ring of strength"},
		{k_artifact_ring_of_elementals, "ring of the elements"},
		{k_artifact_greater_ring_of_vulnerability, "ring_greater_negation"},
		{k_artifact_warlords_ring, "warlords ring"},
		{k_artifact_wizards_ring, "wizards ring"},
	};

	DATA_AT(0x009726a0)
	t_char_ptr_pair const k_shield_names[] = {
		{k_artifact_adamantine_shield, "adamantine shield"},
		{k_artifact_shield_of_darkness, "death shield"},
		{k_artifact_dragon_scale_shield, "dragonScale shield"},
		{k_artifact_dwarven_shield, "dwarven shield"},
		{k_artifact_shield_of_light, "life shield"},
		{k_artifact_lions_shield_of_courage, "lions shield of courage"},
		{k_artifact_shield, "shield"},
		{k_artifact_shield_of_chaos, "shield of chaos"},
		{k_artifact_shield_of_order, "shield of order"},
		{k_artifact_steadfast_shield, "steadfast shield"},
		{k_artifact_unnatural_shield, "unnatural shield"},
	};

	DATA_AT(0x009726f8)
	t_char_ptr_pair const k_staff_names[] = {
		{k_artifact_caduceus, "caduceus"},
		{k_artifact_deadwood_staff, "deadwood_staff"},
		{k_artifact_mages_staff, "mage staff"},
		{k_artifact_staff_of_death, "staff of death"},
		{k_artifact_staff_of_enchantment, "staff of enchantment"},
		{k_artifact_staff_of_power, "staff of power"},
		{k_artifact_staff_of_summoning, "staff of summoning"},
		{k_artifact_staff_of_the_witch_king, "staff of the WitchKing"},
	};

	DATA_AT(0x00a4b0e0)
	static t_char_ptr_pair g_tome_names[] = {
		{k_artifact_apprentices_handbook, "apprentices handbook"},
		{k_artifact_archmages_spellbook, "archmages codex"},
		{k_artifact_demonary, "demonary"},
		{k_artifact_guildmasters_compendium, "guildmasters compendium"},
		{k_artifact_journeymans_notebook, "journeymens notebook"},
		{k_artifact_logbook_of_the_master_sailor, "logbook of the master sailor"},
		{k_artifact_masters_journal, "master's spellbook"},
		{k_artifact_parchment, "parchment"},
		{k_artifact_scroll, "scroll"},
		{k_artifact_tome_of_chaos, "tome of chaos"},
		{k_artifact_tome_of_death, "tome of death"},
		{k_artifact_tome_of_life, "tome of life"},
		{k_artifact_tome_of_nature, "tome of nature"},
		{k_artifact_tome_of_order, "tome of order"},
	};

	DATA_AT(0x00a4b150)
	static t_char_ptr_pair g_wand_names[] = {
		{k_artifact_wand_of_animate_dead, "wand of animatedead"},
		{k_artifact_wand_of_bless, "wand of bless"},
		{k_artifact_wand_of_curse, "wand of curse"},
		{k_artifact_wand_of_fire, "wand of fire"},
		{k_artifact_wand_of_fireball, "wand of fireball"},
		{k_artifact_wand_of_haste, "wand of haste"},
		{k_artifact_wand_of_healing, "wand of healing"},
		{k_artifact_wand_of_ice, "wand of ice"},
		{k_artifact_wand_of_illusion, "wand of illusion"},
		{k_artifact_wand_of_weakness, "wand of weakness"},
	};

	DATA_AT(0x00a4b1a0)
	static t_char_ptr_pair g_weapon_names[] = {
		{k_artifact_axe, "axe"},
		{k_artifact_axe_of_legends, "axe of legends"},
		{k_artifact_barbarian_throwing_club, "barbarian throwing club"},
		{k_artifact_minotaurs_battleax, "bull rune axe"},
		{k_artifact_centaurs_spear, "centaur's spear"},
		{k_artifact_monks_mace, "crusaders mace"},
		{k_artifact_demon_slayer, "demon_slayer"},
		{k_artifact_dwarven_hammer, "dwarven hammer"},
		{k_artifact_flaming_sword, "flaming sword"},
		{k_artifact_giant_slayer, "giant_slayer"},
		{k_artifact_greatsword, "greatsword"},
		{k_artifact_false_gryphonheart_blade, "gryphonhearts_false_blade"},
		{k_artifact_true_gryphonheart_blade, "gryphonhearts_true_blade"},
		{k_artifact_halberd_of_speed, "halberd swiftwatch"},
		{k_artifact_longsword, "longsword"},
		{k_artifact_soul_stealer, "soul stealer"},
		{k_artifact_sword_of_swiftness, "sword of swiftness"},
		{k_artifact_sword_of_the_gods, "sword of the gods"},
		{k_artifact_throwing_spear, "throwing spear"},
		{k_artifact_thunder_hammer, "thunder_hammer"},
		{k_artifact_tynans_dagger_of_despair, "tynans_dagger"},
	};

	DATA_AT(0x00972738)
	t_artifact_type const k_tomes[] = {k_artifact_tome_of_life, k_artifact_tome_of_order, k_artifact_tome_of_death,
	                                   k_artifact_tome_of_chaos, k_artifact_tome_of_nature};

	DATA_AT(0x0097274c)
	t_artifact_type const k_staves[] = {k_artifact_caduceus, k_artifact_staff_of_enchantment, k_artifact_staff_of_death,
	                                    k_artifact_staff_of_the_witch_king, k_artifact_staff_of_summoning};
}

VA(0x0042fed0, 0x171)
static void set_model_names(std::string* names, char const* prefix, t_char_ptr_pair const* pairs, int count)
{
	std::string name;

	while (count--)
	{
		name = prefix;
		name += pairs[count].name;
		names[pairs[count].value] = name;
	}
}

// Retail bug: the Nomad Blackbow, the Horned Bow and the relics of The Gathering Storm are missing,
// though there are models for them. A map allows them only if its author says so. If a random
// artifact becomes one of them then, it has no model and the game crashes when the map starts.
VA(0x0042f930, 0x59d)
static std::string get_artifact_model_name(t_artifact_type type)
{
	DATA_AT(0x00a8df38)
	static std::string names[k_artifact_type_count];
	DATA_AT(0x00a8eec8)
	static bool        initialized = false;

	if (!initialized)
	{
		initialized = true;
		set_model_names(names, "artifacts.amulets.", k_amulet_names, ELEMENTS_OF(k_amulet_names));
		set_model_names(names, "artifacts.armor.", k_armor_names, ELEMENTS_OF(k_armor_names));
		set_model_names(names, "artifacts.boots.", k_boot_names, ELEMENTS_OF(k_boot_names));
		set_model_names(names, "artifacts.bows.", k_bow_names, ELEMENTS_OF(k_bow_names));
		set_model_names(names, "artifacts.cloaks.", k_cloak_names, ELEMENTS_OF(k_cloak_names));
		set_model_names(names, "artifacts.helms.", k_helm_names, ELEMENTS_OF(k_helm_names));
		set_model_names(names, "artifacts.item.", k_item_names, ELEMENTS_OF(k_item_names));
		set_model_names(names, "artifacts.miscellaneous.", k_miscellaneous_names, ELEMENTS_OF(k_miscellaneous_names));
		set_model_names(names, "artifacts.potions.", k_potion_names, ELEMENTS_OF(k_potion_names));
		set_model_names(names, "artifacts.rings.", k_ring_names, ELEMENTS_OF(k_ring_names));
		set_model_names(names, "artifacts.shields.", k_shield_names, ELEMENTS_OF(k_shield_names));
		set_model_names(names, "artifacts.staves.", k_staff_names, ELEMENTS_OF(k_staff_names));
		set_model_names(names, "artifacts.tomes-books-manuals.", g_tome_names, ELEMENTS_OF(g_tome_names));
		set_model_names(names, "artifacts.wands.", g_wand_names, ELEMENTS_OF(g_wand_names));
		set_model_names(names, "artifacts.weapons.", g_weapon_names, ELEMENTS_OF(g_weapon_names));
	}
	return names[type];
}

namespace
{
	DATA_AT(0x00a8df34)
	t_register_with_type<t_adv_artifact> const k_registration(k_adv_object_artifact);

	DATA_AT(0x00a8df30)
	t_register_with_type<t_adv_spell_artifact> const k_scroll_registration(k_adv_object_artifact, k_artifact_scroll);

	DATA_AT(0x00a8df2c)
	t_register_with_type<t_adv_spell_artifact> const k_parchment_registration(k_adv_object_artifact, k_artifact_parchment);
}

VA(0x0042f300, 0x273)
t_adv_artifact::t_adv_artifact(std::string const& model_name, t_qualified_adv_object_type const& type)
	: t_stationary_adventure_object(model_name)
{
	t_artifact_type artifact_type = static_cast<t_artifact_type>(type.major_subtype());

	m_artifact = get_default_artifact(artifact_type);
}

VA(0x0042f6c0, 0x26e)
t_adv_artifact::t_adv_artifact(t_artifact_type type)
	: t_stationary_adventure_object(get_artifact_model_name(type))
{
	t_adv_object_model const& model = get_model(); // Dead in retail (never read)

	m_artifact = get_default_artifact(type);
}

VA(0x00430070, 0x3ba)
void t_adv_artifact::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                      t_adventure_frame* frame)
{
	destroy();
	if (!army->get_owner()->is_computer())
	{
		army->add(m_artifact);

		std::string                   text = m_artifact.get_pickup_text();
		std::string                   name = m_artifact.get_name(false); // Dead in retail (never read): the debug build has it
		t_adventure_map&              map = *get_map();
		t_adventure_map_window*       window = frame->get_map_window();
		t_level_map_point_2d          position = get_position();
		t_screen_point                screen_point = get_screen_point(map, *this, position) - window->get_view_pos();
		t_artifact_type               type = m_artifact.get_icon();
		t_cached_ptr<t_bitmap_layer>  icon = get_icon(type); // Dead in retail (never read)
		t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(frame);

		dialog->add_ok_button();
		dialog->add_artifact(m_artifact, 1, true);
		dialog->set_text(text);
		dialog->set_title(get_name());
		dialog->open(screen_point);

		t_sound_cache music = get_music_playing();

		stop_music();
		get_dialog_sound(k_dialog_sound_treasure)->play(get_sound_volume());
		dialog->run_modal();
		play_music(music);
	}
	else
		ai_give_artifact_to_army(*static_cast<t_creature_array*>(army), m_artifact);
}

VA(0x00430680, 0x3f)
bool t_adv_artifact::preplacement(t_adventure_map& map, int pass)
{
	map.use_artifact(m_artifact.get_icon());
	return false;
}

VA(0x004306c0, 0x20)
std::string t_adv_artifact::get_name() const
{
	return m_artifact.get_name(false);
}

VA(0x004306e0, 0x190)
void t_adv_artifact::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	std::string text;

	text = format_string("%s: %s", m_artifact.get_name(false).c_str(), m_artifact.get_help_text().c_str());
	if (text.empty())
		return;
	show_popup_text(text, event.screen_point);
}

VA(0x004309a0, 0x10)
bool t_adv_artifact::write(std::streambuf& stream) const
{
	return m_artifact.write(stream);
}

VA(0x004309b0, 0x10)
bool t_adv_artifact::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	return m_artifact.read(stream);
}

VA(0x004309c0, 0x30)
float t_adv_artifact::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	return std::_cpp_max(ai_value_of_artifact_simple(army, m_artifact.get_icon()), k_minimum_value);
}

VA(0x004309f0, 0x2de)
t_adv_spell_artifact::t_adv_spell_artifact(std::string const& model_name, t_qualified_adv_object_type const& type)
	: t_adv_artifact(model_name, type)
{
	if (type.major_subtype() == k_artifact_scroll)
		m_artifact = get_scroll_artifact(k_spell_bless);
	else
	{
		assert(type.major_subtype() == k_artifact_parchment);
		m_artifact = get_parchment(k_spell_bless);
	}
}

// Dead in retail (never called).
t_adv_spell_artifact::t_adv_spell_artifact(t_artifact_type type, t_spell spell)
	: t_adv_artifact(type)
{
	if (type == k_artifact_scroll)
		m_artifact = get_scroll_artifact(spell);
	else
	{
		assert(type == k_artifact_parchment);
		m_artifact = get_parchment(spell);
	}
}

VA(0x00430e10, 0x2fb)
bool t_adv_spell_artifact::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	unsigned short version = get<unsigned short>(stream);

	if (version > 1)
		return false;
	if (version == 0)
		return true;

	t_spell spell = static_cast<t_spell>(get<int>(stream));

	if (get_type().major_subtype() == k_artifact_scroll)
		m_artifact = get_scroll_artifact(spell);
	else
	{
		assert(get_type().major_subtype() == k_artifact_parchment);
		m_artifact = get_parchment(spell);
	}
	return true;
}

namespace
{
	DATA_AT(0x00a8df28)
	t_object_registration<t_random_artifact> const k_random_artifact_registration(k_adv_object_random_artifact);
}

VA(0x00431130, 0x111)
t_random_artifact::t_random_artifact(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
}

// The Grail is a relic like the others here: a random relic can be the Grail.
VA(0x004312e0, 0xb2)
void t_random_artifact::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_counted_ptr<t_adv_artifact> artifact;
	t_artifact_level              level = static_cast<t_artifact_level>(get_major_subtype());
	t_artifact_type               type = map.get_random_artifact(level);

	artifact = new t_adv_artifact(type);
	artifact->place(map, point);
}

namespace
{
	DATA_AT(0x00a8df24)
	t_object_registration<t_random_tome> const k_random_tome_registration(k_adv_object_random_tome);
}

VA(0x004313c0, 0x111)
t_random_tome::t_random_tome(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
}

VA(0x00431570, 0xb3)
void t_random_tome::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_counted_ptr<t_adv_artifact> artifact;
	t_artifact_type               type = map.get_random_artifact(k_tomes, ELEMENTS_OF(k_tomes));

	artifact = new t_adv_artifact(type);
	artifact->place(map, point);
}

namespace
{
	DATA_AT(0x00a8df20)
	t_object_registration<t_random_staff> const k_random_staff_registration(k_adv_object_random_staff);
}

VA(0x00431650, 0x111)
t_random_staff::t_random_staff(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
}

VA(0x00431800, 0xb3)
void t_random_staff::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_counted_ptr<t_adv_artifact> artifact;
	t_artifact_type               type = map.get_random_artifact(k_staves, ELEMENTS_OF(k_staves));

	artifact = new t_adv_artifact(type);
	artifact->place(map, point);
}

namespace
{
	DATA_AT(0x00a8df1c)
	t_object_registration<t_random_potion> const k_random_potion_registration(k_adv_object_random_potion);
}

VA(0x004318e0, 0x111)
t_random_potion::t_random_potion(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
}

VA(0x00431a90, 0xac)
void t_random_potion::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_counted_ptr<t_adv_artifact> artifact;
	t_artifact_type               type = map.get_random_potion();

	artifact = new t_adv_artifact(type);
	artifact->place(map, point);
}
