// How much of a material a player has.
#ifndef SCRIPT_MATERIAL_QUANTITY_H
#define SCRIPT_MATERIAL_QUANTITY_H

#include "material.h"
#include "script_targeted_expression.h"

class t_script_material_quantity
	: public t_script_targeted_numeric_expression<t_script_player_target>
{
public:
	t_script_material_quantity()
		: m_material(t_material())
	{
	}

	virtual int  evaluate(t_expression_context_hero const& context) const;
	virtual int  evaluate(t_expression_context_town const& context) const;
	virtual int  evaluate(t_expression_context_object const& context) const;
	virtual int  evaluate(t_expression_context_army const& context) const;
	virtual int  evaluate(t_expression_context_global const& context) const;
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	t_material get_material() const
	{
		return m_material;
	}

private:
	t_material m_material;
}; // SIZE(t_script_material_quantity, 0x10)

template <>
class t_script_numeric_expression<k_script_numeric_material_quantity>
	: public t_script_numeric_expression_base<k_script_numeric_material_quantity, t_script_material_quantity>
{
};

#endif
