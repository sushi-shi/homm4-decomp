// A text of the game. It starts as the name of the text, and the table of the texts replaces the
// name when it is first used.
#ifndef EXTERNAL_STRING_H
#define EXTERNAL_STRING_H

#include <list>
#include <string>

#include "shared_ptr.h"

class t_string_table;

class t_external_string
{
public:
	t_external_string(std::string const& name);
#ifdef _DEBUG
	~t_external_string();
#endif

	// Loads the texts of the whole program and returns how many of them no table has. Only the debug
	// build has a body for it.
	static int load_all();

	static void add_table(t_string_table const& table);

	char const* c_str() const
	{
		return get().c_str();
	}
	std::string const& get() const
	{
		if (!m_is_loaded)
			const_cast<t_external_string*>(this)->load_string();
		return m_text;
	}
	// False if no table has the text.
	bool is_found() const
	{
		if (!m_is_loaded)
			const_cast<t_external_string*>(this)->load_string();
		return m_is_found;
	}
	operator std::string const&() const
	{
		return get();
	}

private:
	typedef std::list<t_external_string*> t_list;

	// The debug build keeps a list of all texts.
	//
	// Chosen for the match, not proven: Complete declares it and load_all too.
	//
	// Evidence: Complete has no variable for the list, so it has neither body. The Chinese edition's
	// two functions with tables of skills ask for 7, 8 or 32 names more in front, and these
	// declarations are 7.
	static t_shared_ptr<t_list> get_list();
	void load_string();

	std::string m_text;
	bool        m_is_loaded;
	bool        m_is_found;
#ifdef _DEBUG
	t_shared_ptr<t_list> m_list; // shared: it lives as long as a text does
#endif
};

extern t_external_string const k_text_open_failure;
extern t_external_string const k_text_read_failed;

#endif
