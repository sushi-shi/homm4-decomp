#include "precompiled.h"

#include "scenario_cut_scene_id.h"

#include <assert.h>

#include "expansion_version.h"
#include "installed_expansion.h"

namespace
{
	struct t_properties
	{
		VA(0x00813a30, 0x11e)
		t_properties(std::string const& new_keyword, std::string const& new_resource_name,
		             t_expansion_version new_expansion = k_original_game)
			: keyword(new_keyword), resource_name(new_resource_name), expansion(new_expansion)
		{
		}

		std::string         keyword;
		std::string         resource_name;
		t_expansion_version expansion; // the first one that has it
	};

	std::string const& get_empty_string()
	{
		DATA_AT(0x00ac30f8)
		static std::string const s_empty_string;

		return s_empty_string;
	}

	// The pictures of the cut scenes; the number of a row is the number of the picture. Each
	// has the keyword by which maps and saved games name it, the resource with the picture and
	// the first expansion that has it. The 24 of the game stand by the alphabet; those of the
	// first expansion and then of the second follow, in the order of their campaigns.
	VA(0x00810c80, 0x2da2)
	t_properties const& get_properties(t_scenario_cut_scene_image_id id)
	{
		assert(id >= 0 && id < k_scenario_cut_scene_image_count);

		DATA_AT(0x00ac2688)
		static t_properties const s_image_properties[k_scenario_cut_scene_image_count] = {
			t_properties("ambush", "ambush"),
			t_properties("attack_castle", "attack_castle"),
			t_properties("chaos_intro", "chaos_intro"),
			t_properties("chaos_outro", "chaos_outro"),
			t_properties("dead_black_dragon", "dead_black_dragon"),
			t_properties("dead_hero", "dead_hero"),
			t_properties("death_intro", "death_intro"),
			t_properties("death_outro", "death_outro"),
			t_properties("defend_castle", "defend_castle"),
			t_properties("dwarf_vs_spellcaster", "dwarf_vs_spellcaster"),
			t_properties("hills", "hills"),
			t_properties("last_stand", "last_stand"),
			t_properties("life_intro", "life_intro"),
			t_properties("life_outro", "life_outro"),
			t_properties("magic_vs_magic", "magic_vs_magic"),
			t_properties("might_intro", "might_intro"),
			t_properties("might_outro", "might_outro"),
			t_properties("nature_intro", "nature_intro"),
			t_properties("nature_outro", "nature_outro"),
			t_properties("order_intro", "order_intro"),
			t_properties("order_outro", "order_outro"),
			t_properties("pirate_battle", "pirate_battle"),
			t_properties("swordfight", "swordfight"),
			t_properties("tunnel", "tunnel"),
			t_properties("Campaign1A", "Campaign1A", k_gathering_storm),
			t_properties("Campaign1B", "Campaign1B", k_gathering_storm),
			t_properties("Campaign1C", "Campaign1C", k_gathering_storm),
			t_properties("Campaign1D", "Campaign1D", k_gathering_storm),
			t_properties("Campaign1E", "Campaign1E", k_gathering_storm),
			t_properties("Campaign2A", "Campaign2A", k_gathering_storm),
			t_properties("Campaign2B", "Campaign2B", k_gathering_storm),
			t_properties("Campaign2C", "Campaign2C", k_gathering_storm),
			t_properties("Campaign2D", "Campaign2D", k_gathering_storm),
			t_properties("Campaign2E", "Campaign2E", k_gathering_storm),
			t_properties("Campaign3A", "Campaign3A", k_gathering_storm),
			t_properties("Campaign3B", "Campaign3B", k_gathering_storm),
			t_properties("Campaign3C", "Campaign3C", k_gathering_storm),
			t_properties("Campaign3D", "Campaign3D", k_gathering_storm),
			t_properties("Campaign3E", "Campaign3E", k_gathering_storm),
			t_properties("Campaign3F", "Campaign3F", k_gathering_storm),
			t_properties("Campaign4A", "Campaign4A", k_gathering_storm),
			t_properties("Campaign4B", "Campaign4B", k_gathering_storm),
			t_properties("Campaign4C", "Campaign4C", k_gathering_storm),
			t_properties("Campaign4D", "Campaign4D", k_gathering_storm),
			t_properties("Campaign5A", "Campaign5A", k_gathering_storm),
			t_properties("Campaign5B", "Campaign5B", k_gathering_storm),
			t_properties("Campaign5C", "Campaign5C", k_gathering_storm),
			t_properties("Campaign5D", "Campaign5D", k_gathering_storm),
			t_properties("Campaign6A", "Campaign6A", k_gathering_storm),
			t_properties("Campaign6B", "Campaign6B", k_gathering_storm),
			t_properties("Campaign6C", "Campaign6C", k_gathering_storm),
			t_properties("Campaign6D", "Campaign6D", k_gathering_storm),
			t_properties("SpazzA", "SpazzA", k_winds_of_war),
			t_properties("SpazzB", "SpazzB", k_winds_of_war),
			t_properties("SpazzC", "SpazzC", k_winds_of_war),
			t_properties("SpazzEpi", "SpazzEpi", k_winds_of_war),
			t_properties("TarkinA", "TarkinA", k_winds_of_war),
			t_properties("TarkinB", "TarkinB", k_winds_of_war),
			t_properties("TarkinC", "TarkinC", k_winds_of_war),
			t_properties("TarkinEpi", "TarkinEpi", k_winds_of_war),
			t_properties("MongoA", "MongoA", k_winds_of_war),
			t_properties("MongoB", "MongoB", k_winds_of_war),
			t_properties("MongoC", "MongoC", k_winds_of_war),
			t_properties("MongoEpi", "MongoEpi", k_winds_of_war),
			t_properties("MysterioA", "MysterioA", k_winds_of_war),
			t_properties("MysterioB", "MysterioB", k_winds_of_war),
			t_properties("MysterioC", "MysterioC", k_winds_of_war),
			t_properties("MysterioEpi", "MysterioEpi", k_winds_of_war),
			t_properties("ErutanA", "ErutanA", k_winds_of_war),
			t_properties("ErutanB", "ErutanB", k_winds_of_war),
			t_properties("ErutanC", "ErutanC", k_winds_of_war),
			t_properties("ErutanEpi", "ErutanEpi", k_winds_of_war),
			t_properties("WoWPro", "WoWPro", k_winds_of_war),
			t_properties("WoWEpi", "WoWEpi", k_winds_of_war),
		};

		return s_image_properties[id];
	}

	// The spoken texts of the cut scenes, laid out like the pictures above. Only for those of
	// the game the resource has another name than the keyword: "chaos_a_prologue" is "Chaos A",
	// and the epilogue of a campaign is named after its last map. The rows go by the keywords,
	// so the epilogue of Order stands between its maps E and F.
	VA(0x00813b70, 0x2c5b)
	t_properties const& get_properties(t_scenario_cut_scene_voice_over_id id)
	{
		assert(id >= 0 && id < k_scenario_cut_scene_voice_over_count);

		DATA_AT(0x00ac1c60)
		static t_properties const s_voice_over_properties[k_scenario_cut_scene_voice_over_count] = {
			t_properties("chaos_a_prologue", "Chaos A"),
			t_properties("chaos_b_prologue", "Chaos B"),
			t_properties("chaos_c_prologue", "Chaos C"),
			t_properties("chaos_d_prologue", "Chaos D"),
			t_properties("chaos_e_prologue", "Chaos E - Intro"),
			t_properties("chaos_epilogue", "Chaos E - Epilogue"),
			t_properties("death_a_prologue", "Death A"),
			t_properties("death_b_prologue", "Death B"),
			t_properties("death_c_prologue", "Death C"),
			t_properties("death_d_prologue", "Death D"),
			t_properties("death_e_prologue", "Death E - Intro"),
			t_properties("death_epilogue", "Death E - Epilogue"),
			t_properties("life_a_prologue", "Life A"),
			t_properties("life_b_prologue", "Life B"),
			t_properties("life_c_prologue", "Life C"),
			t_properties("life_d_prologue", "Life D"),
			t_properties("life_e_prologue", "Life E - Intro"),
			t_properties("life_epilogue", "Life E - Epilogue"),
			t_properties("might_a_prologue", "Might A"),
			t_properties("might_b_prologue", "Might B"),
			t_properties("might_c_prologue", "Might C"),
			t_properties("might_d_prologue", "Might D - Intro"),
			t_properties("might_epilogue", "Might D - Epilogue"),
			t_properties("nature_a_prologue", "Nature A"),
			t_properties("nature_b_prologue", "Nature B"),
			t_properties("nature_c_prologue", "Nature C"),
			t_properties("nature_d_prologue", "Nature D"),
			t_properties("nature_e_prologue", "Nature E - Intro"),
			t_properties("nature_epilogue", "Nature E - Epilogue"),
			t_properties("order_a_prologue", "Order A"),
			t_properties("order_b_prologue", "Order B"),
			t_properties("order_c_prologue", "Order C"),
			t_properties("order_d_prologue", "Order D"),
			t_properties("order_e_prologue", "Order E"),
			t_properties("order_epilogue", "Order H - Epilogue"),
			t_properties("order_f_prologue", "Order F"),
			t_properties("order_g_prologue", "Order G"),
			t_properties("order_h_prologue", "Order H - Intro"),
			t_properties("H4x1_campaign_1_prologue", "H4x1_campaign_1_prologue", k_gathering_storm),
			t_properties("H4x1_campaign_1_epilogue", "H4x1_campaign_1_epilogue", k_gathering_storm),
			t_properties("H4x1_campaign_2_prologue", "H4x1_campaign_2_prologue", k_gathering_storm),
			t_properties("H4x1_campaign_2_epilogue", "H4x1_campaign_2_epilogue", k_gathering_storm),
			t_properties("H4x1_campaign_3_prologue", "H4x1_campaign_3_prologue", k_gathering_storm),
			t_properties("H4x1_campaign_3_epilogue", "H4x1_campaign_3_epilogue", k_gathering_storm),
			t_properties("H4x1_campaign_4_prologue", "H4x1_campaign_4_prologue", k_gathering_storm),
			t_properties("H4x1_campaign_4_epilogue", "H4x1_campaign_4_epilogue", k_gathering_storm),
			t_properties("H4x1_campaign_5_prologue", "H4x1_campaign_5_prologue", k_gathering_storm),
			t_properties("H4x1_campaign_5_epilogue", "H4x1_campaign_5_epilogue", k_gathering_storm),
			t_properties("H4x1_campaign_6_prologue", "H4x1_campaign_6_prologue", k_gathering_storm),
			t_properties("H4x1_campaign_6_epilogue", "H4x1_campaign_6_epilogue", k_gathering_storm),
			t_properties("SpazzA", "SpazzA", k_winds_of_war),
			t_properties("SpazzB", "SpazzB", k_winds_of_war),
			t_properties("SpazzC", "SpazzC", k_winds_of_war),
			t_properties("SpazzEpi", "SpazzEpi", k_winds_of_war),
			t_properties("TarkinA", "TarkinA", k_winds_of_war),
			t_properties("TarkinB", "TarkinB", k_winds_of_war),
			t_properties("TarkinC", "TarkinC", k_winds_of_war),
			t_properties("TarkinEpi", "TarkinEpi", k_winds_of_war),
			t_properties("MongoA", "MongoA", k_winds_of_war),
			t_properties("MongoB", "MongoB", k_winds_of_war),
			t_properties("MongoC", "MongoC", k_winds_of_war),
			t_properties("MongoEpi", "MongoEpi", k_winds_of_war),
			t_properties("MysterioA", "MysterioA", k_winds_of_war),
			t_properties("MysterioB", "MysterioB", k_winds_of_war),
			t_properties("MysterioC", "MysterioC", k_winds_of_war),
			t_properties("MysterioEpi", "MysterioEpi", k_winds_of_war),
			t_properties("ErutanA", "ErutanA", k_winds_of_war),
			t_properties("ErutanB", "ErutanB", k_winds_of_war),
			t_properties("ErutanC", "ErutanC", k_winds_of_war),
			t_properties("ErutanEpi", "ErutanEpi", k_winds_of_war),
			t_properties("WoWPro", "WoWPro", k_winds_of_war),
			t_properties("WoWEpi", "WoWEpi", k_winds_of_war),
		};

		return s_voice_over_properties[id];
	}
}

VA(0x008167f0, 0x56)
std::string const& get_keyword(t_scenario_cut_scene_image_id id)
{
	if (id == k_scenario_cut_scene_image_none)
		return get_empty_string();
	return get_properties(id).keyword;
}

VA(0x00816850, 0x11)
std::string const& get_resource_name(t_scenario_cut_scene_image_id id)
{
	return get_properties(id).resource_name;
}

VA(0x00816870, 0x23)
bool is_available(t_scenario_cut_scene_image_id id)
{
	return get_properties(id).expansion <= get_installed_expansion();
}

VA(0x008168a0, 0x56)
std::string const& get_keyword(t_scenario_cut_scene_voice_over_id id)
{
	if (id == k_scenario_cut_scene_voice_over_none)
		return get_empty_string();
	return get_properties(id).keyword;
}

VA(0x00816900, 0x11)
std::string const& get_resource_name(t_scenario_cut_scene_voice_over_id id)
{
	return get_properties(id).resource_name;
}

VA(0x00816920, 0x23)
bool is_available(t_scenario_cut_scene_voice_over_id id)
{
	return get_properties(id).expansion <= get_installed_expansion();
}
