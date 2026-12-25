// The objects that give each creature of an army more luck or morale until its next battle.
//
// Evidence: every function of the classes; the function tables show which of them are virtual.
#ifndef LUCK_OBJECT_H
#define LUCK_OBJECT_H

#include "stationary_adventure_object.h"

class t_basic_dialog;
class t_creature_stack;

class t_luck_object : public t_stationary_adventure_object
{
public:
	t_luck_object(t_stationary_adventure_object const& object, int bonus);

	bool visited(t_army const* army) const; // every creature of the army has the bonus

	virtual void        activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame);
	virtual float       ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual std::string get_balloon_help() const;
	virtual int         get_version() const;
	virtual bool        read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual void        right_click(t_mouse_event const& event, t_adventure_frame* frame);
	virtual bool        write(std::streambuf& stream) const;

protected:
	virtual void add_bonus(t_creature_stack& creature);
	virtual void add_icons(t_basic_dialog* dialog);

	int m_bonus;
}; // SIZE(t_luck_object, 0x5c)

class t_morale_object : public t_luck_object
{
public:
	t_morale_object(t_stationary_adventure_object const& object, int bonus)
		: t_luck_object(object, bonus)
	{
	}

	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;

protected:
	virtual void add_bonus(t_creature_stack& creature);
	virtual void add_icons(t_basic_dialog* dialog);
}; // SIZE(t_morale_object, 0x5c)

// Gives both.
class t_adv_blattner_stone : public t_luck_object
{
public:
	t_adv_blattner_stone(t_stationary_adventure_object const& object)
		: t_luck_object(object, 1)
	{
	}

	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;

protected:
	virtual void add_bonus(t_creature_stack& creature);
	virtual void add_icons(t_basic_dialog* dialog);
}; // SIZE(t_adv_blattner_stone, 0x5c)

// Gives one of the two, by chance.
class t_adv_idol_of_fortune : public t_luck_object
{
public:
	t_adv_idol_of_fortune(t_stationary_adventure_object const& object)
		: t_luck_object(object, 1)
	{
	}

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;

protected:
	virtual void add_bonus(t_creature_stack& creature);
	virtual void add_icons(t_basic_dialog* dialog);

	bool m_gives_luck; // to the present visitor
}; // SIZE(t_adv_idol_of_fortune, 0x60)

#endif
