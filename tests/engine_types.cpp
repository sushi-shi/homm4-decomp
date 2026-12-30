// What the game writes into saved games, maps and network messages as it lies in memory, and the layouts of the standard
// library that its classes are made of. The numbers are those of Visual C++ 6.0, so a file that one build saves the other
// one reads. Only the C++17 build compiles this file, and without access control, so that it can name private members.
#include "precompiled.h"

#include <bitset>
#include <deque>
#include <list>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "abstract_combat_creature.h"
#include "abstract_combat_object.h"
#include "adv_map_point.h"
#include "army.h"
#include "artifact_props.h"
#include "battlefield.h"
#include "bitmap_layer.h"
#include "campfire.h"
#include "castle_gate.h"
#include "combat_context.h"
#include "combat_context_army.h"
#include "combat_creature.h"
#include "compound_object.h"
#include "creature_bank.h"
#include "creature_stack.h"
#include "hero.h"
#include "map_point_2d.h"
#include "map_point_3d.h"
#include "material_array.h"
#include "material_pile.h"
#include "pixel_24.h"
#include "player.h"
#include "sanctuary.h"
#include "screen_point.h"
#include "skill.h"
#include "town.h"
#include "university_diploma.h"
#include "window.h"

namespace
{
	// The names of fixed_ints.h.
	static_assert(sizeof(i8) == 1 && sizeof(u8) == 1 && sizeof(i16) == 2 && sizeof(u16) == 2);
	static_assert(sizeof(i32) == 4 && sizeof(u32) == 4 && sizeof(i64) == 8 && sizeof(u64) == 8);
	static_assert(static_cast<i8>(-1) < 0 && static_cast<u8>(-1) > 0);
	static_assert(sizeof(intptr_t) == sizeof(void*) && sizeof(uintptr_t) == sizeof(void*));

	// The language. A pointer to a member function has the size of its class's kind of inheritance.
	static_assert(sizeof(bool) == 1 && sizeof(wchar_t) == 2 && sizeof(i32) == 4 && sizeof(long double) == 8);
	static_assert(sizeof(t_skill_type) == 4);
	static_assert(sizeof(void (t_window::*)()) == 8 && sizeof(void (t_hero::*)()) == 12);

	// The library of Visual C++ 6.0, of which nearly every class of the game has a member.
	static_assert(sizeof(std::string) == 16 && sizeof(std::vector<i32>) == 16 && sizeof(std::list<i32>) == 12);
	static_assert(sizeof(std::map<i32, i32>) == 16 && sizeof(std::set<i32>) == 16 && sizeof(std::deque<i32>) == 48);
	static_assert(sizeof(std::pair<char, i32>) == 8 && sizeof(std::bitset<6>) == 4);

	// get<type>(stream) and put(stream, value) copy these as they are. All other types that go through them are numbers.
	static_assert(sizeof(t_screen_point) == 8 && sizeof(t_map_point_2d) == 8 && sizeof(t_map_point_3d) == 12);
	static_assert(sizeof(t_adv_map_point) == 16 && sizeof(t_creature_pair) == 8);

	// read(stream, address, bytes) and write(stream, address, bytes) with whole structures and arrays of them.
	static_assert(sizeof(t_pixel_24) == 3 && sizeof(t_bitmap_row) == 8);                    // the palette and the rows of a picture
	static_assert(sizeof(t_guild_spell) == 8 && sizeof(t_university_diploma) == 32);        // a town's spells, a hero's diplomas
	static_assert(sizeof(t_bitmap_layer_24::m_rect) == 16);

	// The adventure map.
	static_assert(sizeof(t_army::m_destination) == 16 && sizeof(t_compound_object::m_position) == 12);
	static_assert(sizeof(t_castle_gate::m_place_position) == 8 && sizeof(t_campfire::m_material) == 8);
	static_assert(sizeof(t_material_pile::m_contents) == 8 && sizeof(t_sanctuary::m_paid) == 6);
	static_assert(sizeof(t_town::m_population) == 32);
	static_assert(sizeof(t_material_array::m_data) == 28 && sizeof(t_player::m_funds) == 28);
	static_assert(sizeof(t_artifact_prop::t_creature_growth::m_bonus) == 16 && sizeof(t_artifact_prop::t_income::m_bonus) == 28);

	// Heroes and creatures. The skills of a hero and the bonuses of a stack are arrays by the numbers of the skills and the statistics.
	static_assert(sizeof(t_hero::m_skills) == 144 && sizeof(t_stack_with_backpack::m_bonuses) == 64);

	// A saved combat. The effects of the spells on a creature are an array of structures by the number of the spell.
	static_assert(sizeof(t_abstract_combat_creature::m_spell_effects) == 2256);
	static_assert(sizeof(t_abstract_combat_object::m_position) == 12);
	static_assert(sizeof(t_combat_creature::m_ai_retaliation_weight_reduction) == 16);
	static_assert(sizeof(t_combat_creature::m_unused_values) == 8 && sizeof(t_combat_creature::m_defense_factors) == 8);
	static_assert(sizeof(t_battlefield::m_morale_changes) == 8 && sizeof(t_battlefield::m_original_hits) == 8);
	static_assert(sizeof(t_battlefield::m_retreat_checked) == 2);
	static_assert(sizeof(t_combat_context::m_location) == 16 && sizeof(t_combat_context_army::m_origin) == 16);
}
