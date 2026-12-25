// The expressions that ask something about a player, whom their target chooses.
#ifndef SCRIPT_PLAYER_BOOLEAN_EXPRESSION_H
#define SCRIPT_PLAYER_BOOLEAN_EXPRESSION_H

#include <string>

#include "player_color.h"
#include "script_targeted_expression.h"
#include "town_type.h"

class t_script_player_boolean_expression : public t_script_targeted_boolean_expression<t_script_player_target>
{
public:
	virtual bool evaluate(t_expression_context_hero const& context) const;
	virtual bool evaluate(t_expression_context_town const& context) const;
	virtual bool evaluate(t_expression_context_object const& context) const;
	virtual bool evaluate(t_expression_context_army const& context) const;
	virtual bool evaluate(t_expression_context_global const& context) const;

protected:
	virtual bool do_evaluate(t_adventure_map const* map, t_player const* player) const = 0;
}; // SIZE(t_script_player_boolean_expression, 0xc)

class t_script_player_is_computer : public t_script_player_boolean_expression
{
protected:
	virtual bool do_evaluate(t_adventure_map const* map, t_player const* player) const;
}; // SIZE(t_script_player_is_computer, 0xc)

template <>
class t_script_boolean_expression<k_script_boolean_player_is_computer>
	: public t_script_boolean_expression_base<k_script_boolean_player_is_computer, t_script_player_is_computer>
{
};

class t_script_player_is_human : public t_script_player_boolean_expression
{
protected:
	virtual bool do_evaluate(t_adventure_map const* map, t_player const* player) const;
}; // SIZE(t_script_player_is_human, 0xc)

template <>
class t_script_boolean_expression<k_script_boolean_player_is_human>
	: public t_script_boolean_expression_base<k_script_boolean_player_is_human, t_script_player_is_human>
{
};

class t_script_player_is_eliminated : public t_script_player_boolean_expression
{
protected:
	virtual bool do_evaluate(t_adventure_map const* map, t_player const* player) const;
}; // SIZE(t_script_player_is_eliminated, 0xc)

template <>
class t_script_boolean_expression<k_script_boolean_player_is_eliminated>
	: public t_script_boolean_expression_base<k_script_boolean_player_is_eliminated, t_script_player_is_eliminated>
{
};

class t_script_player_is_alignment : public t_script_player_boolean_expression
{
public:
	t_script_player_is_alignment()
		: m_alignment(t_town_type())
	{
	}

	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	t_town_type get_alignment() const
	{
		return m_alignment;
	}

protected:
	virtual bool do_evaluate(t_adventure_map const* map, t_player const* player) const;

private:
	t_town_type m_alignment;
}; // SIZE(t_script_player_is_alignment, 0x10)

template <>
class t_script_boolean_expression<k_script_boolean_player_is_alignment>
	: public t_script_boolean_expression_base<k_script_boolean_player_is_alignment, t_script_player_is_alignment>
{
};

class t_script_player_is_color : public t_script_player_boolean_expression
{
public:
	t_script_player_is_color()
		: m_color(t_player_color())
	{
	}

	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	t_player_color get_color() const
	{
		return m_color;
	}

protected:
	virtual bool do_evaluate(t_adventure_map const* map, t_player const* player) const;

private:
	t_player_color m_color;
}; // SIZE(t_script_player_is_color, 0x10)

template <>
class t_script_boolean_expression<k_script_boolean_player_is_color>
	: public t_script_boolean_expression_base<k_script_boolean_player_is_color, t_script_player_is_color>
{
};

class t_script_player_owns_hero : public t_script_player_boolean_expression
{
public:
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

protected:
	virtual bool do_evaluate(t_adventure_map const* map, t_player const* player) const;

private:
	std::string m_hero_name;
}; // SIZE(t_script_player_owns_hero, 0x1c)

template <>
class t_script_boolean_expression<k_script_boolean_player_owns_hero>
	: public t_script_boolean_expression_base<k_script_boolean_player_owns_hero, t_script_player_owns_hero>
{
};

class t_script_player_owns_town : public t_script_player_boolean_expression
{
public:
	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

protected:
	virtual bool do_evaluate(t_adventure_map const* map, t_player const* player) const;

private:
	std::string m_town_name;
}; // SIZE(t_script_player_owns_town, 0x1c)

template <>
class t_script_boolean_expression<k_script_boolean_player_owns_town>
	: public t_script_boolean_expression_base<k_script_boolean_player_owns_town, t_script_player_owns_town>
{
};

#endif
