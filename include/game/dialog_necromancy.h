// The dialog that shows which creatures the heroes raised after a combat with
// necromancy and resurrection.
#ifndef DIALOG_NECROMANCY_H
#define DIALOG_NECROMANCY_H

#include <streambuf>
#include <string>

#include "bitmap_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "creature_stack.h"
#include "dialog_box.h"
#include "skill_type.h"

class t_adventure_map;
class t_creature_array;
class t_hero;
class t_player;

class t_dialog_necromancy : public t_dialog_box
{
public:
	t_dialog_necromancy(t_window* parent);

	void open();
	void set_necromancy(t_hero* hero, t_creature_stack* creatures);
	void set_resurrection(t_hero* hero, t_creature_array const& creatures);

protected:
	void create_item(t_screen_point const& origin, std::string const& name, t_skill_type skill_type, t_hero const* hero,
	                 std::string const& text);
	void create_item(t_screen_point const& origin, std::string const& name, t_skill_type skill_type, t_hero const* hero,
	                 t_creature_stack const* creatures, std::string const& text);
	void create_necromancy(t_screen_point const& origin);
	void create_resurrection(t_screen_point const& origin);

	t_cached_ptr<t_bitmap_group>    m_bitmaps;
	t_hero*                         m_necromancer; // NULL if nobody raised undead
	t_counted_ptr<t_creature_stack> m_undead;
	t_hero*                         m_healer; // NULL if nobody resurrected creatures
	t_creature_array const*         m_resurrected;
	t_cached_ptr<t_bitmap_group>    m_skill_frames;
}; // SIZE(t_dialog_necromancy, 0x118)

void receive_necromancy_results(t_window* window, t_adventure_map* map, std::streambuf& stream);
void send_necromancy_results(t_player* player, t_hero* healer, t_creature_array const& resurrected, t_hero* necromancer,
                             t_creature_array const& undead);

#endif
