// A combat that is stored with the adventure map, or that goes to another player of a network game.
//
// Evidence: the constructors 0x0080D400, 0x0080D540 and 0x0080D780 give the layout.
#ifndef SAVED_COMBAT_H
#define SAVED_COMBAT_H

#include <streambuf>

#include "battlefield.h"
#include "battlefield_terrain_map.h"
#include "combat_context.h"
#include "combat_escape_data.h"
#include "counted_object.h"
#include "counted_ptr.h"

class t_adventure_frame;
class t_adventure_map;
class t_combat_window;

class t_saved_combat : public t_counted_object
{
public:
	t_saved_combat();
	t_saved_combat(t_combat_window& window);
	t_saved_combat(t_counted_ptr<t_combat_context> context, t_combat_escape_data const& escape_data, int seed); // of another player

	t_battlefield* get_battlefield() const
	{
		return m_battlefield.get();
	}
	t_combat_context* get_context() const
	{
		return m_context.get();
	}
	t_combat_escape_data const& get_escape_data() const
	{
		return m_escape_data;
	}
	int get_seed() const
	{
		return m_seed;
	}
	t_battlefield_terrain_map* get_terrain_map()
	{
		return m_terrain_map.get();
	}
	bool is_remote() const
	{
		return m_is_remote;
	}
	bool launch(t_adventure_map* map, t_adventure_frame* frame);
	bool read(std::streambuf& stream, t_adventure_map* map);
	bool write(std::streambuf& stream) const;

private:
	t_counted_ptr<t_battlefield>             m_battlefield;
	int                                      m_seed; // of the random numbers
	t_counted_ptr<t_combat_context>          m_context;
	bool                                     m_is_remote; // the adventure map of the combat is at another computer
	t_combat_escape_data                     m_escape_data;
	t_counted_ptr<t_battlefield_terrain_map> m_terrain_map;
};

#endif
