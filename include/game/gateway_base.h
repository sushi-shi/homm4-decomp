// What the objects that bring an army to another place have in common: each may
// have a name of its own.
//
// Evidence: the debug map has the class; Complete adds the two functions for the message to a
// player at another computer, whose names are ours.
#ifndef GATEWAY_BASE_H
#define GATEWAY_BASE_H

#include <streambuf>
#include <string>
#include <vector>

#include "adventure_path.h"
#include "counted_ptr.h"
#include "creature_array.h"
#include "handler.h"
#include "stationary_adventure_object.h"

class t_army;
class t_network_message;

class t_gateway_base : public t_stationary_adventure_object
{
public:
	t_gateway_base(std::string const& model_name)
		: t_stationary_adventure_object(model_name)
	{
	}

	virtual std::string get_balloon_help() const;
	virtual std::string get_name() const;
	virtual int         get_version() const;
	virtual void        initialize(t_adventure_map& map);
	virtual bool        read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool        read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual bool        write(std::streambuf& stream) const;

	std::string const& get_identifier() const
	{
		return m_identifier;
	}

protected:
	void send_battle_message(t_army const* army, std::string const& name) const; // to the owner of the attacked army
	// Moves the army to the cells next to the exit. An enemy's army that stands in the
	// way is attacked. An army of the same player or of an ally exchanges creatures
	// with it if meet_own_army is set; else the way is refused. The handler is called
	// when the army has arrived.
	void teleport_army(t_gateway_base const& exit, t_army* army, t_adventure_frame* frame, bool meet_own_army,
	                   std::string const& text = "", t_handler_1<t_army*> handler = t_handler_1<t_army*>());

	std::string m_identifier; // the name of this one, empty if it has only that of its kind
}; // SIZE(t_gateway_base, 0x68)

// The exit that the computer meant when it chose the path: the next cell of the path
// after the point is beside it.
//
// Evidence: neither the code nor the debug build shows whether an index is unsigned and whether a
// loop declares it. Only what VC6 expands in the three callers does: 20 to 22 tuples less must be
// left for it than with `int` everywhere and `exit != 0`. An unsigned index over size(), here and
// there, with `if (exit)` is right for all three, with SP5 and RTM.
template <class t_exit_pointer>
t_gateway_base const* ai_select_gateway_exit(t_adventure_path const& path, std::vector<t_exit_pointer>& exits,
                                             t_gateway_base const* entrance, t_creature_array* army, t_adv_map_point point)
{
	int count = path.size();

	for (int i = count - 1; i > 0; i--)
	{
		if (point == path[i])
		{
			for (unsigned int j = 0; j < exits.size(); j++)
			{
				if (entrance != exits[j].get())
				{
					t_adv_map_point space;

					space.on_bridge = false;
					exits[j]->find_adjacent_space(space, *army);
					if (path[i - 1] == space)
						return exits[j];
				}
			}
			break;
		}
	}
	return NULL;
}

void receive_gateway_battle(t_adventure_frame* frame, t_network_message* message);

#endif
