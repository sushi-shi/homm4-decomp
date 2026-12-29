// The texts of a map as a file for translators: every object writes its texts into it, one
// after the other, and reads them back in the same order.
#ifndef STRING_IMPORT_EXPORT_H
#define STRING_IMPORT_EXPORT_H

#include <iosfwd>
#include <stdexcept>
#include <string>

class t_import_text_error : public std::runtime_error
{
public:
	t_import_text_error(std::string const& text)
		: std::runtime_error(text)
	{
	}
};

// Names the object whose text could not be read, and through its base what that object belongs
// to.
template <class t_object, class t_base>
class t_typed_import_text_error : public t_base
{
public:
	t_typed_import_text_error(std::string const& text = std::string());
};

template <class t_object, class t_base>
t_typed_import_text_error<t_object, t_base>::t_typed_import_text_error(std::string const& text)
	: t_base(text)
{
}

void        export_text(std::ostream& stream, std::string const& text);
std::string import_text(std::istream& stream);

#endif
