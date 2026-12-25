// The exception of a constructor that cannot make its object. The type of the object
// is part of its own type.
#ifndef CONSTRUCTOR_FAILURE_H
#define CONSTRUCTOR_FAILURE_H

#include <stdexcept>
#include <string>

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
	static std::string build_msg(std::string const& reason)
	{
		return reason;
	}
};

template <class t_type, class t_base>
inline std::string t_constructor_failure<t_type, t_base>::build_msg()
{
	return std::string();
}

#endif
