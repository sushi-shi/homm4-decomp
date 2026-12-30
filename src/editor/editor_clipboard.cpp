#include "precompiled.h"

#include "editor_clipboard.h"

#include <exception>
#include <sstream>
#include <string>

#include "dialogs/Desktop.h"
#include "editor_adv_object_io.h"
#include "expansion_version_visitor.h"
#include "streambuf_operators.h"

namespace
{
	char const k_format[] = "application/x-heroes4-campaign-editor-adventure-object";

	dialogs::Painter& clipboard()
	{
		return dialogs::Desktop::current().painter();
	}
}

bool editor::copy_to_clipboard(t_editor_adv_object const& object)
{
	if (!supports_object_clipboard())
		return false;

	try
	{
		std::stringbuf stream;

		put<i32>(stream, k_adv_object_version);
		if (!write_editor_adv_object(stream, object))
			return false;
		clipboard().setClipboardData(k_format, stream.str());
		return true;
	}
	catch (std::exception const&)
	{
	}
	return false;
}

std::unique_ptr<t_editor_adv_object> editor::paste_from_clipboard(t_adv_object_source source)
{
	if (!supports_object_clipboard())
		return nullptr;

	try
	{
		std::string data = clipboard().clipboardData(k_format);

		if (data.empty())
			return nullptr;

		std::stringbuf stream(data);
		i32 version = get<i32>(stream);
		auto object = read_editor_adv_object(stream, source, version);

		if (object == nullptr)
			return nullptr;

		t_expansion_version_visitor visitor;

		if (!visitor.is_supported(*object))
			return nullptr;
		return object;
	}
	catch (std::exception const&)
	{
		return nullptr;
	}
}

bool editor::can_paste_from_clipboard()
{
	static std::string known;
	static bool can_paste = false;

	if (!supports_object_clipboard())
		return false;
	if (auto data = clipboard().clipboardData(k_format); data != known)
	{
		can_paste = paste_from_clipboard(k_adv_object_source_paste_test) != nullptr;
		known = std::move(data);
	}
	return can_paste;
}
