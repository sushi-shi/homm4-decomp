#include "stdafx.h"

#include "editor_linked_object.h"

#include "streambuf_operators.h"
#include "string_import_export.h"

namespace
{
	int const k_link_version = 0;
	int const k_version = 0;
}

VA(0x0057d870, 0x17)
t_editor_linked_object_no_town::t_editor_linked_object_no_town()
{
	reset();
}

VA(0x0057d890, 0x71)
bool t_editor_linked_object_no_town::read(std::streambuf& stream)
{
	int version = get<unsigned short>(stream);

	if (!read_link(stream, version))
		return false;
	if (m_link_type < 0 || m_link_type >= k_link_type_count || m_link_type == k_link_town)
		return false;
	return true;
}

VA(0x0057d910, 0x13d)
bool t_editor_linked_object_no_town::read_link(std::streambuf& stream, int version)
{
	if (version < 0 || version > k_link_version)
		return false;

	std::string keyword;

	if (!read_string16(stream, keyword))
		return false;
	m_link_type = ::get_link_type(keyword);
	switch (m_link_type)
	{
	case k_link_none:
	case k_link_town:
		m_linked_player = k_player_gray;
		break;
	case k_link_player:
		m_linked_player = t_player_color(get<unsigned char>(stream));
		break;
	}
	return true;
}

VA(0x0057da50, 0xf)
void t_editor_linked_object_no_town::reset()
{
	m_link_type = k_link_none;
	m_linked_player = k_player_gray;
}

VA(0x0057da60, 0x53)
bool t_editor_linked_object_no_town::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, k_link_version);
	if (!write_link(stream))
		return false;
	return true;
}

VA(0x0057dac0, 0x16a)
bool t_editor_linked_object_no_town::write_link(std::streambuf& stream) const
{
	if (!write_string16(stream, k_link_type_keyword[m_link_type]))
		return false;
	if (m_link_type == k_link_player)
		put<unsigned char>(stream, m_linked_player);
	return true;
}

VA(0x0057dc30, 0x16)
void t_editor_linked_object::export_text(std::ostream& stream) const
{
	if (!m_linked_town_name.empty())
		::export_text(stream, m_linked_town_name);
}

VA(0x0057dc50, 0xb)
bool t_editor_linked_object::has_text() const
{
	return !m_linked_town_name.empty();
}

VA(0x0057dc60, 0xf7)
void t_editor_linked_object::import_text(std::istream& stream)
{
	try
	{
		if (!m_linked_town_name.empty())
			::import_text(stream).swap(m_linked_town_name);
	}
	catch (t_import_text_error const&)
	{
		throw t_typed_import_text_error<t_editor_linked_object, t_import_text_error>();
	}
}

// Retail bug: a short link keyword leaves the previous link type in place.
// The town name is read or cleared according to that type even when read_link fails.
VA(0x0057ded0, 0x151)
bool t_editor_linked_object::read(std::streambuf& stream)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_version)
		return false;
	read_link(stream, k_link_version);
	if (get_link_type() == k_link_town)
	{
		if (!read_string16(stream, m_linked_town_name))
			return false;
	}
	else
		m_linked_town_name.erase();
	return true;
}

VA(0x0057e030, 0xb2)
bool t_editor_linked_object::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, k_version);
	if (!write_link(stream))
		return false;
	if (get_link_type() == k_link_town && !write_string16(stream, m_linked_town_name))
		return false;
	return true;
}
