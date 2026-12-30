// A stack of creatures of one kind in an army on the editor's map.
#ifndef EDITOR_CREATURE_STACK_H
#define EDITOR_CREATURE_STACK_H

#include "fixed_ints.h"
#include "creature_type.h"
#include "editor_army_stack.h"

class t_editor_creature_stack : public t_editor_army_stack
{
public:
	t_editor_creature_stack()
		: m_creature_type(k_creature_none), m_quantity(0)
	{
	}
	t_editor_creature_stack(t_creature_type type, i32 quantity)
		: m_creature_type(type), m_quantity(quantity)
	{
	}

	virtual void                               accept(t_editor_army_stack_visitor& visitor);
	virtual void                               accept(t_editor_army_stack_visitor& visitor) const;
	virtual std::unique_ptr<t_editor_army_stack> clone() const;
	virtual void                               export_text(std::ostream& stream) const;
	virtual bool                               has_text() const;
	virtual void                               import_text(std::istream& stream);

	i32 get_quantity() const // 0: the game chooses the number
	{
		return m_quantity;
	}
	t_creature_type get_creature_type() const
	{
		return m_creature_type;
	}
	bool read(std::streambuf& stream);
	void set_quantity(i32 quantity)
	{
		m_quantity = quantity;
	}
	void set_creature_type(t_creature_type type)
	{
		m_creature_type = type;
	}
	bool write(std::streambuf& stream) const;

private:
	t_creature_type m_creature_type;
	i32             m_quantity;
};

#endif
