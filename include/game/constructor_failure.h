// The exception of a constructor that cannot make its object. The type of the object
// is part of its own type.
#ifndef CONSTRUCTOR_FAILURE_H
#define CONSTRUCTOR_FAILURE_H

#include <stdexcept>
#include <string>

#ifdef _DEBUG
#include <typeinfo>

#include "format_string.h"
#endif

template <class t_type, class t_base = std::runtime_error>
class t_constructor_failure : public t_base
{
public:
	t_constructor_failure()
		: t_base(build_msg())
	{
	}
	t_constructor_failure(std::string const& reason)
		: t_base(build_msg(reason))
	{
	}

private:
	static std::string build_msg();
	static std::string build_msg(std::string const& reason);
};

template <class t_type, class t_base>
inline std::string t_constructor_failure<t_type, t_base>::build_msg()
{
#ifdef _DEBUG
	return build_msg(std::string());
#else
	return std::string();
#endif
}

// The debug build names the class in the text. The texts are ours.
template <class t_type, class t_base>
inline std::string t_constructor_failure<t_type, t_base>::build_msg(std::string const& reason)
{
#ifdef _DEBUG
	if (reason.size() == 0)
		return format_string("The constructor of %s failed.", typeid(t_type).name());
	return format_string("The constructor of %s failed: %s", typeid(t_type).name(), reason.c_str());
#else
	return reason;
#endif
}

#endif
