#include "precompiled.h"

#include "editor_script_action_io.h"

#include "editor_script_action.h"
#include "editor_script_expression.h"
#include "streambuf_operators.h"

namespace
{
	i32 const k_version = 2;

	template <class t_type>
	std::unique_ptr<t_type> read_with_version(std::streambuf& stream)
	{
		i32 version;

		try
		{
			version = get<u16>(stream);
			if (version < 0 || version > k_version)
				return std::unique_ptr<t_type>();
		}
		catch (t_streambuf_read_failure const&)
		{
			return std::unique_ptr<t_type>();
		}
		return t_type::read(stream, version);
	}

	template <class t_type>
	bool write_with_version(std::streambuf& stream, t_type const& object)
	{
		try
		{
			put<u16>(stream, k_version);
		}
		catch (t_streambuf_write_failure const&)
		{
			return false;
		}
		return object.write(stream);
	}
}

std::unique_ptr<t_editor_script_action> read_script_action(std::streambuf& stream)
{
	return read_with_version<t_editor_script_action>(stream);
}

bool write_script_action(std::streambuf& stream, t_editor_script_action const& action)
{
	return write_with_version(stream, action);
}

std::unique_ptr<t_editor_script_boolean_expression> read_script_boolean_expression(std::streambuf& stream)
{
	return read_with_version<t_editor_script_boolean_expression>(stream);
}

bool write_script_boolean_expression(std::streambuf& stream, t_editor_script_boolean_expression const& expression)
{
	return write_with_version(stream, expression);
}
