#include "precompiled.h"

#include "artifact_properties.h"

#include <assert.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "artifact_keyword.h"
#include "bitmap_group_cache.h"
#include "bitmap_pool.h"
#include "elements_of.h"
#include "external_string.h"
#include "enum_operators.h"
#include "expansion_version.h"
#include "installed_expansion.h"
#include "pointer_cache.h"
#include "string_pair.h"
#include "table.h"
#include "platform/runtime.h"

namespace
{
	// The resource files with the pictures of the artifacts.
	enum t_artifact_file : i32
	{
		k_file_none = -1,
		k_file_armor,
		k_file_item,
		k_file_special,
		k_file_weapon,
		k_file_count
	};

	// The columns of the table of the artifacts.
	enum t_artifact_column : i32
	{
		k_column_keyword,
		k_column_file,
		k_column_name,
		k_column_name_with_article,
		k_column_slot,
		k_column_cost,
		k_column_level,
		k_column_help_text,
		k_column_pickup_text,
		k_column_history_text,
		k_column_allowed_by_default
	};

	struct t_artifact_properties
	{
		t_artifact_file     file;
		std::string         name;
		std::string         name_with_article;
		t_artifact_slot     slot;
		i32                 cost;
		t_artifact_level    level;
		std::string         help_text;
		std::string         pickup_text;
		std::string         history_text; // Never read: only get_history_text() asks for it
		bool                allowed_by_default;
		bool                is_cut;
		t_expansion_version expansion; // that brought it
	};

	char const* k_file_keywords[k_file_count] = { "armor", "item", "special", "weapon" };
}

// Artifacts that have a name, but are no part of the finished game.
static t_artifact_type const k_cut_artifacts[] =
{
	k_artifact_holy_crown,
	k_artifact_crown,
	k_artifact_ruby,
	k_artifact_sapphire,
	k_artifact_vampiric_amulet,
	k_artifact_chain,
	k_artifact_setting,
	k_artifact_left_onyx,
	k_artifact_right_onyx,
	k_artifact_dark_ruby,
	k_artifact_book_of_enchantment,
	k_artifact_chapter_one,
	k_artifact_chapter_two,
	k_artifact_chapter_three,
	k_artifact_chapter_four,
	k_artifact_binding,
	k_artifact_rod_of_chaos,
	k_artifact_rams_horn,
	k_artifact_crown_of_dragon_teeth,
	k_artifact_infant_dragon_wings,
	k_artifact_vial_of_sulfur,
	k_artifact_fire_snake,
	k_artifact_orb_of_summoning,
	k_artifact_sandalwood_key,
	k_artifact_ebony_key,
	k_artifact_ivory_key,
	k_artifact_mahogany_key,
	k_artifact_shield_of_resistance,
	k_artifact_blank_shield,
	k_artifact_left_elephant_tusk,
	k_artifact_right_elephant_tusk,
	k_artifact_rhino_horn,
	k_artifact_rising_sun,
	k_artifact_arms_of_legion,
	k_artifact_head_of_legion,
	k_artifact_legs_of_legion,
	k_artifact_statue_of_legion,
	k_artifact_torso_of_legion,
	k_artifact_victory_banner,
	k_artifact_boots_of_levitation,
};
static t_artifact_type const k_gathering_storm_artifacts[] =
{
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
};

// The table has the names of a scroll and a parchment with a spell. These two are
// for the kinds of artifacts.
static t_external_string const k_scroll_text("scroll.artifact");
static t_external_string const k_parchment_text("parchment.artifact");

static t_artifact_file read_file_id(std::string keyword)
{
	for (t_artifact_file i = t_artifact_file(0); i < ELEMENTS_OF(k_file_keywords); enum_incr(i))
	{
		if (platform::stricmp(k_file_keywords[i], keyword.c_str()) == 0)
			return i;
	}
	return k_file_none;
}

static t_artifact_properties const& get_properties(t_artifact_type artifact)
{
	assert(artifact >= 0 && artifact < k_artifact_type_count);

	static t_artifact_properties s_properties[k_artifact_type_count];
	static bool                  s_properties_read = false;

	if (!s_properties_read)
	{
		t_pointer_cache<t_table> cache("artifacts");
		t_cached_ptr<t_table>    table = cache.get();

		s_properties_read = true;
		t_artifact_type type;
		for (type = t_artifact_type(0); type < k_artifact_type_count; enum_incr(type))
		{
			t_artifact_properties& properties = s_properties[type];

			properties.file = k_file_none;
			properties.level = k_artifact_level_count;
			properties.cost = 0;
			properties.slot = k_artifact_slot_none;
			properties.is_cut = false;
			properties.expansion = k_original_game;
		}

		u32 i;

		for (i = 0; i < ELEMENTS_OF(k_cut_artifacts); i++)
			s_properties[k_cut_artifacts[i]].is_cut = true;
		for (i = 0; i < ELEMENTS_OF(k_gathering_storm_artifacts); i++)
		{
			s_properties[k_gathering_storm_artifacts[i]].expansion = k_gathering_storm;
			if (get_installed_expansion() == k_original_game)
				s_properties[k_gathering_storm_artifacts[i]].is_cut = true;
		}

		std::string       keyword;
		t_table::iterator row = table->begin();

		row++; // the table has two rows of headings
		for (row++; row != table->end(); row++)
		{
			if (row->size() == 0)
				continue;
			keyword = (*row)[k_column_keyword];
			if (keyword.empty())
				continue;

			type = get_artifact_type(keyword);

			if (type == k_artifact_none)
				continue;

			t_artifact_properties& properties = s_properties[type];

			if (properties.is_cut)
				continue;
			properties.file = read_file_id((*row)[k_column_file]);
			properties.name = (*row)[k_column_name];
			properties.name_with_article = (*row)[k_column_name_with_article];
			properties.slot = get_artifact_slot((*row)[k_column_slot]);
			properties.cost = atoi((*row)[k_column_cost].c_str());
			properties.level = get_artifact_level((*row)[k_column_level]);
			properties.help_text = (*row)[k_column_help_text];
			properties.pickup_text = (*row)[k_column_pickup_text];
			properties.history_text = (*row)[k_column_history_text];

			// Any mark in the last column allows it.
			std::string  text = (*row)[k_column_allowed_by_default];
			u32 position;

			for (position = 0; position < text.size() && isspace(text[position]); position++)
				;
			properties.allowed_by_default = position < text.size();
		}
#ifndef NDEBUG
		for (type = t_artifact_type(0); type < k_artifact_type_count; enum_incr(type))
			assert(s_properties[type].is_cut || s_properties[type].level != k_artifact_level_count);
#endif
	}
	return s_properties[artifact];
}

t_cached_ptr<t_bitmap_layer> get_icon(t_artifact_type artifact)
{
	assert(!is_cut(artifact));

	static t_bitmap_pool        artifact_pool;
	static t_bitmap_group_cache icon_groups[k_file_count] =
	{
		t_bitmap_group_cache("icons.artifacts.armor"),
		t_bitmap_group_cache("icons.artifacts.item"),
		t_bitmap_group_cache("icons.artifacts.special"),
		t_bitmap_group_cache("icons.artifacts.weapon")
	};
	static bool s_icons_ready = false;

	if (!s_icons_ready)
	{
		std::vector<t_string_pair> names(k_artifact_type_count);

		s_icons_ready = true;
		for (t_artifact_type type = t_artifact_type(0); type < k_artifact_type_count; enum_incr(type))
		{
			t_string_pair& pair = names[type];

			if (!is_cut(type))
			{
				pair.value = get_properties(type).file;
				pair.name = get_keyword(type);
			}
			else
				pair.value = 0;
		}
		artifact_pool = t_bitmap_pool(icon_groups, names.data(), names.data() + names.size());
	}
	return artifact_pool.get(artifact);
}

t_artifact_slot get_slot(t_artifact_type artifact)
{
	assert(!is_cut(artifact));
	return get_properties(artifact).slot;
}

t_artifact_level get_level(t_artifact_type artifact)
{
	assert(!is_cut(artifact));
	return get_properties(artifact).level;
}

i32 get_cost(t_artifact_type artifact)
{
	assert(!is_cut(artifact));
	return get_properties(artifact).cost;
}

std::string get_name(t_artifact_type artifact, bool with_article)
{
	assert(!is_cut(artifact));
	if (with_article)
		return get_properties(artifact).name_with_article;
	return get_properties(artifact).name;
}

// Never called: only the editor calls it.
std::string get_artifact_type_name(t_artifact_type artifact)
{
	assert(!is_cut(artifact));
	if (artifact == k_artifact_scroll)
		return k_scroll_text;
	if (artifact == k_artifact_parchment)
		return k_parchment_text;
	return get_name(artifact, false);
}

std::string get_help_text(t_artifact_type artifact)
{
	assert(!is_cut(artifact));
	return get_properties(artifact).help_text;
}

std::string get_pickup_text(t_artifact_type artifact)
{
	assert(!is_cut(artifact));
	return get_properties(artifact).pickup_text;
}

// Never called.
std::string get_history_text(t_artifact_type artifact)
{
	assert(!is_cut(artifact));
	return get_properties(artifact).history_text;
}

bool allowed_by_default(t_artifact_type artifact)
{
	assert(!is_cut(artifact));
	return get_properties(artifact).allowed_by_default;
}

// The other artifacts get the first entry.
//
// Retail bug: the Potion of Immortality is missing in the list. So a hero who drinks it in combat
// shows the blue flask of the Potion of Mana, which the Vial of Acid has too, and never the grey
// one that the game has for it (animation.spell.precognition_potion).
t_spell get_potion_effect(t_artifact_type artifact)
{
	assert(!is_cut(artifact));

	struct t_potion
	{
		t_artifact_type artifact;
		t_spell         effect;
	};

	// Unused.
	static t_spell s_effects[k_artifact_type_count];
	static t_spell potion_effects[k_artifact_type_count];
	static bool    s_effects_ready = false;

	if (!s_effects_ready)
	{
		t_potion const potions[] =
		{
			{ k_artifact_vial_of_acid,              k_spell_acid_potion },
			{ k_artifact_binding_liquid,            k_spell_binding_potion },
			{ k_artifact_potion_of_cold,            k_spell_cold_potion },
			{ k_artifact_cloud_of_despair,          k_spell_despair_potion },
			{ k_artifact_potion_of_endurance,       k_spell_endurance_potion },
			{ k_artifact_kreegan_fire,              k_spell_fire_potion },
			{ k_artifact_potion_of_fire_resistance, k_spell_fire_resistance_potion },
			{ k_artifact_vial_of_choking_gas,       k_spell_gas_potion },
			{ k_artifact_potion_of_healing,         k_spell_healing_potion },
			{ k_artifact_potion_of_health,          k_spell_health_potion },
			{ k_artifact_holy_water,                k_spell_holy_water_potion },
			{ k_artifact_potion_of_luck,            k_spell_luck_potion },
			{ k_artifact_potion_of_mana,            k_spell_mana_potion },
			{ k_artifact_potion_of_mirth,           k_spell_mirth_potion },
			{ k_artifact_vial_of_poison,            k_spell_poison_potion },
			{ k_artifact_potion_of_quickness,       k_spell_quickness_potion },
			{ k_artifact_potion_of_resistance,      k_spell_resistance_potion },
			{ k_artifact_potion_of_restoration,     k_spell_restoration_potion },
			{ k_artifact_vial_of_blinding_smoke,    k_spell_smoke_potion },
			{ k_artifact_potion_of_speed,           k_spell_speed_potion },
			{ k_artifact_potion_of_strength,        k_spell_strength_potion },
#if HOMM4_FIX_BUGS
			{ k_artifact_potion_of_precognition,    k_spell_precognition_potion },
#endif
		};
		i32 const potion_count = ELEMENTS_OF(potions);
		i32       i;

		s_effects_ready = true;
		for (i = 0; i < k_artifact_type_count; i++)
			potion_effects[i] = k_spell_acid_potion;
		for (i = 0; i < potion_count; i++)
			potion_effects[potions[i].artifact] = potions[i].effect;
	}
	return potion_effects[artifact];
}

bool is_cut(t_artifact_type artifact)
{
	assert(artifact >= 0 && artifact < k_artifact_type_count);
	return get_properties(artifact).is_cut;
}

i32 get_expansion_version(t_artifact_type artifact)
{
	return get_properties(artifact).expansion;
}
