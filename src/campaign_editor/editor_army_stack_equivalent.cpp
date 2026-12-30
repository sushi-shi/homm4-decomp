#include "stdafx.h"

#include "editor_army_stack_equivalent.h"

#include "editor_army_stack.h"
#include "editor_army_stack_visitor.h"
#include "editor_creature_stack.h"
#include "editor_hero.h"

// Evidence: the type information has both classes in the unnamed namespace of this file.
namespace
{
	// Asks the second stack for its class, which must be that of the first.
	template <class t_stack>
	class t_second_equivalency_tester : private t_editor_army_stack_visitor
	{
	public:
		t_second_equivalency_tester(t_stack const& first)
			: m_first(first)
		{
		}

		bool test(t_editor_army_stack const& second)
		{
			m_result = false;
			second.accept(*this);
			return m_result;
		}
		virtual void visit(t_stack const& second)
		{
			m_result = m_first == second;
		}

	private:
		t_stack const& m_first;
		bool           m_result;
	};

	// Asks the first stack for its class.
	class t_equivalency_tester : private t_editor_army_stack_visitor
	{
	public:
		bool test(t_editor_army_stack const& first, t_editor_army_stack const& second)
		{
			m_second = &second;
			first.accept(*this);
			return m_result;
		}
		virtual void visit(t_editor_creature_stack const& first);
		virtual void visit(t_editor_hero const& first);

	private:
		template <class t_stack>
		void compare(t_stack const& first)
		{
			m_result = t_second_equivalency_tester<t_stack>(first).test(*m_second);
		}

		t_editor_army_stack const* m_second;
		bool                       m_result;
	};

	bool operator==(t_editor_creature_stack const& left, t_editor_creature_stack const& right)
	{
		return static_cast<t_editor_army_stack const&>(left) == static_cast<t_editor_army_stack const&>(right)
		    && left.get_creature_type() == right.get_creature_type()
		    && left.get_quantity() == right.get_quantity();
	}
}

VA(0x00562c70, 0x49)
bool equivalent(t_editor_army_stack const& left, t_editor_army_stack const& right)
{
	return t_equivalency_tester().test(left, right);
}

namespace
{
	VA(0x00562cc0, 0xd)
	void t_equivalency_tester::visit(t_editor_creature_stack const& first)
	{
		compare(first);
	}

	VA(0x00562cd0, 0xd)
	void t_equivalency_tester::visit(t_editor_hero const& first)
	{
		compare(first);
	}
}
