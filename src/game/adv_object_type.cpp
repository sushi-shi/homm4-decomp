// The keywords of all objects of the adventure map, and the reading and writing
// of what an object is.
//
// A keyword's place in its array is the number of the subtype, and the class of the object takes
// that number for a t_material, a t_town_type, a t_creature_type and so on. Files and the tables of
// the game have the keywords in just this spelling, also where it is wrong: pot_of_mecury,
// saytr_dwelling, forest_glenn, ice_flow, lillypad.
//
// Evidence: the debug map has the names of the functions. The arrays have no names left,
// ours follow their keywords.
#include "precompiled.h"

#include "adv_object_type_properties.h"

#include "artifact_keyword.h"
#include "artifact_type.h"
#include "elements_of.h"
#include "enum_operators.h"
#include "player_color.h"
#include "streambuf_operators.h"
#include "town_type.h"

// A random artifact on the map is at most a major one.
int const k_random_artifact_level_count = k_artifact_major + 1;

namespace
{
	typedef t_adv_object_major_subtype_properties t_major;
	typedef t_adv_object_minor_subtype_properties t_minor;

	// The shrines of a level: one for each magic.
	VA(0x004546a0, 0x2eb)
	t_adv_object_major_subtype_properties get_shrine_subtype_properties(std::string const& keyword)
	{
		DATA_AT(0x00a97e18)
		static t_minor const k_minor_subtype_properties_array[] = {
			t_minor(k_town_keyword[k_town_life]),
			t_minor(k_town_keyword[k_town_order]),
			t_minor(k_town_keyword[k_town_death]),
			t_minor(k_town_keyword[k_town_chaos]),
			t_minor(k_town_keyword[k_town_nature])
		};

		return t_major(keyword, ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array);
	}

	VA(0x004549b0, 0x3b0)
	t_adv_object_type_properties get_shrine_properties()
	{
		DATA_AT(0x00a97d48)
		static t_major const k_major_subtype_properties_array[] = {
			get_shrine_subtype_properties("level_1"),
			get_shrine_subtype_properties("level_2"),
			get_shrine_subtype_properties("level_3"),
			get_shrine_subtype_properties("level_4"),
			get_shrine_subtype_properties("level_5")
		};

		return t_adv_object_type_properties(k_adv_object_shrine, "shrine", ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x00455020, 0x342)
	t_adv_object_type_properties get_random_shrine_properties()
	{
		DATA_AT(0x00a97c78)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("level_1"),
			t_major("level_2"),
			t_major("level_3"),
			t_major("level_4"),
			t_major("level_5")
		};

		return t_adv_object_type_properties(k_adv_object_random_shrine, "random_shrine",
		                                    ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x00455390, 0x2ad)
	t_adv_object_type_properties get_bridge_properties()
	{
		DATA_AT(0x00a97c20)
		static t_major const k_properties[] = {
			t_major("span"),
			t_major("ramp")
		};

		return t_adv_object_type_properties(k_adv_object_bridge, "bridge", ELEMENTS_OF(k_properties), k_properties);
	}

	VA(0x00455660, 0x32d)
	t_adv_object_type_properties get_temple_properties()
	{
		DATA_AT(0x00a97b50)
		static t_major const k_major_subtype_properties_array[] = {
			t_major(k_town_keyword[k_town_life]),
			t_major(k_town_keyword[k_town_order]),
			t_major(k_town_keyword[k_town_death]),
			t_major(k_town_keyword[k_town_chaos]),
			t_major(k_town_keyword[k_town_nature])
		};

		return t_adv_object_type_properties(k_adv_object_temple, "temple", ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x004559b0, 0x32d)
	t_adv_object_type_properties get_conservatory_properties()
	{
		DATA_AT(0x00a97a80)
		static t_major const k_major_subtype_properties_array[] = {
			t_major(k_town_keyword[k_town_life]),
			t_major(k_town_keyword[k_town_order]),
			t_major(k_town_keyword[k_town_death]),
			t_major(k_town_keyword[k_town_chaos]),
			t_major(k_town_keyword[k_town_nature])
		};

		return t_adv_object_type_properties(k_adv_object_conservatory, "conservatory", ELEMENTS_OF(k_major_subtype_properties_array),
		                                    k_major_subtype_properties_array);
	}

	VA(0x00455d00, 0x2ad)
	t_adv_object_type_properties get_coliseum_properties()
	{
		DATA_AT(0x00a97a28)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("might"),
			t_major("magic")
		};

		return t_adv_object_type_properties(k_adv_object_coliseum, "coliseum", ELEMENTS_OF(k_major_subtype_properties_array),
		                                    k_major_subtype_properties_array);
	}

	VA(0x00455fd0, 0x4d4)
	t_adv_object_type_properties get_mine_properties()
	{
		DATA_AT(0x00a97a00)
		static t_minor const k_minor_subtype_properties_array[] = {
			t_minor("left"),
			t_minor("right")
		};
		DATA_AT(0x00a978e8)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("gold_mine", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("sawmill", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("ore_pit", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("crystal_mine", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("sulfur_mine", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("alchemists_lab", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("gem_mine", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array)
		};

		return t_adv_object_type_properties(k_adv_object_mine, "mine", ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x004564f0, 0x4d3)
	t_adv_object_type_properties get_abandoned_mine_properties()
	{
		DATA_AT(0x00a978c0)
		static t_minor const k_minor_subtype_properties_array[] = {
			t_minor("left"),
			t_minor("right")
		};
		DATA_AT(0x00a977a8)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("abandoned_gold_mine", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("abandoned_sawmill", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("abandoned_ore_pit", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("abandoned_crystal_mine", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("abandoned_sulfur_mine", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("abandoned_alchemists_lab", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("abandoned_gem_mine", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array)
		};

		return t_adv_object_type_properties(k_adv_object_abandoned_mine, "abandoned_mine",
		                                    ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x00456a10, 0x4d4)
	t_adv_object_type_properties get_vein_properties()
	{
		DATA_AT(0x00a97780)
		static t_minor const k_minor_subtype_properties_array[] = {
			t_minor("left"),
			t_minor("right")
		};
		DATA_AT(0x00a97668)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("gold_vein", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("logging_camp", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("ore_deposit", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("crystal_vein", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("sulfur_vein", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("cinnabar_deposit", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("gem_vein", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array)
		};

		return t_adv_object_type_properties(k_adv_object_vein, "vein", ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x00456f30, 0x4d4)
	t_adv_object_type_properties get_exhausted_mine_properties()
	{
		DATA_AT(0x00a97640)
		static t_minor const k_minor_subtype_properties_array[] = {
			t_minor("left"),
			t_minor("right")
		};
		DATA_AT(0x00a97528)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("exhausted_gold_mine", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("exhausted_sawmill", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("exhausted_ore_pit", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("exhausted_crystal_mine", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("exhausted_sulfur_mine", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("exhausted_alchemists_lab", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("exhausted_gem_mine", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array)
		};

		return t_adv_object_type_properties(k_adv_object_exhausted_mine, "exhausted_mine",
		                                    ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x00457450, 0x3c0)
	t_adv_object_type_properties get_material_pile_properties()
	{
		DATA_AT(0x00a97408)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("gold_pile"),
			t_major("wood_pile"),
			t_major("ore_pile"),
			t_major("crystal_pile"),
			t_major("sulfur_pile"),
			t_major("pot_of_mecury"),
			t_major("gem_pile")
		};

		return t_adv_object_type_properties(k_adv_object_material_pile, "material_pile",
		                                    ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x004579d0, 0x3c0)
	t_adv_object_type_properties get_weekly_material_generator_properties()
	{
		DATA_AT(0x00a972e8)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("water_wheel"),
			t_major("woodcutters_cottage"),
			t_major("miners_guild"),
			t_major("crystal_garden"),
			t_major("imp_pit"),
			t_major("apprentices_lab"),
			t_major("leprechaun")
		};

		return t_adv_object_type_properties(k_adv_object_weekly_material_generator, "weekly_material_generator",
		                                    ELEMENTS_OF(k_major_subtype_properties_array),
		                                    k_major_subtype_properties_array);
	}

	// The scenery of the map: animals, plants, rocks, water and the like. Fifteen of the kinds
	// have a second keyword for the ground they stand on or for their look: the colour of a
	// flower, the sort of a tree, eleven fields of crops on grass and ten on snow. The kinds
	// stand roughly by the alphabet up to "waterfall"; four more follow behind it.
	VA(0x00457db0, 0x2ce4)
	t_adv_object_type_properties get_decorative_properties()
	{
		DATA_AT(0x00a972c0)
		static t_minor const k_cattail_properties_array[] = {
			t_minor("grass"),
			t_minor("snow")
		};
		DATA_AT(0x00a97270)
		static t_minor const k_cliff_properties_array[] = {
			t_minor("dirt"),
			t_minor("lava"),
			t_minor("rough"),
			t_minor("snow"),
			t_minor("swamp")
		};
		DATA_AT(0x00a97120)
		static t_minor const k_crops_properties_array[] = {
			t_minor("grass_1"),
			t_minor("grass_2"),
			t_minor("grass_3"),
			t_minor("grass_4"),
			t_minor("grass_5"),
			t_minor("grass_6"),
			t_minor("grass_7"),
			t_minor("grass_8"),
			t_minor("grass_9"),
			t_minor("grass_10"),
			t_minor("grass_11"),
			t_minor("snow_1"),
			t_minor("snow_2"),
			t_minor("snow_3"),
			t_minor("snow_4"),
			t_minor("snow_5"),
			t_minor("snow_6"),
			t_minor("snow_7"),
			t_minor("snow_8"),
			t_minor("snow_9"),
			t_minor("snow_10")
		};
		DATA_AT(0x00a97100)
		static t_minor const k_dune_properties_array[] = {
			t_minor("sand"),
			t_minor("snow")
		};
		DATA_AT(0x00a970b0)
		static t_minor const k_flower_properties_array[] = {
			t_minor("blue"),
			t_minor("purple"),
			t_minor("red"),
			t_minor("white"),
			t_minor("yellow")
		};
		DATA_AT(0x00a97080)
		static t_minor const k_log_properties_array[] = {
			t_minor("dead"),
			t_minor("green"),
			t_minor("snow")
		};
		DATA_AT(0x00a96ff0)
		static t_minor const k_mountain_properties_array[] = {
			t_minor("dark_grass"),
			t_minor("desert"),
			t_minor("dirt"),
			t_minor("grass"),
			t_minor("lava"),
			t_minor("rough"),
			t_minor("snow"),
			t_minor("subterranean"),
			t_minor("water")
		};
		DATA_AT(0x00a96fd0)
		static t_minor const k_reed_properties_array[] = {
			t_minor("grass"),
			t_minor("snow")
		};
		DATA_AT(0x00a96f18)
		static t_minor const k_rock_properties_array[] = {
			t_minor("dark_snow"),
			t_minor("dirt"),
			t_minor("grass"),
			t_minor("lava"),
			t_minor("rough"),
			t_minor("sand"),
			t_minor("snow"),
			t_minor("stalagmite"),
			t_minor("subterranean"),
			t_minor("swamp"),
			t_minor("water")
		};
		DATA_AT(0x00a96ee8)
		static t_minor const k_shrub_properties_array[] = {
			t_minor("grass"),
			t_minor("rough"),
			t_minor("snow")
		};
		DATA_AT(0x00a96ec8)
		static t_minor const k_stump_properties_array[] = {
			t_minor("grass"),
			t_minor("snow")
		};
		DATA_AT(0x00a96e18)
		static t_minor const k_tree_properties_array[] = {
			t_minor("autumn"),
			t_minor("deciduous"),
			t_minor("dead"),
			t_minor("desert"),
			t_minor("evil"),
			t_minor("palm"),
			t_minor("pine"),
			t_minor("rough"),
			t_minor("snow"),
			t_minor("swamp"),
			t_minor("subterranean")
		};
		DATA_AT(0x00a96df8)
		static t_minor const k_tuft_properties_array[] = {
			t_minor("grass"),
			t_minor("snow")
		};
		DATA_AT(0x00a96dd8)
		static t_minor const k_wall_properties_array[] = {
			t_minor("cavern"),
			t_minor("stone")
		};
		DATA_AT(0x00a96db8)
		static t_minor const k_column_properties_array[] = {
			t_minor("good"),
			t_minor("evil")
		};
		DATA_AT(0x00a966b0)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("bird"),
			t_major("bones"),
			t_major("cactus"),
			t_major("cattail", ELEMENTS_OF(k_cattail_properties_array), k_cattail_properties_array),
			t_major("chicken"),
			t_major("cliff", ELEMENTS_OF(k_cliff_properties_array), k_cliff_properties_array),
			t_major("crack"),
			t_major("crocodile"),
			t_major("crops", ELEMENTS_OF(k_crops_properties_array), k_crops_properties_array),
			t_major("crow"),
			t_major("deer"),
			t_major("duck"),
			t_major("dune", ELEMENTS_OF(k_dune_properties_array), k_dune_properties_array),
			t_major("fish"),
			t_major("frog"),
			t_major("flower", ELEMENTS_OF(k_flower_properties_array), k_flower_properties_array),
			t_major("garden"),
			t_major("geyser"),
			t_major("iceberg"),
			t_major("ice_flow"),
			t_major("kelp"),
			t_major("lake"),
			t_major("lava"),
			t_major("lillypad"),
			t_major("log", ELEMENTS_OF(k_log_properties_array), k_log_properties_array),
			t_major("moss"),
			t_major("mountain", ELEMENTS_OF(k_mountain_properties_array), k_mountain_properties_array),
			t_major("mud"),
			t_major("mushroom"),
			t_major("pig"),
			t_major("reed", ELEMENTS_OF(k_reed_properties_array), k_reed_properties_array),
			t_major("rock", ELEMENTS_OF(k_rock_properties_array), k_rock_properties_array),
			t_major("rooster"),
			t_major("shark"),
			t_major("shrub", ELEMENTS_OF(k_shrub_properties_array), k_shrub_properties_array),
			t_major("songbird"),
			t_major("stump", ELEMENTS_OF(k_stump_properties_array), k_stump_properties_array),
			t_major("tree", ELEMENTS_OF(k_tree_properties_array), k_tree_properties_array),
			t_major("tuft", ELEMENTS_OF(k_tuft_properties_array), k_tuft_properties_array),
			t_major("wall", ELEMENTS_OF(k_wall_properties_array), k_wall_properties_array),
			t_major("waterfall"),
			t_major("burnt_building"),
			t_major("column", ELEMENTS_OF(k_column_properties_array), k_column_properties_array),
			t_major("vine"),
			t_major("whale")
		};

		return t_adv_object_type_properties(k_adv_object_decorative, "decorative", ELEMENTS_OF(k_major_subtype_properties_array),
		                                    k_major_subtype_properties_array);
	}

	VA(0x0045aca0, 0x432)
	t_adv_object_type_properties get_teacher_properties()
	{
		DATA_AT(0x00a96540)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("tactician"),
			t_major("trainer"),
			t_major("scout"),
			t_major("noble"),
			t_major("priest"),
			t_major("scholar"),
			t_major("lich"),
			t_major("sorcerer"),
			t_major("druid")
		};

		return t_adv_object_type_properties(k_adv_object_teacher, "teacher", ELEMENTS_OF(k_major_subtype_properties_array),
		                                    k_major_subtype_properties_array);
	}

	VA(0x0045b100, 0x2f4)
	t_adv_object_type_properties get_magic_gem_properties()
	{
		DATA_AT(0x00a96498)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("opal_of_magic"),
			t_major("sapphire_of_health"),
			t_major("ruby_of_offense"),
			t_major("emerald_of_speed")
		};

		return t_adv_object_type_properties(k_adv_object_magic_gem, "magic_gem", ELEMENTS_OF(k_major_subtype_properties_array),
		                                    k_major_subtype_properties_array);
	}

	VA(0x0045b420, 0x387)
	t_adv_object_type_properties get_fountain_properties()
	{
		DATA_AT(0x00a963a0)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("fountain_of_strength"),
			t_major("spring_of_speed"),
			t_major("fountain_of_vigor"),
			t_major("pool_of_power"),
			t_major("fountain_of_fortune"),
			t_major("fountain_of_youth")
		};

		return t_adv_object_type_properties(k_adv_object_fountain, "fountain", ELEMENTS_OF(k_major_subtype_properties_array),
		                                    k_major_subtype_properties_array);
	}

	VA(0x0045b7d0, 0x3f9)
	t_adv_object_type_properties get_school_properties()
	{
		DATA_AT(0x00a96258)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("magic_university"),
			t_major("war_college"),
			t_major("school_of_magic"),
			t_major("school_of_war"),
			t_major("library"),
			t_major("war_institute"),
			t_major("witchs_hut"),
			t_major("beastmasters_hut")
		};

		return t_adv_object_type_properties(k_adv_object_school, "school", ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x0045bbf0, 0x2f4)
	t_adv_object_type_properties get_movement_booster_properties()
	{
		DATA_AT(0x00a961b0)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("stables"),
			t_major("oasis"),
			t_major("watering_hole"),
			t_major("rally_flag")
		};

		return t_adv_object_type_properties(k_adv_object_movement_booster, "movement_booster",
		                                    ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x0045bf10, 0x342)
	t_adv_object_type_properties get_pathfinder_properties()
	{
		DATA_AT(0x00a960e0)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("brimstone_lodge"),
			t_major("winter_lodge"),
			t_major("desert_hut"),
			t_major("barbarians_camp"),
			t_major("wet_log_inn")
		};

		return t_adv_object_type_properties(k_adv_object_pathfinder, "pathfinder", ELEMENTS_OF(k_major_subtype_properties_array),
		                                    k_major_subtype_properties_array);
	}

	VA(0x0045c280, 0x387)
	t_adv_object_type_properties get_mana_recharger_properties()
	{
		DATA_AT(0x00a95fe8)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("magic_well"),
			t_major("fountain_of_magic"),
			t_major("magicians_pool"),
			t_major("scarlet_swan_lake"),
			t_major("magic_spring"),
			t_major("mana_vortex")
		};

		return t_adv_object_type_properties(k_adv_object_mana_recharger, "mana_recharger",
		                                    ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x0045c630, 0x887)
	t_adv_object_type_properties get_creature_bank_properties()
	{
		DATA_AT(0x00a95c98)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("pirate_islands"),
			t_major("dragon_city"),
			t_major("keep"),
			t_major("griffin_nest"),
			t_major("graveyard"),
			t_major("pyramid"),
			t_major("ivory_tower"),
			t_major("dwarven_mines"),
			t_major("minotaurs_maze"),
			t_major("temple_of_light"),
			t_major("faerie_ring"),
			t_major("bandit_camp"),
			t_major("imp_cache"),
			t_major("magic_lamp"),
			t_major("shipwreck"),
			t_major("ruins"),
			t_major("forest_glenn"),
			t_major("lair"),
			t_major("derelict_ship"),
			t_major("crypt"),
			t_major("harpy_nest")
		};

		return t_adv_object_type_properties(k_adv_object_creature_bank, "creature_bank",
		                                    ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x0045cee0, 0x2e3)
	t_adv_object_type_properties get_tower_properties()
	{
		DATA_AT(0x00a95c18)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("redwood_tree"),
			t_major("tower"),
			t_major("ice_spire")
		};

		return t_adv_object_type_properties(k_adv_object_tower, "tower", ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x0045d1f0, 0x490)
	t_adv_object_type_properties get_town_properties()
	{
		DATA_AT(0x00a95bf0)
		static t_minor const k_minor_subtype_properties_array[] = {
			t_minor("left"),
			t_minor("right")
		};
		DATA_AT(0x00a95b00)
		static t_major const k_major_subtype_properties_array[] = {
			t_major(k_town_keyword[k_town_life], ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major(k_town_keyword[k_town_order], ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major(k_town_keyword[k_town_death], ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major(k_town_keyword[k_town_chaos], ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major(k_town_keyword[k_town_nature], ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major(k_town_keyword[k_town_might], ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array)
		};

		return t_adv_object_type_properties(k_adv_object_town, "town", ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x0045d6c0, 0x250)
	t_adv_object_type_properties get_random_town_properties(t_adv_object_type type, std::string const& keyword)
	{
		DATA_AT(0x00a95aa8)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("left"),
			t_major("right")
		};

		return t_adv_object_type_properties(type, keyword, ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x0045d930, 0x456)
	t_adv_object_type_properties get_border_guard_properties(t_adv_object_type type, std::string const& keyword)
	{
		DATA_AT(0x00a95a80)
		static t_minor const k_minor_subtype_properties_array[] = {
			t_minor("left"),
			t_minor("right")
		};
		DATA_AT(0x00a95990)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("teal", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("red", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("blue", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("green", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("yellow", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array),
			t_major("purple", ELEMENTS_OF(k_minor_subtype_properties_array), k_minor_subtype_properties_array)
		};

		return t_adv_object_type_properties(type, keyword, ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x0045ddd0, 0x387)
	t_adv_object_type_properties get_keymaster_tent_properties()
	{
		DATA_AT(0x00a95898)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("teal"),
			t_major("red"),
			t_major("blue"),
			t_major("green"),
			t_major("yellow"),
			t_major("purple")
		};

		return t_adv_object_type_properties(k_adv_object_keymaster_tent, "keymaster_tent",
		                                    ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x0045e180, 0x4e4)
	t_adv_object_type_properties get_obelisk_properties(t_adv_object_type type, std::string const& keyword)
	{
		DATA_AT(0x00a956b0)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("gold"),
			t_major("red"),
			t_major("blue"),
			t_major("white"),
			t_major("black"),
			t_major("green"),
			t_major("purple"),
			t_major("orange"),
			t_major("yellow"),
			t_major("brown"),
			t_major("silver"),
			t_major("bronze")
		};

		return t_adv_object_type_properties(type, keyword, ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x0045e690, 0xcd)
	t_adv_object_type_properties get_obelisk_properties()
	{
		return get_obelisk_properties(k_adv_object_obelisk, "obelisk");
	}

	VA(0x0045e760, 0xcd)
	t_adv_object_type_properties get_obelisk_marker_properties()
	{
		return get_obelisk_properties(k_adv_object_obelisk_marker, "obelisk_marker");
	}

	VA(0x0045e830, 0x34d)
	t_adv_object_type_properties get_gateway_properties(t_adv_object_type type, std::string const& keyword)
	{
		DATA_AT(0x00a955b8)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("1"),
			t_major("2"),
			t_major("3"),
			t_major("4"),
			t_major("5"),
			t_major("6")
		};

		return t_adv_object_type_properties(type, keyword, ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x0045eba0, 0x2c8)
	t_adv_object_type_properties get_artifact_properties()
	{
		DATA_AT(0x00a92ef0)
		static t_major k_major_subtype_properties_array[k_artifact_type_count];
		DATA_AT(0x00a97e69)
		static bool    has_artifact_subtypes = false;

		if (!has_artifact_subtypes)
		{
			has_artifact_subtypes = true;
			for (t_artifact_type type = t_artifact_type(0); type < k_artifact_type_count; enum_incr(type))
				k_major_subtype_properties_array[type] = t_major(get_keyword(type));
		}
		return t_adv_object_type_properties(k_adv_object_artifact, "artifact", k_artifact_type_count,
		                                    k_major_subtype_properties_array);
	}

	VA(0x0045ef70, 0x2ac)
	t_adv_object_type_properties get_artifact_pile_properties()
	{
		DATA_AT(0x00a92e98)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("land"),
			t_major("ocean")
		};

		return t_adv_object_type_properties(k_adv_object_artifact_pile, "artifact_pile",
		                                    ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x0045f240, 0x2c1)
	t_adv_object_type_properties get_random_artifact_properties()
	{
		DATA_AT(0x00a92df0)
		static t_major k_major_subtype_properties_array[k_random_artifact_level_count];
		DATA_AT(0x00a97e6a)
		static bool    has_random_artifact_subtypes = false;

		if (!has_random_artifact_subtypes)
		{
			has_random_artifact_subtypes = true;
			for (t_artifact_level level = t_artifact_level(0); level <= k_artifact_major; enum_incr(level))
				k_major_subtype_properties_array[level] = t_major(get_keyword(level));
		}
		return t_adv_object_type_properties(k_adv_object_random_artifact, "random_artifact",
		                                    k_random_artifact_level_count, k_major_subtype_properties_array);
	}

	// The dwellings on the map, one for each creature. The number of a row is the number of the
	// creature, so the rows stand as the creatures do: by the alphabet up to the zombie, but for
	// venom_spawn and berserker, and with eight more behind it.
	VA(0x0045f530, 0x1ba9)
	t_adv_object_type_properties get_creature_dwelling_properties()
	{
		DATA_AT(0x00a92258)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("air_elemental_dwelling"),
			t_major("angel_dwelling"),
			t_major("ballista_dwelling"),
			t_major("bandit_dwelling"),
			t_major("behemoth_dwelling"),
			t_major("beholder_dwelling"),
			t_major("black_dragon_dwelling"),
			t_major("bone_dragon_dwelling"),
			t_major("centaur_dwelling"),
			t_major("cerberus_dwelling"),
			t_major("champion_dwelling"),
			t_major("crossbowman_dwelling"),
			t_major("crusader_dwelling"),
			t_major("cyclops_dwelling"),
			t_major("venom_spawn_dwelling"),
			t_major("devil_dwelling"),
			t_major("dragon_golem_dwelling"),
			t_major("dwarf_dwelling"),
			t_major("earth_elemental_dwelling"),
			t_major("efreet_dwelling"),
			t_major("elf_dwelling"),
			t_major("faerie_dragon_dwelling"),
			t_major("fire_elemental_dwelling"),
			t_major("gargoyle_dwelling"),
			t_major("genie_dwelling"),
			t_major("ghost_dwelling"),
			t_major("berserker_dwelling"),
			t_major("gold_golem_dwelling"),
			t_major("griffin_dwelling"),
			t_major("halfling_dwelling"),
			t_major("harpy_dwelling"),
			t_major("hydra_dwelling"),
			t_major("ice_demon_dwelling"),
			t_major("imp_dwelling"),
			t_major("leprechaun_dwelling"),
			t_major("mage_dwelling"),
			t_major("mantis_dwelling"),
			t_major("medusa_dwelling"),
			t_major("mermaid_dwelling"),
			t_major("minotaur_dwelling"),
			t_major("monk_dwelling"),
			t_major("mummy_dwelling"),
			t_major("naga_dwelling"),
			t_major("nightmare_dwelling"),
			t_major("nomad_dwelling"),
			t_major("ogre_mage_dwelling"),
			t_major("orc_dwelling"),
			t_major("peasant_dwelling"),
			t_major("phoenix_dwelling"),
			t_major("pikeman_dwelling"),
			t_major("pirate_dwelling"),
			t_major("saytr_dwelling"),
			t_major("sea_monster_dwelling"),
			t_major("skeleton_dwelling"),
			t_major("squire_dwelling"),
			t_major("sprite_dwelling"),
			t_major("thunderbird_dwelling"),
			t_major("titan_dwelling"),
			t_major("troglodyte_dwelling"),
			t_major("troll_dwelling"),
			t_major("unicorn_dwelling"),
			t_major("vampire_dwelling"),
			t_major("water_elemental_dwelling"),
			t_major("white_tiger_dwelling"),
			t_major("wolf_dwelling"),
			t_major("zombie_dwelling"),
			t_major("waspwort_dwelling"),
			t_major("goblin_knight_dwelling"),
			t_major("evil_sorceress_dwelling"),
			t_major("gargantuan_dwelling"),
			t_major("dark_champion_dwelling"),
			t_major("catapult_dwelling"),
			t_major("frenzied_gnasher_dwelling"),
			t_major("mega_dragon_dwelling")
		};

		return t_adv_object_type_properties(k_adv_object_creature_dwelling, "creature_dwelling",
		                                    ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x00461100, 0x2f4)
	t_adv_object_type_properties get_random_creature_dwelling_properties()
	{
		DATA_AT(0x00a921b0)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("level_1_dwelling"),
			t_major("level_2_dwelling"),
			t_major("level_3_dwelling"),
			t_major("level_4_dwelling")
		};

		return t_adv_object_type_properties(k_adv_object_random_creature_dwelling, "random_creature_dwelling",
		                                    ELEMENTS_OF(k_major_subtype_properties_array),
		                                    k_major_subtype_properties_array);
	}

	VA(0x00461420, 0x34d)
	t_adv_object_type_properties get_hut_of_the_magi_properties(t_adv_object_type type, std::string const& keyword)
	{
		DATA_AT(0x00a920b8)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("blue"),
			t_major("green"),
			t_major("orange"),
			t_major("purple"),
			t_major("red"),
			t_major("teal")
		};

		return t_adv_object_type_properties(type, keyword, ELEMENTS_OF(k_major_subtype_properties_array),
		                                    k_major_subtype_properties_array);
	}

	VA(0x00461790, 0x2f4)
	t_adv_object_type_properties get_treasure_properties()
	{
		DATA_AT(0x00a92010)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("travelers_backpack"),
			t_major("mages_chest"),
			t_major("treasure_chest"),
			t_major("sea_chest")
		};

		return t_adv_object_type_properties(k_adv_object_treasure, "treasure", ELEMENTS_OF(k_major_subtype_properties_array),
		                                    k_major_subtype_properties_array);
	}

	VA(0x00461ab0, 0x829)
	t_adv_object_type_properties get_seers_hut_properties()
	{
		DATA_AT(0x00a91ce8)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("boat"),
			t_major("desolation"),
			t_major("earthly"),
			t_major("farmhouse"),
			t_major("house_boat"),
			t_major("igloo"),
			t_major("nomadic"),
			t_major("normal_house"),
			t_major("obsidian"),
			t_major("sub_bone"),
			t_major("sub_mushroom"),
			t_major("cave"),
			t_major("dilapidated_house"),
			t_major("mansion"),
			t_major("point_of_power"),
			t_major("decrepit_tower"),
			t_major("sun_temple"),
			t_major("evil_temple"),
			t_major("graveyard"),
			t_major("shop")
		};

		return t_adv_object_type_properties(k_adv_object_seers_hut, "seers_hut", ELEMENTS_OF(k_major_subtype_properties_array),
		                                    k_major_subtype_properties_array);
	}

	// The last one, for a flag that no player owns, has no keyword.
	VA(0x00462300, 0x3ad)
	t_adv_object_type_properties get_victory_flag_properties()
	{
		DATA_AT(0x00a91bc8)
		static t_major const k_major_subtype_properties_array[k_player_color_count] = {
			t_major("red"),
			t_major("blue"),
			t_major("green"),
			t_major("orange"),
			t_major("purple"),
			t_major("teal")
		};

		return t_adv_object_type_properties(k_adv_object_victory_flag, "victory_flag", ELEMENTS_OF(k_major_subtype_properties_array),
		                                    k_major_subtype_properties_array);
	}

	VA(0x004626d0, 0x404)
	t_adv_object_type_properties get_chain_properties()
	{
		DATA_AT(0x00a91ba0)
		static t_minor const k_link_properties_array[] = {
			t_minor("left"),
			t_minor("right")
		};
		DATA_AT(0x00a91b60)
		static t_minor const k_post_properties_array[] = {
			t_minor("up_left"),
			t_minor("up_right"),
			t_minor("down_left"),
			t_minor("down_right")
		};
		DATA_AT(0x00a91b10)
		static t_major const k_major_subtype_properties_array[] = {
			t_major("link", ELEMENTS_OF(k_link_properties_array), k_link_properties_array),
			t_major("post", ELEMENTS_OF(k_post_properties_array), k_post_properties_array)
		};

		return t_adv_object_type_properties(k_adv_object_chain, "chain", ELEMENTS_OF(k_major_subtype_properties_array), k_major_subtype_properties_array);
	}

	VA(0x00462b40, 0x2ad)
	t_adv_object_type_properties get_garrison_properties()
	{
		DATA_AT(0x00a91ab8)
		static t_major const k_major_subtype_properties[] = {
			t_major("left"),
			t_major("right")
		};

		return t_adv_object_type_properties(k_adv_object_garrison, "garrison", ELEMENTS_OF(k_major_subtype_properties),
		                                    k_major_subtype_properties);
	}

	VA(0x00462e10, 0x2f4)
	t_adv_object_type_properties get_random_monster_properties()
	{
		DATA_AT(0x00a91a10)
		static t_major const k_major_subtype_properties[] = {
			t_major("level_1"),
			t_major("level_2"),
			t_major("level_3"),
			t_major("level_4")
		};

		return t_adv_object_type_properties(k_adv_object_random_monster, "random_monster",
		                                    ELEMENTS_OF(k_major_subtype_properties), k_major_subtype_properties);
	}

	VA(0x00463130, 0x2ad)
	t_adv_object_type_properties get_subterranean_gate_properties()
	{
		DATA_AT(0x00a919b8)
		static t_major const k_major_subtype_properties[] = {
			t_major("down"),
			t_major("up")
		};

		return t_adv_object_type_properties(k_adv_object_subterranean_gate, "subterranean_gate",
		                                    ELEMENTS_OF(k_major_subtype_properties), k_major_subtype_properties);
	}

	VA(0x00463400, 0x1a9)
	t_adv_object_type_properties get_system_adv_object_properties()
	{
		DATA_AT(0x00a91988)
		static t_major const k_major_subtype_properties[] = {
			t_major("wall")
		};

		return t_adv_object_type_properties(k_adv_object_system_adv_object, "system_object",
		                                    ELEMENTS_OF(k_major_subtype_properties), k_major_subtype_properties);
	}

	// By number.
	class t_properties_array
	{
	public:
		t_properties_array();

		t_adv_object_type_properties const& operator[](int type) const
		{
			return m_properties[type];
		}

	private:
		t_adv_object_type_properties m_properties[k_adv_object_type_count];
	};

	VA(0x004635d0, 0x33)
	t_properties_array const& get_properties_array()
	{
		DATA_AT(0x00a90778)
		static t_properties_array properties;

		return properties;
	}

	// The table stands in the order of the names; one is out of place, so each row says its number.
	VA(0x00463630, 0x1c63)
	t_properties_array::t_properties_array()
	{
		DATA_AT(0x00a8f568)
		static t_adv_object_type_properties const k_properties_array[] = {
			get_abandoned_mine_properties(),
			t_adv_object_type_properties(k_adv_object_abbey, "abbey"),
			t_adv_object_type_properties(k_adv_object_academy, "academy"),
			t_adv_object_type_properties(k_adv_object_arena, "arena"),
			get_artifact_properties(),
			get_artifact_pile_properties(),
			t_adv_object_type_properties(k_adv_object_blacksmith, "blacksmith"),
			t_adv_object_type_properties(k_adv_object_blattner_stone, "blattner_stone"),
			get_border_guard_properties(k_adv_object_border_gate, "border_gate"),
			get_border_guard_properties(k_adv_object_border_guard, "border_guard"),
			get_bridge_properties(),
			t_adv_object_type_properties(k_adv_object_buoy, "buoy"),
			t_adv_object_type_properties(k_adv_object_campfire, "campfire"),
			t_adv_object_type_properties(k_adv_object_carryover_hero, "carryover_hero"),
			t_adv_object_type_properties(k_adv_object_cartographer, "cartographer"),
			get_chain_properties(),
			t_adv_object_type_properties(k_adv_object_clover_field, "clover_field"),
			get_coliseum_properties(),
			get_conservatory_properties(),
			t_adv_object_type_properties(k_adv_object_corpse, "corpse"),
			get_creature_bank_properties(),
			get_creature_dwelling_properties(),
			get_decorative_properties(),
			t_adv_object_type_properties(k_adv_object_deletion_marker, "deletion_marker"),
			t_adv_object_type_properties(k_adv_object_dolphin_school, "dolphin_school"),
			t_adv_object_type_properties(k_adv_object_event_trigger, "event_trigger"),
			get_exhausted_mine_properties(),
			get_hut_of_the_magi_properties(k_adv_object_eye_of_the_magi, "eye_of_the_magi"),
			t_adv_object_type_properties(k_adv_object_faerie_ring, "faerie_ring"),
			get_gateway_properties(k_adv_object_ferry, "ferry"),
			t_adv_object_type_properties(k_adv_object_flotsam, "flotsam"),
			get_fountain_properties(),
			get_garrison_properties(),
			get_gateway_properties(k_adv_object_gateway, "gateway"),
			get_hut_of_the_magi_properties(k_adv_object_hut_of_the_magi, "hut_of_the_magi"),
			t_adv_object_type_properties(k_adv_object_idol_of_fortune, "idol_of_fortune"),
			t_adv_object_type_properties(k_adv_object_kelp_beds, "kelp_beds"),
			get_keymaster_tent_properties(),
			t_adv_object_type_properties(k_adv_object_lighthouse, "lighthouse"),
			get_magic_gem_properties(),
			get_mana_recharger_properties(),
			get_material_pile_properties(),
			t_adv_object_type_properties(k_adv_object_medicine_wagon, "medicine_wagon"),
			t_adv_object_type_properties(k_adv_object_mercenary_camp, "mercenary_camp"),
			get_mine_properties(),
			get_movement_booster_properties(),
			t_adv_object_type_properties(k_adv_object_nothing, "nothing"),
			get_obelisk_properties(),
			get_obelisk_marker_properties(),
			t_adv_object_type_properties(k_adv_object_ocean_bottle, "ocean_bottle"),
			get_random_town_properties(k_adv_object_outpost, "outpost"),
			t_adv_object_type_properties(k_adv_object_oyster, "oyster"),
			t_adv_object_type_properties(k_adv_object_pandoras_box, "pandoras_box"),
			t_adv_object_type_properties(k_adv_object_path_arrow, "path_arrow"),
			get_pathfinder_properties(),
			t_adv_object_type_properties(k_adv_object_port, "port"),
			t_adv_object_type_properties(k_adv_object_prison, "prison"),
			t_adv_object_type_properties(k_adv_object_quest_gate, "quest_gate"),
			t_adv_object_type_properties(k_adv_object_quest_guard, "quest_guard"),
			get_random_artifact_properties(),
			get_random_creature_dwelling_properties(),
			t_adv_object_type_properties(k_adv_object_random_conservatory, "random_conservatory"),
			t_adv_object_type_properties(k_adv_object_random_material_pile, "random_material_pile"),
			get_random_monster_properties(),
			t_adv_object_type_properties(k_adv_object_random_potion, "random_potion"),
			t_adv_object_type_properties(k_adv_object_random_random_monster, "random_random_monster"),
			get_random_shrine_properties(),
			t_adv_object_type_properties(k_adv_object_random_staff, "random_staff"),
			t_adv_object_type_properties(k_adv_object_random_teacher, "random_teacher"),
			t_adv_object_type_properties(k_adv_object_random_temple, "random_temple"),
			t_adv_object_type_properties(k_adv_object_random_tome, "random_tome"),
			get_random_town_properties(k_adv_object_random_town, "random_town"),
			t_adv_object_type_properties(k_adv_object_random_weekly_material_generator,
			                             "random_weekly_material_generator"),
			t_adv_object_type_properties(k_adv_object_rainbow, "rainbow"),
			t_adv_object_type_properties(k_adv_object_sacred_grove, "sacred_grove"),
			t_adv_object_type_properties(k_adv_object_sanctuary, "sanctuary"),
			get_school_properties(),
			get_seers_hut_properties(),
			t_adv_object_type_properties(k_adv_object_selection_ring, "selection_ring"),
			t_adv_object_type_properties(k_adv_object_ship, "ship"),
			t_adv_object_type_properties(k_adv_object_shipwreck_survivor, "shipwreck_survivor"),
			t_adv_object_type_properties(k_adv_object_shipyard, "shipyard"),
			get_shrine_properties(),
			t_adv_object_type_properties(k_adv_object_sign, "sign"),
			t_adv_object_type_properties(k_adv_object_sphinx, "sphinx"),
			get_gateway_properties(k_adv_object_stagecoach, "stagecoach"),
			get_subterranean_gate_properties(),
			get_system_adv_object_properties(),
			t_adv_object_type_properties(k_adv_object_tavern, "tavern"),
			get_teacher_properties(),
			get_gateway_properties(k_adv_object_teleporter_entrance, "teleporter_entrance"),
			get_gateway_properties(k_adv_object_teleporter_exit, "teleporter_exit"),
			get_temple_properties(),
			t_adv_object_type_properties(k_adv_object_toll_gate, "toll_gate"),
			get_tower_properties(),
			get_town_properties(),
			t_adv_object_type_properties(k_adv_object_trading_post, "trading_post"),
			t_adv_object_type_properties(k_adv_object_training_grounds, "training_grounds"),
			get_treasure_properties(),
			t_adv_object_type_properties(k_adv_object_tree_of_knowledge, "tree_of_knowledge"),
			get_vein_properties(),
			get_victory_flag_properties(),
			get_weekly_material_generator_properties(),
			t_adv_object_type_properties(k_adv_object_windmill, "windmill"),
			t_adv_object_type_properties(k_adv_object_whirlpool, "whirlpool")
		};

		for (int i = 0; i < ELEMENTS_OF(k_properties_array); i++)
			m_properties[k_properties_array[i].get_type()] = k_properties_array[i];
#ifndef NDEBUG
		for (i = 0; i < k_adv_object_type_count; i++)
			assert(m_properties[i].get_type() == i);
#endif
	}
}

VA(0x00465620, 0x177)
t_adv_object_major_subtype_properties::t_adv_object_major_subtype_properties(
	std::string const& keyword, int subtype_count, t_adv_object_minor_subtype_properties const* subtypes)
	: m_keyword(keyword), m_subtype_count(subtype_count), m_subtypes(subtypes)
{
	int i;

	assert(m_subtype_count >= 0);
	assert(m_subtype_count == 0 || m_subtypes != NULL);
	for (i = 0; i < m_subtype_count; i++)
		m_subtype_map[m_subtypes[i].get_keyword()] = i;
}

// Evidence: folded with the same function of the type below.
int t_adv_object_major_subtype_properties::get_subtype_value(std::string const& keyword) const
{
	t_adv_object_subtype_map::const_iterator entry = m_subtype_map.find(keyword);

	if (entry == m_subtype_map.end())
		return k_no_subtype;
	return entry->second;
}

VA(0x004657a0, 0x17f)
t_adv_object_type_properties::t_adv_object_type_properties()
	: m_type(k_adv_object_nothing)
{
	m_keyword = "nothing";
}

VA(0x00465920, 0x176)
t_adv_object_type_properties::t_adv_object_type_properties(t_adv_object_type type, std::string const& keyword,
                                                           int                                          subtype_count,
                                                           t_adv_object_major_subtype_properties const* subtypes)
	: m_keyword(keyword), m_subtype_count(subtype_count), m_subtypes(subtypes), m_type(type)
{
	int i;

	assert(m_subtype_count >= 0);
	assert(m_subtype_count == 0 || m_subtypes != NULL);
	for (i = 0; i < subtype_count; i++)
		m_subtype_map[subtypes[i].get_keyword()] = i;
}

VA(0x00465aa0, 0x5c)
int t_adv_object_type_properties::get_subtype_value(std::string const& keyword) const
{
	t_adv_object_subtype_map::const_iterator entry = m_subtype_map.find(keyword);

	if (entry == m_subtype_map.end())
		return k_no_subtype;
	return entry->second;
}

VA(0x00465b00, 0x5e)
t_adv_object_type_properties const& get_adv_object_type_properties(t_adv_object_type type)
{
	assert(type >= 0 && type < k_adv_object_type_count);

	DATA_AT(0x00a8f55c)
	static t_properties_array const& k_properties_array = get_properties_array();

	return k_properties_array[type];
}

namespace
{
	// By keyword, whatever the case of the letters.
	class t_properties_map : public std::map<std::string, t_adv_object_type, t_string_insensitive_less>
	{
	public:
		t_properties_map();
	};

	VA(0x00465b60, 0x104)
	t_properties_map::t_properties_map()
	{
		t_properties_array const& properties = get_properties_array();

		for (t_adv_object_type type = t_adv_object_type(0); type < k_adv_object_type_count; enum_incr(type))
			insert(value_type(properties[type].get_keyword(), type));
	}
}

VA(0x00465c70, 0x89)
t_adv_object_type get_adv_object_type(std::string const& keyword)
{
	DATA_AT(0x00a8f548)
	static t_properties_map const    properties_map;
	t_properties_map::const_iterator entry = properties_map.find(keyword);

	if (entry == properties_map.end())
		return k_adv_object_nothing;
	return entry->second;
}

VA(0x00465e10, 0x11)
t_qualified_adv_object_type::t_qualified_adv_object_type()
	: m_type(k_adv_object_nothing), m_major_subtype(0), m_minor_subtype(0)
{
}

VA(0x00465e30, 0x19)
t_qualified_adv_object_type::t_qualified_adv_object_type(t_adv_object_type type, int major_subtype, int minor_subtype)
	: m_type(type), m_major_subtype(major_subtype), m_minor_subtype(minor_subtype)
{
#ifndef NDEBUG
	assert(m_type >= 0 && m_type < k_adv_object_type_count);

	t_adv_object_type_properties const& properties = get_adv_object_type_properties(m_type);

	if (properties.has_subtypes())
	{
		assert(m_major_subtype >= 0 && m_major_subtype < properties.get_subtype_count());

		t_adv_object_major_subtype_properties const& major_properties
			= properties.get_subtype_properties(m_major_subtype);

		if (major_properties.has_subtypes())
			assert(m_minor_subtype >= 0 && m_minor_subtype < major_properties.get_subtype_count());
		else
			assert(m_minor_subtype == 0);
	}
	else
		assert(m_major_subtype == 0 && m_minor_subtype == 0);
#endif
}

// Dead in retail (never called).
bool operator>(t_qualified_adv_object_type const& left, t_qualified_adv_object_type const& right)
{
	if (left.get() > right.get())
		return true;
	if (left.get() < right.get())
		return false;
	if (left.major_subtype() > right.major_subtype())
		return true;
	if (left.major_subtype() < right.major_subtype())
		return false;
	return left.minor_subtype() > right.minor_subtype();
}

// Dead in retail (never called).
bool operator<(t_qualified_adv_object_type const& left, t_qualified_adv_object_type const& right)
{
	if (left.get() < right.get())
		return true;
	if (left.get() > right.get())
		return false;
	if (left.major_subtype() < right.major_subtype())
		return true;
	if (left.major_subtype() > right.major_subtype())
		return false;
	return left.minor_subtype() < right.minor_subtype();
}

// Dead in retail (never called).
bool operator>=(t_qualified_adv_object_type const& left, t_qualified_adv_object_type const& right)
{
	return left > right || left == right;
}

// Dead in retail (never called).
bool operator<=(t_qualified_adv_object_type const& left, t_qualified_adv_object_type const& right)
{
	return left < right || left == right;
}

// Files name a type by its number and its keyword. If they do not fit, the keyword wins, unless
// there is no such type in just this spelling. The same goes for the subtypes, but there the case
// of the letters does not matter.
//
// The mine with the major subtype "sawmill" and the minor subtype "right":
//
//      +---+----+--------+---+-----------+---+---------+
//      | 0 | 44 | "mine" | 1 | "sawmill" | 1 | "right" |
//      +---+----+--------+---+-----------+---+---------+
//    version    type      major subtype   minor subtype
//
// Each number has two bytes, and each word has its length in front, in two bytes as well. Where a
// type has no subtypes, 0 and a word without letters stand in their place.
VA(0x00465e50, 0x402)
bool read(std::streambuf& stream, t_qualified_adv_object_type& type)
{
	t_adv_object_type type_num;
	int               major_subtype;
	int               minor_subtype;

	try
	{
		int version = get<unsigned short>(stream);

		if (version < 0 || version > 0)
			return false;

		std::string type_keyword;
		std::string major_keyword;
		std::string minor_keyword;

		type_num = static_cast<t_adv_object_type>(get<unsigned short>(stream));
		stream >> type_keyword;
		major_subtype = get<unsigned short>(stream);
		stream >> major_keyword;
		minor_subtype = get<unsigned short>(stream);
		stream >> minor_keyword;
		if (type_num < 0 || type_num >= k_adv_object_type_count)
		{
			type_num = k_adv_object_nothing;
			major_subtype = 0;
			minor_subtype = 0;
		}

		t_adv_object_type_properties const* properties
			= &get_adv_object_type_properties(type_num);

		if (type_keyword != properties->get_keyword())
		{
			t_adv_object_type named_type = get_adv_object_type(type_keyword);

			if (type_keyword == get_adv_object_type_properties(named_type).get_keyword())
			{
				type_num = named_type;
				properties = &get_adv_object_type_properties(named_type);
			}
		}
		if (properties->has_subtypes())
		{
			if (major_subtype < 0 || major_subtype >= properties->get_subtype_count())
			{
				major_subtype = 0;
				minor_subtype = 0;
			}

			t_adv_object_major_subtype_properties const* major_properties
				= &properties->get_subtype_properties(major_subtype);

			if (major_keyword != major_properties->get_keyword())
			{
				int value = properties->get_subtype_value(major_keyword);

				if (value >= 0)
				{
					major_subtype = value;
					major_properties = &properties->get_subtype_properties(major_subtype);
				}
			}
			if (major_properties->has_subtypes())
			{
				if (minor_subtype < 0 || minor_subtype >= major_properties->get_subtype_count())
					minor_subtype = 0;

				t_adv_object_minor_subtype_properties const& minor_properties
					= major_properties->get_subtype_properties(minor_subtype);

				if (minor_keyword != minor_properties.get_keyword())
				{
					int value = major_properties->get_subtype_value(minor_keyword);

					if (value >= 0)
						minor_subtype = value;
				}
			}
			else
				minor_subtype = 0;
		}
		else
		{
			major_subtype = 0;
			minor_subtype = 0;
		}
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	t_qualified_adv_object_type result(type_num, major_subtype, minor_subtype);

	type = result;
	return true;
}

VA(0x00466260, 0x2c4)
bool write(std::streambuf& stream, t_qualified_adv_object_type const& type)
{
	try
	{
		put<unsigned short>(stream, 0);

		t_adv_object_type_properties const& properties = get_adv_object_type_properties(type.get());
		std::string                         type_keyword = properties.get_keyword();
		std::string                         major_keyword;
		std::string                         minor_keyword;

		if (properties.has_subtypes())
		{
			t_adv_object_major_subtype_properties const& major_properties
				= properties.get_subtype_properties(type.major_subtype());

			major_keyword = major_properties.get_keyword();
			if (major_properties.has_subtypes())
			{
				t_adv_object_minor_subtype_properties const& minor_properties
					= major_properties.get_subtype_properties(type.minor_subtype());

				minor_keyword = minor_properties.get_keyword();
			}
		}
		put<unsigned short>(stream, type.get());
		stream << type_keyword;
		put<unsigned short>(stream, type.major_subtype());
		stream << major_keyword;
		put<unsigned short>(stream, type.minor_subtype());
		stream << minor_keyword;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
