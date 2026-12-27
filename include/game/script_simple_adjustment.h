// An action with a target and one number, which a file keeps as a t_number.
#ifndef SCRIPT_SIMPLE_ADJUSTMENT_H
#define SCRIPT_SIMPLE_ADJUSTMENT_H

#include "fixed_ints.h"
#include "script_targeted_action.h"

template <class t_target, class t_number>
class t_script_simple_adjustment_action : public t_script_targeted_action<t_target>
{
public:
	t_script_simple_adjustment_action();

	i32 get_adjustment() const;

	virtual bool read(std::streambuf& stream, i32 version);
	virtual bool read_from_map(std::streambuf& stream, i32 version);
	virtual bool write(std::streambuf& stream) const;

protected:
	i32 m_adjustment;
};

template <class t_target, class t_number>
inline t_script_simple_adjustment_action<t_target, t_number>::t_script_simple_adjustment_action()
	: m_adjustment(0)
{
}

// Retail bug: the types of the numbers have no sign, so a decrease of luck or morale loses it in a
// saved game. After loading, -1 is 255.
template <class t_target, class t_number>
inline bool t_script_simple_adjustment_action<t_target, t_number>::read(std::streambuf& stream, i32 version)
{
	if (!t_script_targeted_action<t_target>::read(stream, version))
		return false;
	m_adjustment = get<t_number>(stream);
	return true;
}

template <class t_target, class t_number>
inline bool t_script_simple_adjustment_action<t_target, t_number>::read_from_map(std::streambuf& stream, i32 version)
{
	if (!t_script_targeted_action<t_target>::read_from_map(stream, version))
		return false;
	m_adjustment = get<t_number>(stream);
	return true;
}

template <class t_target, class t_number>
inline bool t_script_simple_adjustment_action<t_target, t_number>::write(std::streambuf& stream) const
{
	if (!t_script_targeted_action<t_target>::write(stream))
		return false;
	put<t_number>(stream, m_adjustment);
	return true;
}

template <class t_target, class t_number>
inline i32 t_script_simple_adjustment_action<t_target, t_number>::get_adjustment() const
{
	return m_adjustment;
}

#endif
