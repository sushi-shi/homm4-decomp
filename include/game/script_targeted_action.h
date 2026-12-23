// An action with a target: which hero, army, stack or player it is for.
#ifndef SCRIPT_TARGETED_ACTION_H
#define SCRIPT_TARGETED_ACTION_H

#include "abstract_script_action.h"
#include "script_target_type.h"
#include "streambuf_operators.h"

template <class t_target>
class t_script_targeted_action : public t_abstract_script_action
{
public:
	t_script_targeted_action();

	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	t_target get_target() const;

private:
	t_target m_target;
};

template <class t_target>
inline t_script_targeted_action<t_target>::t_script_targeted_action()
	: m_target(t_target())
{
}

template <class t_target>
inline bool t_script_targeted_action<t_target>::read(std::streambuf& stream, int version)
{
	m_target = get<t_target>(stream);
	return true;
}

template <class t_target>
inline bool t_script_targeted_action<t_target>::read_from_map(std::streambuf& stream, int version)
{
	return read_script_target_from_map(stream, version, m_target);
}

template <class t_target>
inline bool t_script_targeted_action<t_target>::write(std::streambuf& stream) const
{
	if (!t_abstract_script_action::write(stream))
		return false;
	put(stream, m_target);
	return true;
}

template <class t_target>
inline t_target t_script_targeted_action<t_target>::get_target() const
{
	return m_target;
}

#endif
