#include "stdafx.h"

#include "editor_script_action_io.h"

#include "editor_script_action.h"
#include "editor_script_expression.h"
#include "streambuf_operators.h"

namespace
{
	int const k_version = 2;

	template <class t_type>
	std::auto_ptr<t_type> read_with_version(std::streambuf& stream)
	{
		int version;

		try
		{
			version = get<unsigned short>(stream);
			if (version < 0 || version > k_version)
				return std::auto_ptr<t_type>(NULL);
		}
		catch (t_streambuf_read_failure const&)
		{
			return std::auto_ptr<t_type>(NULL);
		}
		return t_type::read(stream, version);
	}

	template <class t_type>
	bool write_with_version(std::streambuf& stream, t_type const& object)
	{
		try
		{
			put<unsigned short>(stream, k_version);
		}
		catch (t_streambuf_write_failure const&)
		{
			return false;
		}
		return object.write(stream);
	}
}

VA(0x00598880, 0x16)
std::auto_ptr<t_editor_script_action> read_script_action(std::streambuf& stream)
{
	return read_with_version<t_editor_script_action>(stream);
}

VA(0x005988a0, 0x5)
bool write_script_action(std::streambuf& stream, t_editor_script_action const& action)
{
	return write_with_version(stream, action);
}

VA(0x005988b0, 0x16)
std::auto_ptr<t_editor_script_boolean_expression> read_script_boolean_expression(std::streambuf& stream)
{
	return read_with_version<t_editor_script_boolean_expression>(stream);
}

VA(0x005988d0, 0x5)
bool write_script_boolean_expression(std::streambuf& stream, t_editor_script_boolean_expression const& expression)
{
	return write_with_version(stream, expression);
}
