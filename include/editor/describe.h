// describe(x, ...) is get_description(x, ...) for a class of the scripts.
//
// The base templates of the script classes call the function that belongs to the class. Standard C++ finds one that is
// declared behind the template only by the class of its argument, and only where it is called by its plain name. In the
// base templates a member has that name, so they call this.
#ifndef EDITOR_DESCRIBE_H
#define EDITOR_DESCRIBE_H

#include <string>

template <class t_subject, class... t_args>
std::string describe(t_subject const& subject, t_args const&... args)
{
	return get_description(subject, args...);
}

#endif
