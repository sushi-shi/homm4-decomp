#include "stdafx.h"

#include "editor_artifact.h"

#include "artifact_properties.h"
#include "campaign_editor_strings.h"
#include "replace_keywords.h"
#include "spell_properties.h"
#include "streambuf_operators.h"

// One class for each artifact, and a table of the functions that create them.
//
// Evidence: the type information has the classes. The table is filled by functions that call each
// other: 0x00564960 sets the artifacts 8 to 16 and calls 0x00564ef0, which sets 17 to 25. So one
// template sets an entry and calls itself for the next one. The names of the functions are ours.
namespace
{
	typedef std::auto_ptr<t_editor_artifact> (*t_create_function)();

	template <int t_type>
	class t_simple_artifact_impl : public t_editor_simple_artifact
	{
	public:
		virtual std::auto_ptr<t_editor_artifact> clone() const;
		virtual t_artifact_type get_type() const;
	};

	template <int t_type>
	std::auto_ptr<t_editor_artifact> t_simple_artifact_impl<t_type>::clone() const
	{
		return std::auto_ptr<t_editor_artifact>(new t_simple_artifact_impl(*this));
	}

	template <int t_type>
	t_artifact_type t_simple_artifact_impl<t_type>::get_type() const
	{
		return t_artifact_type(t_type);
	}

	template <int t_type>
	class t_spell_artifact_impl : public t_editor_spell_artifact
	{
	public:
		virtual std::auto_ptr<t_editor_artifact> clone() const;
		virtual t_artifact_type get_type() const;
	};

	template <int t_type>
	std::auto_ptr<t_editor_artifact> t_spell_artifact_impl<t_type>::clone() const
	{
		return std::auto_ptr<t_editor_artifact>(new t_spell_artifact_impl(*this));
	}

	template <int t_type>
	t_artifact_type t_spell_artifact_impl<t_type>::get_type() const
	{
		return t_artifact_type(t_type);
	}

	template <int t_type>
	struct t_artifact_impl
	{
		typedef t_simple_artifact_impl<t_type> t_class;
	};

	template <>
	struct t_artifact_impl<k_artifact_parchment>
	{
		typedef t_spell_artifact_impl<k_artifact_parchment> t_class;
	};

	template <>
	struct t_artifact_impl<k_artifact_scroll>
	{
		typedef t_spell_artifact_impl<k_artifact_scroll> t_class;
	};

	template <int t_index>
	struct t_artifact_creator
	{
		static std::auto_ptr<t_editor_artifact> create();
	};

	template <int t_index>
	std::auto_ptr<t_editor_artifact> t_artifact_creator<t_index>::create()
	{
		return std::auto_ptr<t_editor_artifact>(new t_artifact_impl<t_index>::t_class);
	}

	template <int t_index>
	struct t_table_initializer
	{
		static void initialize(t_create_function* table);
	};

	template <int t_index>
	void t_table_initializer<t_index>::initialize(t_create_function* table)
	{
		*table = &t_artifact_creator<t_index>::create;
		t_table_initializer<t_index + 1>::initialize(table + 1);
	}

	template <>
	struct t_table_initializer<k_artifact_type_count>
	{
		static void initialize(t_create_function* table)
		{
		}
	};
}

t_editor_artifact::t_editor_artifact()
{
}

VA(0x00563d20, 0xd)
void t_editor_artifact_visitor::visit(t_editor_simple_artifact& artifact)
{
	visit(static_cast<t_editor_simple_artifact const&>(artifact));
}

void t_editor_artifact_visitor::visit(t_editor_simple_artifact const& artifact)
{
}

VA(0x00563d30, 0xc)
void t_editor_artifact_visitor::visit(t_editor_spell_artifact& artifact)
{
	visit(static_cast<t_editor_spell_artifact const&>(artifact));
}

void t_editor_artifact_visitor::visit(t_editor_spell_artifact const& artifact)
{
}

void t_editor_simple_artifact::accept(t_editor_artifact_visitor& visitor)
{
	visitor.visit(*this);
}

void t_editor_simple_artifact::accept(t_editor_artifact_visitor& visitor) const
{
	visitor.visit(*this);
}

VA(0x00563d40, 0x25)
std::string t_editor_simple_artifact::get_name() const
{
	return ::get_name(get_type(), false);
}

bool t_editor_simple_artifact::read(std::streambuf& stream)
{
	return true;
}

bool t_editor_simple_artifact::write(std::streambuf& stream) const
{
	return true;
}

void t_editor_spell_artifact::accept(t_editor_artifact_visitor& visitor)
{
	visitor.visit(*this);
}

VA(0x00563d80, 0xe)
void t_editor_spell_artifact::accept(t_editor_artifact_visitor& visitor) const
{
	visitor.visit(*this);
}

VA(0x00563d90, 0x1aa)
std::string t_editor_spell_artifact::get_name() const
{
	std::string name;

	::get_name(get_type(), false).swap(name);
	return replace_keywords(name, "%spell_name", get_spell_name(get_spell()));
}

VA(0x00563f40, 0xb2)
bool t_editor_spell_artifact::read(std::streambuf& stream)
{
	try
	{
		int spell = get<unsigned short>(stream);

		if (spell < 0 || spell >= k_spell_count || !spell_is(t_spell(spell), k_spell_property_teachable))
			return false;
		m_spell = t_spell(spell);
		return true;
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
}

VA(0x00564000, 0x8f)
bool t_editor_spell_artifact::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, m_spell);
		return true;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
}

VA(0x00564090, 0xdd)
std::auto_ptr<t_editor_artifact> create_artifact(t_artifact_type type)
{
	static t_create_function s_table[k_artifact_type_count];
	static bool              s_is_initialized = false;

	if (!s_is_initialized)
	{
		t_table_initializer<0>::initialize(s_table);
		s_is_initialized = true;
	}
	return s_table[type]();
}

VA(0x00564170, 0x9e)
bool write_artifact(std::streambuf& stream, t_editor_artifact const& artifact)
{
	try
	{
		put<unsigned short>(stream, artifact.get_type());
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return artifact.write(stream);
}

VA(0x00564210, 0x125)
std::auto_ptr<t_editor_artifact> read_artifact(std::streambuf& stream)
{
	int type;

	try
	{
		type = get<unsigned short>(stream);
		if (type < 0 || type >= k_artifact_type_count)
			return std::auto_ptr<t_editor_artifact>();
	}
	catch (t_streambuf_read_failure const&)
	{
		return std::auto_ptr<t_editor_artifact>();
	}

	std::auto_ptr<t_editor_artifact> result = create_artifact(t_artifact_type(type));

	if (!result->read(stream))
		return std::auto_ptr<t_editor_artifact>();
	return result;
}

namespace
{
	inline bool is_equivalent(t_editor_simple_artifact const& left, t_editor_simple_artifact const& right)
	{
		return true;
	}

	inline bool is_equivalent(t_editor_spell_artifact const& left, t_editor_spell_artifact const& right)
	{
		return left.get_spell() == right.get_spell();
	}

	// Knows the class of the first artifact and learns that of the second.
	template <class t_artifact_class>
	class t_second_equivalence_tester : private t_editor_artifact_visitor
	{
	public:
		t_second_equivalence_tester(t_artifact_class const& first)
			: m_first(first)
		{
		}

		bool test(t_editor_artifact const& second)
		{
			m_result = false;
			second.accept(*this);
			return m_result;
		}
		virtual void visit(t_artifact_class const& second)
		{
			m_result = is_equivalent(m_first, second);
		}

	private:
		t_artifact_class const& m_first;
		bool                    m_result;
	};

	// Learns the class of the first artifact.
	class t_equivalence_tester : private t_editor_artifact_visitor
	{
	public:
		bool test(t_editor_artifact const& first, t_editor_artifact const& second)
		{
			m_second = &second;
			first.accept(*this);
			return m_result;
		}
		virtual void visit(t_editor_simple_artifact const& first);
		virtual void visit(t_editor_spell_artifact const& first);

	private:
		template <class t_artifact_class>
		void test_second(t_artifact_class const& first)
		{
			t_second_equivalence_tester<t_artifact_class> tester(first);

			m_result = tester.test(*m_second);
		}

		t_editor_artifact const* m_second;
		bool                     m_result;
	};
}

VA(0x00564340, 0x7b)
bool operator==(t_editor_artifact const& left, t_editor_artifact const& right)
{
	if (left.get_type() != right.get_type())
		return false;

	t_equivalence_tester tester;

	return tester.test(left, right);
}

VA(0x005643c0, 0xd)
void t_equivalence_tester::visit(t_editor_simple_artifact const& first)
{
	test_second(first);
}

VA(0x005643d0, 0xd)
void t_equivalence_tester::visit(t_editor_spell_artifact const& first)
{
	test_second(first);
}
