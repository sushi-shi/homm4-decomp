#include "stdafx.h"

#include "dialog_template_data.h"

#include <algorithm>
#include <ctype.h>
#include <new>
#include <vector>

#include "constructor_failure.h"
#include "shared_ptr.h"

// Evidence: only the name t_dialog_template_data is the program's. The names of the
// functions, of the two structs of an unnamed namespace and of all members are ours, and so
// is the cut into helpers where the program has their code inside of a caller: read_binary,
// write_binary, align_pointer and the accessors of t_impl.
namespace
{
#pragma pack(push, 1)
	// These packed headers follow the private DLGTEMPLATEEX and
	// DLGITEMTEMPLATEEX layouts in MFC's AFXIMPL.H.
	struct t_dialog_template_ex
	{
		WORD  version;
		WORD  signature;
		DWORD help_id;
		DWORD extended_style;
		DWORD style;
		WORD  item_count;
		short x;
		short y;
		short width;
		short height;
	};

	// The header of a control of such a dialog.
	struct t_dialog_item_template_ex
	{
		DWORD help_id;
		DWORD extended_style;
		DWORD style;
		short x;
		short y;
		short width;
		short height;
		DWORD id;
	};
#pragma pack(pop)

	// The signature is the second word of a DIALOGEX header. An ordinal in
	// place of a menu, class or title starts with a marker of its own.
	enum
	{
		k_extended_signature = 0xFFFF,
		k_ordinal_marker = 0xFFFF
	};

	t_cached_ptr<t_string_table>& get_string_table();

	// The table itself, for reading.
	//
	// Evidence: get_string_table costs 42 for the inliner, so translate_text would copy a
	// direct call. Its call at 0x004d5f4d is left because it stands inside of another copied
	// function. The name is ours.
	inline t_string_table const& get_dialog_string_table()
	{
		t_cached_ptr<t_string_table> const& table = get_string_table();

		return *table;
	}

	inline void read_binary(BYTE const*& source, BYTE* buffer, unsigned int size)
	{
		memcpy(buffer, source, size);
		source += size;
	}

	template <class t_type>
	inline void read_binary(BYTE const*& source, t_type& value)
	{
		memcpy(&value, source, sizeof(t_type));
		source += sizeof(t_type);
	}

	template <class t_type>
	inline void write_binary(std::vector<BYTE>& buffer, t_type const& value)
	{
		buffer.resize(buffer.size() + sizeof(t_type));
		memcpy(buffer.end() - sizeof(t_type), &value, sizeof(t_type));
	}

	// Moves the pointer to the next multiple of the alignment behind the start.
	inline void align_pointer(BYTE const* start, BYTE const*& source, unsigned int alignment)
	{
		unsigned int offset = source - start + alignment - 1;

		offset -= offset % alignment;
		source = start + offset;
	}
}

// The text that the table has for a key: a text %key is looked up as table_name.key and then as
// key. A text without the sign stays, and %% in front stands for one sign.
VA(0x004d5e50, 0x2b6)
std::string translate_text(std::string const& text, std::string const& table_name)
{
	if (text.c_str()[0] != '%')
		return text;

	std::string key(text, 1, text.size() - 1);

	if (key[0] == '%')
		return key;

	static t_string_table const& table = get_dialog_string_table();

	t_string_table_const_iterator end = table.end();
	t_string_table_const_iterator result;

	// The qualified key is gone before the lookup in the common part of the table.
	//
	// Evidence: its destructor stands behind the first lookup. VC6 never copies a function that
	// returns an object and has a string of its own, so the lookup was no function either.
	{
		std::string name = table_name;

		name += '.';
		name += key;
		result = table.find(name);
	}

	if (result == end)
	{
		result = table.find(key);
		if (result == end)
			return text;
	}
	return result->second;
}

namespace
{
	// The table in which the keys of the dialogs are looked up.
	//
	// Evidence: translate_text calls it and set_dialog_string_table has it inside, so its body
	// stands between the two; its static stands among those of inline functions.
	VA(0x004d6400, 0x33)
	inline t_cached_ptr<t_string_table>& get_string_table()
	{
		static t_cached_ptr<t_string_table> table;

		return table;
	}

	// The dialog in the resources of the program, or NULL.
	//
	// Evidence: LINK met the three names of the resource functions in front of those of to_wide and
	// to_narrow, so an ordinary function in front of these two names them. The constructor at
	// 0x004d7180 has its body, where each failure jumps to the same throw. Its name is ours.
	BYTE const* load_dialog(UINT id)
	{
		HINSTANCE instance = AfxGetResourceHandle();

		if (instance == NULL)
			return NULL;

		HRSRC resource = FindResource(instance, MAKEINTRESOURCE(id), RT_DIALOG);

		if (resource == NULL)
			return NULL;

		HGLOBAL global = LoadResource(instance, resource);

		if (global == NULL)
			return NULL;
		return static_cast<BYTE const*>(LockResource(global));
	}

	// Reads a string of 16-bit characters that ends with a zero.
	VA(0x004d6450, 0xf8)
	std::wstring read_string(BYTE const*& source)
	{
		std::wstring result;

		while (true)
		{
			wchar_t character;

			read_binary(source, character);
			if (character == L'\0')
				break;
			result += character;
		}
		return result;
	}

	VA(0x004d6550, 0x1f4)
	void write_string(std::vector<BYTE>& buffer, std::wstring const& text)
	{
		buffer.reserve(buffer.size() + text.size() * sizeof(wchar_t) + sizeof(wchar_t));
		std::wstring::const_iterator end = text.end();

		for (std::wstring::const_iterator i = text.begin(); i != end; ++i)
			write_binary(buffer, *i);
		write_binary(buffer, L'\0');
	}

	// Fills the buffer with zeros up to the next multiple of the alignment.
	VA(0x004d6750, 0x217)
	void align(std::vector<BYTE>& buffer, unsigned int alignment)
	{
		unsigned int size = buffer.size();

		size += alignment - 1;
		size -= size % alignment;
		if (size != buffer.size())
			buffer.resize(size);
	}

	VA(0x004d6970, 0xf3)
	std::wstring to_wide(std::string const& text)
	{
		int                    length = MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, text.c_str(), text.size(), NULL, 0);
		t_owned_array<wchar_t> buffer(new wchar_t[length + 1]);

		MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, text.c_str(), text.size(), buffer.get(), length);
		buffer.get()[length] = L'\0';
		return buffer.get();
	}

	VA(0x004d6a70, 0xfb)
	std::string to_narrow(std::wstring const& text)
	{
		int                 length = WideCharToMultiByte(CP_ACP, 0, text.c_str(), text.size(), NULL, 0, NULL, NULL);
		t_owned_array<char> buffer(new char[length + 1]);

		WideCharToMultiByte(CP_ACP, 0, text.c_str(), text.size(), buffer.get(), length, NULL, NULL);
		buffer.get()[length] = '\0';
		return buffer.get();
	}

	// One control of the dialog.
	struct t_item
	{
		t_item(BYTE const*& source, bool extended);

		void write(std::vector<BYTE>& buffer, bool extended) const;

		union
		{
			DLGITEMTEMPLATE           plain;
			t_dialog_item_template_ex extended;
		}                 m_header;
		bool              m_class_is_string;
		WORD              m_class_ordinal;
		std::wstring      m_class_name;
		bool              m_text_is_string;
		WORD              m_text_ordinal;
		std::string       m_text;
		std::vector<BYTE> m_creation_data;
	};
}

VA(0x004d6b70, 0x2ae)
t_item::t_item(BYTE const*& source, bool extended)
{
	BYTE const* start = source;

	if (extended)
		read_binary(source, m_header.extended);
	else
		read_binary(source, m_header.plain);
	align_pointer(start, source, sizeof(WORD));

	WORD marker;

	read_binary(source, marker);
	if (marker == k_ordinal_marker)
	{
		m_class_is_string = false;
		read_binary(source, m_class_ordinal);
	}
	else
	{
		m_class_is_string = true;
		source -= sizeof(WORD);
		read_string(source).swap(m_class_name);
	}

	read_binary(source, marker);
	if (marker == k_ordinal_marker)
	{
		m_text_is_string = false;
		read_binary(source, m_text_ordinal);
	}
	else
	{
		m_text_is_string = true;
		source -= sizeof(WORD);
		to_narrow(read_string(source)).swap(m_text);
	}

	WORD size;

	read_binary(source, size);
	if (size == 0)
		write_binary(m_creation_data, WORD(0));
	else
	{
		m_creation_data.resize(size);
		source -= sizeof(WORD);
		read_binary(source, m_creation_data.begin(), size);
	}
}

VA(0x004d6e20, 0x35d)
void t_item::write(std::vector<BYTE>& buffer, bool extended) const
{
	if (extended)
		write_binary(buffer, m_header.extended);
	else
		write_binary(buffer, m_header.plain);
	align(buffer, sizeof(WORD));

	if (m_class_is_string)
		write_string(buffer, m_class_name);
	else
	{
		write_binary(buffer, WORD(k_ordinal_marker));
		write_binary(buffer, m_class_ordinal);
	}

	if (m_text_is_string)
		write_string(buffer, to_wide(m_text));
	else
	{
		write_binary(buffer, WORD(k_ordinal_marker));
		write_binary(buffer, m_text_ordinal);
	}

	buffer.reserve(buffer.size() + m_creation_data.size());
	std::copy(m_creation_data.begin(), m_creation_data.end(), std::back_inserter(buffer));
}

// A dialog in the resources:
//
//   header | menu | class | title | [font] || control || control || ...
//   control:   header | class | text | size | data
//
// A control begins at a multiple of four bytes (||). The menu, the class and the text of a control
// can be a text or a number:
//
//   +------+------+-----+------+          +------+--------+
//   | 'a'  | 'b'  | ... |  0   |          | FFFF | number |
//   +------+------+-----+------+          +------+--------+
//
// Letters and numbers have 16 bits. The font is only there with DS_SETFONT: its size, in an
// extended dialog also the weight and one word for italics and the character set, and its name. The
// size in front of the data of a control counts itself.
struct t_dialog_template_data::t_impl
{
	bool is_extended() const
	{
		return m_header.extended.signature == k_extended_signature;
	}
	int get_item_count() const
	{
		return is_extended() ? m_header.extended.item_count : m_header.plain.cdit;
	}
	bool has_font() const
	{
		return ((is_extended() ? m_header.extended.style : m_header.plain.style) & DS_SETFONT) != 0;
	}

	union
	{
		DLGTEMPLATE          plain;
		t_dialog_template_ex extended;
	}                                  m_header;
	bool                               m_menu_is_string;
	WORD                               m_menu_ordinal;
	std::wstring                       m_menu_name;
	bool                               m_class_is_string;
	WORD                               m_class_ordinal;
	std::wstring                       m_class_name;
	std::string                        m_title;
	WORD                               m_font_size;
	WORD                               m_font_weight;
	WORD                               m_font_italic_and_charset;
	std::wstring                       m_font_name;
	std::vector<t_shared_ptr<t_item> > m_items;
};

VA(0x004d7180, 0x427)
t_dialog_template_data::t_dialog_template_data(UINT id)
	: m_impl(new t_impl)
{
	BYTE const* start = load_dialog(id);

	if (start == NULL)
		throw t_constructor_failure<t_dialog_template_data>();

	t_impl&     impl = *m_impl;
	bool        extended = reinterpret_cast<t_dialog_template_ex const*>(start)->signature == k_extended_signature;
	BYTE const* source = start;

	if (extended)
		read_binary(source, impl.m_header.extended);
	else
		read_binary(source, impl.m_header.plain);
	align_pointer(start, source, sizeof(WORD));

	WORD marker;

	read_binary(source, marker);
	if (marker == k_ordinal_marker)
	{
		impl.m_menu_is_string = false;
		read_binary(source, impl.m_menu_ordinal);
	}
	else
	{
		impl.m_menu_is_string = true;
		source -= sizeof(WORD);
		read_string(source).swap(impl.m_menu_name);
	}

	read_binary(source, marker);
	if (marker == k_ordinal_marker)
	{
		impl.m_class_is_string = false;
		read_binary(source, impl.m_class_ordinal);
	}
	else
	{
		impl.m_class_is_string = true;
		source -= sizeof(WORD);
		read_string(source).swap(impl.m_class_name);
	}

	to_narrow(read_string(source)).swap(impl.m_title);

	if (impl.has_font())
	{
		read_binary(source, impl.m_font_size);
		if (extended)
		{
			read_binary(source, impl.m_font_weight);
			read_binary(source, impl.m_font_italic_and_charset);
		}
		else
		{
			impl.m_font_weight = 0;
			impl.m_font_italic_and_charset = 0;
		}
		read_string(source).swap(impl.m_font_name);
	}

	int count = impl.get_item_count();

	impl.m_items.reserve(count);
	for (; count > 0; count--)
	{
		align_pointer(start, source, sizeof(DWORD));
		impl.m_items.push_back(t_shared_ptr<t_item>(new t_item(source, extended)));
	}
}

VA(0x004d7740, 0x133)
t_dialog_template_data::~t_dialog_template_data()
{
}

// Chosen for the match, not proven: the braces around single statements.
//
// Evidence: omitting any one pair makes VC6 call t_impl::get_item_count
// where the editor reads the count from the dialog header.
VA(0x004d7880, 0x487)
void t_dialog_template_data::create_template(t_dialog_template& result) const
{
	t_impl const&     impl = *m_impl;
	bool              extended = impl.is_extended();
	std::vector<BYTE> buffer;

	if (extended)
	{
		write_binary(buffer, impl.m_header.extended);
	}
	else
	{
		write_binary(buffer, impl.m_header.plain);
	}
	align(buffer, sizeof(WORD));

	if (impl.m_menu_is_string)
	{
		write_string(buffer, impl.m_menu_name);
	}
	else
	{
		write_binary(buffer, WORD(k_ordinal_marker));
		write_binary(buffer, impl.m_menu_ordinal);
	}

	if (impl.m_class_is_string)
	{
		write_string(buffer, impl.m_class_name);
	}
	else
	{
		write_binary(buffer, WORD(k_ordinal_marker));
		write_binary(buffer, impl.m_class_ordinal);
	}

	write_string(buffer, to_wide(impl.m_title));

	if (impl.has_font())
	{
		write_binary(buffer, impl.m_font_size);
		if (extended)
		{
			write_binary(buffer, impl.m_font_weight);
			write_binary(buffer, impl.m_font_italic_and_charset);
		}
		write_string(buffer, impl.m_font_name);
	}

	int count = impl.get_item_count();

	for (int i = 0; i < count; i++)
	{
		align(buffer, sizeof(DWORD));
		impl.m_items[i]->write(buffer, extended);
	}

	void*             memory = malloc(buffer.size());
	t_dialog_template new_template(memory);

	if (memory == NULL)
	{
		throw std::bad_alloc();
	}

	memcpy(memory, buffer.begin(), buffer.size());
	result.swap(new_template);
}

VA(0x004d7d10, 0x6)
std::string const& t_dialog_template_data::get_title() const
{
	return m_impl->m_title;
}

VA(0x004d7d20, 0x141)
void t_dialog_template_data::set_item_text(int index, std::string const& text)
{
	m_impl->m_items[index]->m_text = text;
}

VA(0x004d7e70, 0x133)
void t_dialog_template_data::set_title(std::string const& title)
{
	m_impl->m_title = title;
}

// Chosen for the match, not proven: the count test inside the loop.
//
// Evidence: the two increments jump back to the same signed test at +0x2f.
VA(0x004d7fb0, 0x66)
int t_dialog_template_data::find_item(t_dialog_template_data const& data, int id)
{
	t_impl const& impl = *data.m_impl;
	bool          extended = impl.is_extended();
	int           count = data.get_item_count();

	for (int i = 0; true; i++)
	{
		if (i >= count)
			return k_no_item;
		if (extended)
		{
			if (impl.m_items[i]->m_header.extended.id == id)
				return i;
		}
		else
		{
			if (impl.m_items[i]->m_header.plain.id == id)
				return i;
		}
	}
}

int t_dialog_template_data::get_item_count() const
{
	return m_impl->get_item_count();
}

std::string const& t_dialog_template_data::get_item_text(int index) const
{
	return m_impl->m_items[index]->m_text;
}

bool t_dialog_template_data::item_has_text(int index) const
{
	return m_impl->m_items[index]->m_text_is_string;
}

VA(0x004d8020, 0x118)
void set_dialog_string_table(t_cached_ptr<t_string_table> table)
{
	get_string_table() = table;
}

VA(0x004d8140, 0x1fd)
void translate(t_dialog_template_data& data, std::string const& table_name)
{
	data.set_title(translate_text(data.get_title(), table_name));

	int count = data.get_item_count();

	for (int i = 0; i < count; i++)
	{
		if (data.item_has_text(i))
		{
			std::string const& text = data.get_item_text(i);

			data.set_item_text(i, translate_text(text, table_name));
		}
	}
}

VA(0x004d8340, 0x1d9)
void create_dialog_template(UINT id, std::string const& table_name, t_dialog_template& result)
{
	t_dialog_template_data data(id);

	translate(data, table_name);
	data.create_template(result);
}

// The place of the first letter or digit with an ampersand in front, or npos.
//
// Chosen for the match, not proven: this helper and the character local.
//
// Evidence: splitting the assignment from the loop test changes 0x004d8520.
static std::string::size_type find_mnemonic(std::string const& text)
{
	std::string::size_type size = text.size();
	std::string::size_type pos = 0;

	while ((pos = text.find('&', pos)) != std::string::npos)
	{
		if (pos == size - 1)
			break;

		pos++;

		char character = text[pos];

		if (isalnum(character))
			return pos;
	}
	return std::string::npos;
}

VA(0x004d8520, 0x1e2)
t_vector_set<char> get_mnemonics(t_dialog_template_data const& data)
{
	t_vector_set<char> result;
	int                count = data.get_item_count();

	for (int i = 0; i < count; i++)
	{
		if (data.item_has_text(i))
		{
			std::string const&     text = data.get_item_text(i);
			std::string::size_type pos = find_mnemonic(text);

			if (pos != std::string::npos)
				result.insert(toupper(text[pos]));
		}
	}
	return result;
}

// Chosen for the match, not proven: the end test inside the loop.
//
// Evidence: moving it to the loop header changes the search, as does
// keeping the capital letter for insertion instead of looking it up twice.
VA(0x004d8710, 0x2ce)
std::string add_mnemonic(std::string const& text, t_vector_set<char>& used)
{
	std::string::size_type size = text.size();
	std::string::size_type i;

	for (i = 0; true; i++)
	{
		if (i >= size)
			return text;

		char character = toupper(text[i]);

		if (isalnum(character) && used.find(character) == used.end())
			break;
	}

	used.insert(toupper(text[i]));

	std::string result;

	result.reserve(size + 1);
	result.append(text, 0, i);
	result += '&';
	result.append(text, i, size - i);
	return result;
}
