// What the objects that bring an army to another place have in common: each may
// have a name of its own.
#ifndef GATEWAY_BASE_H
#define GATEWAY_BASE_H

#include <streambuf>
#include <string>
#include <vector>

#include "fixed_ints.h"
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
	virtual i32         get_version() const;
	virtual void        initialize(t_adventure_map& map);
	virtual bool        read(std::streambuf& stream, t_qualified_adv_object_type const& type, i32 version);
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
};

// The exit that the computer meant when it chose the path: the next cell of the path
// after the point is beside it.
template <class t_exit_pointer>
t_gateway_base const* ai_select_gateway_exit(t_adventure_path const& path, std::vector<t_exit_pointer>& exits,
                                             t_gateway_base const* entrance, t_creature_array* army, t_adv_map_point point)
{
	i32 count = path.size();

	for (i32 i = count - 1; i > 0; i--)
	{
		if (point == path[i])
		{
			for (u32 j = 0; j < exits.size(); j++)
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
