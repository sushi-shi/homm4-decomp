// Expressions whose operands are values, targets or names stored in the map.
//
// Evidence: the expression types and their bases come from the editor's type information.
// The constructors, comparisons and stream operations establish the order of the fields.
#ifndef EDITOR_SCRIPT_EXPRESSION_VALUES_H
#define EDITOR_SCRIPT_EXPRESSION_VALUES_H

#include "creature_type.h"
#include "editor_artifact.h"
#include "editor_script_expression_subtypes.h"
#include "editor_script_simple_boolean_expression.h"
#include "material.h"
#include "skill.h"
#include "town_type.h"

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_day>
{
	typedef t_editor_script_simple_numeric_expression<k_script_numeric_day> t_class;
};

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_day_of_week>
{
	typedef t_editor_script_simple_numeric_expression<k_script_numeric_day_of_week> t_class;
};

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_month>
{
	typedef t_editor_script_simple_numeric_expression<k_script_numeric_month> t_class;
};

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_week>
{
	typedef t_editor_script_simple_numeric_expression<k_script_numeric_week> t_class;
};

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_week_of_month>
{
	typedef t_editor_script_simple_numeric_expression<k_script_numeric_week_of_month> t_class;
};

std::string get_description(t_editor_script_numeric_expression const& expression);

template <t_script_numeric_expression_type t_type>
class t_editor_script_simple_numeric_expression : public t_editor_script_numeric_expression_subtype_base<t_type>
{
public:
	t_editor_script_simple_numeric_expression();
	t_editor_script_simple_numeric_expression(std::streambuf& stream, int version);

protected:
	virtual bool write_data(std::streambuf& stream) const;
}; // SIZE(t_editor_script_simple_numeric_expression, 0x4)

template <t_script_numeric_expression_type t_type>
t_editor_script_simple_numeric_expression<t_type>::t_editor_script_simple_numeric_expression()
{
}

template <t_script_numeric_expression_type t_type>
t_editor_script_simple_numeric_expression<t_type>::t_editor_script_simple_numeric_expression(std::streambuf& stream,
                                                                                             int version)
{
}

template <t_script_numeric_expression_type t_type>
bool t_editor_script_simple_numeric_expression<t_type>::write_data(std::streambuf& stream) const
{
	return true;
}

template <t_script_numeric_expression_type t_type>
inline bool operator==(t_editor_script_simple_numeric_expression<t_type> const& left,
                       t_editor_script_simple_numeric_expression<t_type> const& right)
{
	return true;
}

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_hero_experience_level>
{
	typedef t_editor_script_targeted_numeric_expression<k_script_numeric_hero_experience_level, t_script_hero_target> t_class;
};

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_player_number>
{
	typedef t_editor_script_targeted_numeric_expression<k_script_numeric_player_number, t_script_player_target> t_class;
};

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_total_creatures_in_army>
{
	typedef t_editor_script_targeted_numeric_expression<k_script_numeric_total_creatures_in_army, t_script_army_target> t_class;
};

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_total_heroes_in_army>
{
	typedef t_editor_script_targeted_numeric_expression<k_script_numeric_total_heroes_in_army, t_script_army_target> t_class;
};

std::string get_description(t_editor_script_targeted_numeric_expression<k_script_numeric_hero_experience_level, t_script_hero_target> const& expression);
std::string get_description(t_editor_script_targeted_numeric_expression<k_script_numeric_player_number, t_script_player_target> const& expression);
std::string get_description(t_editor_script_targeted_numeric_expression<k_script_numeric_total_creatures_in_army, t_script_army_target> const& expression);
std::string get_description(t_editor_script_targeted_numeric_expression<k_script_numeric_total_heroes_in_army, t_script_army_target> const& expression);

template <t_script_numeric_expression_type t_type, class t_target>
class t_editor_script_targeted_numeric_expression : public t_editor_script_numeric_expression_subtype_base<t_type>
{
public:
	t_editor_script_targeted_numeric_expression(t_target target);
	t_editor_script_targeted_numeric_expression(std::streambuf& stream, int version);
	t_target get_target() const
	{
		return m_target;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	t_target m_target;
}; // SIZE(t_editor_script_targeted_numeric_expression, 0x8)

template <t_script_numeric_expression_type t_type, class t_target>
t_editor_script_targeted_numeric_expression<t_type, t_target>::t_editor_script_targeted_numeric_expression(t_target target)
	: m_target(target)
{
}

template <t_script_numeric_expression_type t_type, class t_target>
bool t_editor_script_targeted_numeric_expression<t_type, t_target>::write_data(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, get_target());
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

template <t_script_numeric_expression_type t_type, class t_target>
t_editor_script_targeted_numeric_expression<t_type, t_target>::t_editor_script_targeted_numeric_expression(std::streambuf& stream, int version)
{
	try
	{
		if (!read_script_target_from_map(stream, version, m_target))
			throw t_failed_to_read_expression();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_expression();
	}
}

template <t_script_numeric_expression_type t_type, class t_target>
inline bool operator==(t_editor_script_targeted_numeric_expression<t_type, t_target> const& left,
                       t_editor_script_targeted_numeric_expression<t_type, t_target> const& right)
{
	return left.get_target() == right.get_target();
}

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_literal>
{
	typedef t_editor_script_numeric_literal t_class;
};

std::string get_description(t_editor_script_numeric_literal const& expression);

class t_editor_script_numeric_literal : public t_editor_script_numeric_expression_subtype_base<k_script_numeric_literal>
{
public:
	t_editor_script_numeric_literal(int value)
		: m_value(value)
	{
	}
	t_editor_script_numeric_literal(std::streambuf& stream, int version);
	int get_value() const
	{
		return m_value;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	int m_value;
}; // SIZE(t_editor_script_numeric_literal, 0x8)

inline bool operator==(t_editor_script_numeric_literal const& left, t_editor_script_numeric_literal const& right)
{
	return left.get_value() == right.get_value();
}

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_random>
{
	typedef t_editor_script_random_number t_class;
};

std::string get_description(t_editor_script_random_number const& expression);

class t_editor_script_random_number : public t_editor_script_numeric_expression_subtype_base<k_script_numeric_random>
{
public:
	t_editor_script_random_number(int min_value, int max_value)
		: m_min_value(min_value), m_max_value(max_value)
	{
	}
	t_editor_script_random_number(std::streambuf& stream, int version);
	int get_min_value() const
	{
		return m_min_value;
	}
	int get_max_value() const
	{
		return m_max_value;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	int m_min_value;
	int m_max_value;
}; // SIZE(t_editor_script_random_number, 0xc)

inline bool operator==(t_editor_script_random_number const& left, t_editor_script_random_number const& right)
{
	return left.get_min_value() == right.get_min_value() && left.get_max_value() == right.get_max_value();
}

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_creatures_in_army>
{
	typedef t_editor_script_creatures_in_army t_class;
};

std::string get_description(t_editor_script_creatures_in_army const& expression);

class t_editor_script_creatures_in_army : public t_editor_script_numeric_expression_subtype_base<k_script_numeric_creatures_in_army>
{
public:
	t_editor_script_creatures_in_army(t_script_army_target target, t_creature_type creature_type)
		: m_target(target), m_creature_type(creature_type)
	{
	}
	t_editor_script_creatures_in_army(std::streambuf& stream, int version);
	t_script_army_target get_target() const
	{
		return m_target;
	}
	t_creature_type get_creature_type() const
	{
		return m_creature_type;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	t_script_army_target m_target;
	t_creature_type      m_creature_type;
}; // SIZE(t_editor_script_creatures_in_army, 0xc)

inline bool operator==(t_editor_script_creatures_in_army const& left, t_editor_script_creatures_in_army const& right)
{
	return left.get_target() == right.get_target() && left.get_creature_type() == right.get_creature_type();
}

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_hero_skill_mastery>
{
	typedef t_editor_script_hero_skill_mastery t_class;
};

std::string get_description(t_editor_script_hero_skill_mastery const& expression);

class t_editor_script_hero_skill_mastery : public t_editor_script_numeric_expression_subtype_base<k_script_numeric_hero_skill_mastery>
{
public:
	t_editor_script_hero_skill_mastery(t_script_hero_target target, t_skill_type skill_type)
		: m_target(target), m_skill_type(skill_type)
	{
	}
	t_editor_script_hero_skill_mastery(std::streambuf& stream, int version);
	t_script_hero_target get_target() const
	{
		return m_target;
	}
	t_skill_type get_skill_type() const
	{
		return m_skill_type;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	t_script_hero_target m_target;
	t_skill_type         m_skill_type;
}; // SIZE(t_editor_script_hero_skill_mastery, 0xc)

inline bool operator==(t_editor_script_hero_skill_mastery const& left, t_editor_script_hero_skill_mastery const& right)
{
	return left.get_target() == right.get_target() && left.get_skill_type() == right.get_skill_type();
}

template <>
struct t_editor_script_numeric_expression_class<k_script_numeric_material_quantity>
{
	typedef t_editor_script_material_quantity t_class;
};

std::string get_description(t_editor_script_material_quantity const& expression);

class t_editor_script_material_quantity : public t_editor_script_numeric_expression_subtype_base<k_script_numeric_material_quantity>
{
public:
	t_editor_script_material_quantity(t_script_player_target target, t_material material)
		: m_target(target), m_material(material)
	{
	}
	t_editor_script_material_quantity(std::streambuf& stream, int version);
	t_script_player_target get_target() const
	{
		return m_target;
	}
	t_material get_material() const
	{
		return m_material;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	t_script_player_target m_target;
	t_material             m_material;
}; // SIZE(t_editor_script_material_quantity, 0xc)

inline bool operator==(t_editor_script_material_quantity const& left, t_editor_script_material_quantity const& right)
{
	return left.get_target() == right.get_target() && left.get_material() == right.get_material();
}

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_can_give_skill>
{
	typedef t_editor_script_can_give_skill t_class;
};

std::string get_description(t_editor_script_can_give_skill const& expression);

class t_editor_script_can_give_skill : public t_editor_script_boolean_expression_subtype_base<k_script_boolean_can_give_skill>
{
public:
	t_editor_script_can_give_skill(t_script_hero_target target, t_skill_type skill_type, t_skill_mastery mastery)
		: m_target(target), m_skill_type(skill_type), m_mastery(mastery)
	{
	}
	t_editor_script_can_give_skill(std::streambuf& stream, int version);
	t_script_hero_target get_target() const
	{
		return m_target;
	}
	t_skill_type get_skill_type() const
	{
		return m_skill_type;
	}
	t_skill_mastery get_mastery() const
	{
		return m_mastery;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	t_script_hero_target m_target;
	t_skill_type         m_skill_type;
	t_skill_mastery      m_mastery;
}; // SIZE(t_editor_script_can_give_skill, 0x10)

inline bool operator==(t_editor_script_can_give_skill const& left, t_editor_script_can_give_skill const& right)
{
	return left.get_target() == right.get_target() && left.get_skill_type() == right.get_skill_type() && left.get_mastery() == right.get_mastery();
}

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_player_is_color>
{
	typedef t_editor_script_player_is_color t_class;
};

std::string get_description(t_editor_script_player_is_color const& expression);

class t_editor_script_player_is_color : public t_editor_script_boolean_expression_subtype_base<k_script_boolean_player_is_color>
{
public:
	t_editor_script_player_is_color(t_script_player_target target, t_player_color color)
		: m_target(target), m_color(color)
	{
	}
	t_editor_script_player_is_color(std::streambuf& stream, int version);
	t_script_player_target get_target() const
	{
		return m_target;
	}
	t_player_color get_color() const
	{
		return m_color;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	t_script_player_target m_target;
	t_player_color         m_color;
}; // SIZE(t_editor_script_player_is_color, 0xc)

inline bool operator==(t_editor_script_player_is_color const& left, t_editor_script_player_is_color const& right)
{
	return left.get_target() == right.get_target() && left.get_color() == right.get_color();
}

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_player_owns_town>
{
	typedef t_editor_script_player_owns_town t_class;
};

std::string get_description(t_editor_script_player_owns_town const& expression);

class t_editor_script_player_owns_town : public t_editor_script_boolean_expression_subtype_base<k_script_boolean_player_owns_town>
{
public:
	t_editor_script_player_owns_town(t_script_player_target target, std::string const& town_name)
		: m_target(target), m_town_name(town_name)
	{
	}
	t_editor_script_player_owns_town(std::streambuf& stream, int version);
	t_script_player_target get_target() const
	{
		return m_target;
	}
	std::string const& get_town_name() const
	{
		return m_town_name;
	}
	virtual void export_text(std::ostream& stream) const;
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	t_script_player_target m_target;
	std::string            m_town_name;
}; // SIZE(t_editor_script_player_owns_town, 0x18)

inline bool operator==(t_editor_script_player_owns_town const& left, t_editor_script_player_owns_town const& right)
{
	return left.get_target() == right.get_target() && left.get_town_name() == right.get_town_name();
}

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_player_is_computer>
{
	typedef t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_computer> t_class;
};

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_player_is_eliminated>
{
	typedef t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_eliminated> t_class;
};

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_player_is_human>
{
	typedef t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_human> t_class;
};

std::string get_description(t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_computer> const& expression);
std::string get_description(t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_eliminated> const& expression);
std::string get_description(t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_human> const& expression);

template <t_script_boolean_expression_type t_type>
class t_editor_script_simple_player_boolean_expression : public t_editor_script_boolean_expression_subtype_base<t_type>
{
public:
	t_editor_script_simple_player_boolean_expression(t_script_player_target target);
	t_editor_script_simple_player_boolean_expression(std::streambuf& stream, int version);
	t_script_player_target get_target() const
	{
		return m_target;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	t_script_player_target m_target;
}; // SIZE(t_editor_script_simple_player_boolean_expression, 0x8)

template <t_script_boolean_expression_type t_type>
t_editor_script_simple_player_boolean_expression<t_type>::t_editor_script_simple_player_boolean_expression(t_script_player_target target)
	: m_target(target)
{
}

template <t_script_boolean_expression_type t_type>
t_editor_script_simple_player_boolean_expression<t_type>::t_editor_script_simple_player_boolean_expression(std::streambuf& stream, int version)
{
	try
	{
		if (!read_script_target_from_map(stream, version, m_target))
			throw t_failed_to_read_expression();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_expression();
	}
}

template <t_script_boolean_expression_type t_type>
bool t_editor_script_simple_player_boolean_expression<t_type>::write_data(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, get_target());
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

template <t_script_boolean_expression_type t_type>
inline bool operator==(t_editor_script_simple_player_boolean_expression<t_type> const& left,
                       t_editor_script_simple_player_boolean_expression<t_type> const& right)
{
	return left.get_target() == right.get_target();
}

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_hero_is_dead>
{
	typedef t_editor_script_specific_hero_boolean_expression<k_script_boolean_hero_is_dead> t_class;
};

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_hero_is_imprisoned>
{
	typedef t_editor_script_specific_hero_boolean_expression<k_script_boolean_hero_is_imprisoned> t_class;
};

std::string get_description(t_editor_script_specific_hero_boolean_expression<k_script_boolean_hero_is_dead> const& expression);
std::string get_description(t_editor_script_specific_hero_boolean_expression<k_script_boolean_hero_is_imprisoned> const& expression);

template <t_script_boolean_expression_type t_type>
class t_editor_script_specific_hero_boolean_expression : public t_editor_script_boolean_expression_subtype_base<t_type>
{
public:
	t_editor_script_specific_hero_boolean_expression(std::string const& hero_name);
	t_editor_script_specific_hero_boolean_expression(std::streambuf& stream, int version);
	std::string const& get_hero_name() const
	{
		return m_hero_name;
	}
	virtual void export_text(std::ostream& stream) const;
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	std::string m_hero_name;
}; // SIZE(t_editor_script_specific_hero_boolean_expression, 0x14)

template <t_script_boolean_expression_type t_type>
t_editor_script_specific_hero_boolean_expression<t_type>::t_editor_script_specific_hero_boolean_expression(std::string const& hero_name)
	: m_hero_name(hero_name)
{
}

template <t_script_boolean_expression_type t_type>
void t_editor_script_specific_hero_boolean_expression<t_type>::export_text(std::ostream& stream) const
{
	::export_text(stream, m_hero_name);
}

template <t_script_boolean_expression_type t_type>
bool t_editor_script_specific_hero_boolean_expression<t_type>::has_text() const
{
	return true;
}

template <t_script_boolean_expression_type t_type>
void t_editor_script_specific_hero_boolean_expression<t_type>::import_text(std::istream& stream)
{
	try
	{
		::import_text(stream).swap(m_hero_name);
	}
	catch (t_import_text_error const&)
	{
		typedef t_typed_import_text_error<t_editor_script_boolean_expression, t_import_text_error> t_base_error;

		throw t_typed_import_text_error<t_editor_script_specific_hero_boolean_expression, t_base_error>();
	}
}

template <t_script_boolean_expression_type t_type>
bool t_editor_script_specific_hero_boolean_expression<t_type>::write_data(std::streambuf& stream) const
{
	return write_string16(stream, m_hero_name);
}

template <t_script_boolean_expression_type t_type>
t_editor_script_specific_hero_boolean_expression<t_type>::t_editor_script_specific_hero_boolean_expression(std::streambuf& stream, int version)
{
	if (!read_string16(stream, m_hero_name) || m_hero_name.empty())
		throw t_failed_to_read_expression();
}

template <t_script_boolean_expression_type t_type>
inline bool operator==(t_editor_script_specific_hero_boolean_expression<t_type> const& left,
                       t_editor_script_specific_hero_boolean_expression<t_type> const& right)
{
	return left.get_hero_name() == right.get_hero_name();
}

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_army_has_hero>
{
	typedef t_editor_script_targeted_specific_hero_boolean_expression<k_script_boolean_army_has_hero, t_script_army_target> t_class;
};

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_player_owns_hero>
{
	typedef t_editor_script_targeted_specific_hero_boolean_expression<k_script_boolean_player_owns_hero, t_script_player_target> t_class;
};

std::string get_description(t_editor_script_targeted_specific_hero_boolean_expression<k_script_boolean_army_has_hero, t_script_army_target> const& expression);
std::string get_description(t_editor_script_targeted_specific_hero_boolean_expression<k_script_boolean_player_owns_hero, t_script_player_target> const& expression);

template <t_script_boolean_expression_type t_type, class t_target>
class t_editor_script_targeted_specific_hero_boolean_expression : public t_editor_script_boolean_expression_subtype_base<t_type>
{
public:
	typedef t_target t_target_type;

	t_editor_script_targeted_specific_hero_boolean_expression(t_target target, std::string const& hero_name);
	t_editor_script_targeted_specific_hero_boolean_expression(std::streambuf& stream, int version);
	t_target get_target() const
	{
		return m_target;
	}
	std::string const& get_hero_name() const
	{
		return m_hero_name;
	}
	virtual void export_text(std::ostream& stream) const;
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	t_target    m_target;
	std::string m_hero_name;
}; // SIZE(t_editor_script_targeted_specific_hero_boolean_expression, 0x18)

template <t_script_boolean_expression_type t_type, class t_target>
t_editor_script_targeted_specific_hero_boolean_expression<t_type, t_target>::t_editor_script_targeted_specific_hero_boolean_expression(t_target target,
                                                                                                                                       std::string const& hero_name)
	: m_target(target), m_hero_name(hero_name)
{
}

template <t_script_boolean_expression_type t_type, class t_target>
void t_editor_script_targeted_specific_hero_boolean_expression<t_type, t_target>::export_text(std::ostream& stream) const
{
	::export_text(stream, m_hero_name);
}

template <t_script_boolean_expression_type t_type, class t_target>
bool t_editor_script_targeted_specific_hero_boolean_expression<t_type, t_target>::has_text() const
{
	return true;
}

template <t_script_boolean_expression_type t_type, class t_target>
void t_editor_script_targeted_specific_hero_boolean_expression<t_type, t_target>::import_text(std::istream& stream)
{
	try
	{
		::import_text(stream).swap(m_hero_name);
	}
	catch (t_import_text_error const&)
	{
		typedef t_typed_import_text_error<t_editor_script_boolean_expression, t_import_text_error> t_base_error;

		throw t_typed_import_text_error<t_editor_script_targeted_specific_hero_boolean_expression, t_base_error>();
	}
}

template <t_script_boolean_expression_type t_type, class t_target>
bool t_editor_script_targeted_specific_hero_boolean_expression<t_type, t_target>::write_data(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, get_target());
		if (!write_string16(stream, m_hero_name))
			return false;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

template <t_script_boolean_expression_type t_type, class t_target>
t_editor_script_targeted_specific_hero_boolean_expression<t_type, t_target>::t_editor_script_targeted_specific_hero_boolean_expression(std::streambuf& stream, int version)
{
	try
	{
		if (!read_script_target_from_map(stream, version, m_target)
		    || !read_string16(stream, m_hero_name) || m_hero_name.empty())
			throw t_failed_to_read_expression();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_expression();
	}
}

template <t_script_boolean_expression_type t_type, class t_target>
inline bool operator==(t_editor_script_targeted_specific_hero_boolean_expression<t_type, t_target> const& left,
                       t_editor_script_targeted_specific_hero_boolean_expression<t_type, t_target> const& right)
{
	return left.get_target() == right.get_target() && left.get_hero_name() == right.get_hero_name();
}

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_army_has_alignment>
{
	typedef t_editor_script_targeted_alignment_boolean_expression<k_script_boolean_army_has_alignment, t_script_army_target> t_class;
};

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_player_is_alignment>
{
	typedef t_editor_script_targeted_alignment_boolean_expression<k_script_boolean_player_is_alignment, t_script_player_target> t_class;
};

std::string get_description(t_editor_script_targeted_alignment_boolean_expression<k_script_boolean_army_has_alignment, t_script_army_target> const& expression);
std::string get_description(t_editor_script_targeted_alignment_boolean_expression<k_script_boolean_player_is_alignment, t_script_player_target> const& expression);

template <t_script_boolean_expression_type t_type, class t_target>
class t_editor_script_targeted_alignment_boolean_expression : public t_editor_script_boolean_expression_subtype_base<t_type>
{
public:
	typedef t_target t_target_type;

	t_editor_script_targeted_alignment_boolean_expression(t_target target, t_town_type alignment);
	t_editor_script_targeted_alignment_boolean_expression(std::streambuf& stream, int version);
	t_target get_target() const
	{
		return m_target;
	}
	t_town_type get_alignment() const
	{
		return m_alignment;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	t_target    m_target;
	t_town_type m_alignment;
}; // SIZE(t_editor_script_targeted_alignment_boolean_expression, 0xc)

template <t_script_boolean_expression_type t_type, class t_target>
t_editor_script_targeted_alignment_boolean_expression<t_type, t_target>::t_editor_script_targeted_alignment_boolean_expression(t_target target,
                                                                                                                               t_town_type alignment)
	: m_target(target), m_alignment(alignment)
{
}

template <t_script_boolean_expression_type t_type, class t_target>
bool t_editor_script_targeted_alignment_boolean_expression<t_type, t_target>::write_data(std::streambuf& stream) const
{
	try
	{
		put<unsigned char>(stream, get_target());
		put<unsigned char>(stream, m_alignment);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

template <t_script_boolean_expression_type t_type, class t_target>
t_editor_script_targeted_alignment_boolean_expression<t_type, t_target>::t_editor_script_targeted_alignment_boolean_expression(std::streambuf& stream, int version)
{
	try
	{
		if (!read_script_target_from_map(stream, version, m_target))
			throw t_failed_to_read_expression();
		m_alignment = static_cast<t_town_type>(get<unsigned char>(stream));
		if (m_alignment < k_town_life || m_alignment >= k_town_type_count)
			throw t_failed_to_read_expression();
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_failed_to_read_expression();
	}
}

template <t_script_boolean_expression_type t_type, class t_target>
inline bool operator==(t_editor_script_targeted_alignment_boolean_expression<t_type, t_target> const& left,
                       t_editor_script_targeted_alignment_boolean_expression<t_type, t_target> const& right)
{
	return left.get_target() == right.get_target() && left.get_alignment() == right.get_alignment();
}

template <>
struct t_editor_script_boolean_expression_class<k_script_boolean_has_artifact>
{
	typedef t_editor_script_has_artifact t_class;
};

std::string get_description(t_editor_script_has_artifact const& expression);

class t_editor_script_has_artifact : public t_editor_script_boolean_expression_subtype_base<k_script_boolean_has_artifact>
{
public:
	t_editor_script_has_artifact(t_script_player_target target, std::auto_ptr<t_editor_artifact> artifact);
	t_editor_script_has_artifact(t_script_stack_target target, std::auto_ptr<t_editor_artifact> artifact);
	t_editor_script_has_artifact(t_editor_script_has_artifact const& other);
	t_editor_script_has_artifact(std::streambuf& stream, int version);

	bool is_player_target() const
	{
		return m_is_player_target;
	}
	t_script_player_target get_player_target() const
	{
		return m_target.player;
	}
	t_script_stack_target get_stack_target() const
	{
		return m_target.stack;
	}
	t_editor_artifact const& get_artifact() const
	{
		return *m_artifact;
	}

protected:
	virtual bool write_data(std::streambuf& stream) const;

private:
	union t_target
	{
		t_script_player_target player;
		t_script_stack_target  stack;
	};

	bool                           m_is_player_target;
	t_target                       m_target;
	t_owned_ptr<t_editor_artifact> m_artifact;
}; // SIZE(t_editor_script_has_artifact, 0x10)

inline t_editor_script_has_artifact::t_editor_script_has_artifact(t_script_player_target target,
                                                                  std::auto_ptr<t_editor_artifact> artifact)
	: m_is_player_target(true), m_artifact(artifact)
{
	m_target.player = target;
}

inline t_editor_script_has_artifact::t_editor_script_has_artifact(t_script_stack_target target,
                                                                  std::auto_ptr<t_editor_artifact> artifact)
	: m_is_player_target(false), m_artifact(artifact)
{
	m_target.stack = target;
}

inline t_editor_script_has_artifact::t_editor_script_has_artifact(t_editor_script_has_artifact const& other)
	: m_is_player_target(other.m_is_player_target), m_target(other.m_target), m_artifact(other.m_artifact->clone())
{
}

bool operator==(t_editor_script_has_artifact const& left, t_editor_script_has_artifact const& right);

#endif
