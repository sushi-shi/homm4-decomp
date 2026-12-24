// The seven stacks of an army or a garrison.
//
// Evidence: the type information of the executable has the bases, and the order of the virtual functions is that of
// their table. Members that nothing matched so far uses are not described.
#ifndef CREATURE_ARRAY_H
#define CREATURE_ARRAY_H

#include <assert.h>
#include <streambuf>

#include "adv_object_map_info.h"
#include "counted_ptr.h"
#include "creature_stack.h"
#include "uncopyable.h"

class t_creature_array : virtual public t_adv_object_map_info, private t_uncopyable
{
public:
	enum
	{
		k_size = 7
	};

	t_creature_array();
	virtual ~t_creature_array();

	virtual void                                change_movement(int amount);
	virtual int                                 compute_scouting_range() const;
	virtual void                                expend_all_movement();
	virtual void                                expend_most_movement(int remaining);
	virtual bool                                is_graveyard() const;
	virtual t_town_type                         get_boat_type() const;
	virtual t_abstract_grail_data_source const& get_grail_data() const;
	virtual void                                unknown_20();
	virtual int                                 get_movement(bool at_sea) const;
	virtual int                                 get_max_movement(bool at_sea) const;
	virtual bool                                unknown_2c() const;
	virtual void                                set_in_combat(bool in_combat);

	virtual t_creature_array* get_creature_array();

	bool          add(t_artifact const& artifact);
	bool          add(t_creature_type type, int count, int index);
	void          add_bonus(t_stat_type stat, int amount);
	void          check_hero_levels(bool show_dialogs);
	bool          empty() const;
	t_hero*       get_any_hero();
	t_hero const* get_any_hero() const;
	t_hero*       get_strongest_hero();
	t_hero const* get_strongest_hero() const;
	t_hero*       get_weakest_hero();
	t_hero const* get_weakest_hero() const;
	int           get_morale(t_town_type alignment) const;
	bool          is_alive() const;
	bool          read(std::streambuf& stream);
	bool          read_from_map(std::streambuf& stream);
	bool          read_version(std::streambuf& stream, int version);
	bool          write(std::streambuf& stream) const;

	void swap(t_counted_ptr<t_creature_stack>& stack, int index)
	{
		std::swap(stack, m_stacks[index]);
	}

	t_creature_stack& operator[](int index)
	{
		return *m_stacks[index];
	}
	t_creature_stack const& operator[](int index) const
	{
		return *m_stacks[index];
	}

protected:
	virtual void post_change();

private:
	char                            m_unknown_8[8];
	t_counted_ptr<t_creature_stack> m_stacks[k_size]; // an empty place holds an empty stack
	char                            m_unknown_2c[0x1c];
};

#endif
