#include "va.h"

#include "editor_army_troops.h"

#include <algorithm>

#include "creature_traits.h"
#include "editor_army_stack_equivalent.h"
#include "editor_army_stack_visitor.h"
#include "editor_creature_stack.h"
#include "editor_hero.h"
#include "editor_script_enumeration_client.h"
#include "streambuf_operators.h"

static int const k_version = 0;

template <int t_stack_type, class t_stack>
bool write_stack(std::streambuf& stream, t_stack const& stack);

// Evidence: the type information has both classes in the unnamed namespace of this file.
namespace
{
	enum // the numbers of the file, which the game reads in creature_array.cpp
	{
		k_stack_type_none = -1,
		k_stack_type_creatures,
		k_stack_type_hero
	};

	class t_stack_writer : private t_editor_army_stack_visitor
	{
	public:
		virtual void visit(t_editor_creature_stack const& stack);
		virtual void visit(t_editor_hero const& hero);

		bool write(std::streambuf& stream, t_editor_army_stack const* stack);

	private:
		std::streambuf* m_stream;
		bool            m_result;
	};

	// What towns a stack belongs to.
	class t_alignments_getter : public t_editor_army_stack_visitor
	{
	public:
		std::bitset<k_town_type_count> const& get_alignments(t_editor_army_stack const& stack)
		{
			m_alignments.reset();
			stack.accept(*this);
			return m_alignments;
		}
		virtual void visit(t_editor_creature_stack const& stack);
		virtual void visit(t_editor_hero const& hero);

	private:
		std::bitset<k_town_type_count> m_alignments;
	};

	VA(0x00562e30, 0xb3)
	bool t_stack_writer::write(std::streambuf& stream, t_editor_army_stack const* stack)
	{
		if (stack == NULL)
		{
			try
			{
				put<signed char>(stream, k_stack_type_none);
			}
			catch (t_streambuf_write_failure const&)
			{
				return false;
			}
			return true;
		}
		m_stream = &stream;
		stack->accept(*this);
		return m_result;
	}

	VA(0x00562ef0, 0x16)
	void t_stack_writer::visit(t_editor_creature_stack const& stack)
	{
		m_result = write_stack<k_stack_type_creatures>(*m_stream, stack);
	}

	VA(0x00562f10, 0x16)
	void t_stack_writer::visit(t_editor_hero const& hero)
	{
		m_result = write_stack<k_stack_type_hero>(*m_stream, hero);
	}

	t_stack_writer g_stack_writer;
}

namespace
{
	VA(0x00562f70, 0x29c)
	bool read_army_stack(std::streambuf& stream, std::auto_ptr<t_editor_army_stack>& result)
	{
		int type;

		try
		{
			type = get<signed char>(stream);
		}
		catch (t_streambuf_read_failure const&)
		{
			return false;
		}

		bool success;

		switch (type)
		{
			case k_stack_type_none:
				success = true;
				result = std::auto_ptr<t_editor_army_stack>();
				break;
			case k_stack_type_creatures:
			{
				std::auto_ptr<t_editor_creature_stack> stack(new t_editor_creature_stack);

				success = stack->read(stream);
				if (success)
					result = std::auto_ptr<t_editor_army_stack>(stack.release());
				break;
			}
			case k_stack_type_hero:
			{
				std::auto_ptr<t_editor_hero> hero(new t_editor_hero(k_random_hero_class, k_gender_unknown));

				success = hero->read(stream);
				if (success)
					result = std::auto_ptr<t_editor_army_stack>(hero.release());
				break;
			}
			default:
				success = false;
				break;
		}
		return success;
	}
}

namespace
{
	VA(0x00563230, 0x46)
	void t_alignments_getter::visit(t_editor_creature_stack const& stack)
	{
		t_town_type const alignment = get_traits(stack.get_creature_type()).alignment;

		if (alignment >= 0 && alignment < m_alignments.size())
			m_alignments.set(alignment);
	}

	VA(0x00563280, 0x10)
	void t_alignments_getter::visit(t_editor_hero const& hero)
	{
		hero.get_alignments(m_alignments);
	}
}

VA(0x00563290, 0x83)
t_editor_army_troops::t_editor_army_troops(t_editor_army_troops const& other)
{
	for (int slot = 0; slot < k_stack_count; ++slot)
	{
		t_editor_army_stack const* const stack = other.get_stack(slot);

		if (stack != NULL)
			m_stacks[slot] = stack->clone();
	}
}

VA(0x00563320, 0x10)
t_editor_army_troops::~t_editor_army_troops()
{
}

VA(0x00563330, 0x94)
void t_editor_army_troops::get_alignments(std::bitset<k_town_type_count>& result) const
{
	result.reset();

	t_alignments_getter getter;

	for (int slot = 0; slot < k_stack_count && result.count() < k_town_type_count; ++slot)
	{
		if (m_stacks[slot].get() != NULL)
			result |= getter.get_alignments(*m_stacks[slot]);
	}
}

VA(0x005633d0, 0x16)
bool t_editor_army_troops::is_empty() const
{
	for (unsigned slot = 0; slot < k_stack_count; ++slot)
	{
		if (m_stacks[slot].get() != NULL)
			return false;
	}
	return true;
}

VA(0x005633f0, 0xb7)
void t_editor_army_troops::move_stack(int from, int to)
{
	if (from == to)
		return;

	t_owned_ptr<t_editor_army_stack> stack(m_stacks[from].release());
	int                              slot;

	if (from < to)
	{
		for (slot = from; slot < to; ++slot)
			m_stacks[slot].reset(m_stacks[slot + 1].release());
	}
	else
	{
		for (slot = from; slot > to; --slot)
			m_stacks[slot].reset(m_stacks[slot - 1].release());
	}
	m_stacks[to].reset(stack.release());
}

VA(0x005634b0, 0x1c8)
bool t_editor_army_troops::read(std::streambuf& stream)
{
	try
	{
		int const version = get<unsigned short>(stream);

		if (version < 0 || version > k_version)
			return false;
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}

	std::auto_ptr<t_editor_army_stack> stacks[k_stack_count];

	for (int slot = 0; slot < k_stack_count; ++slot)
	{
		std::auto_ptr<t_editor_army_stack> stack;

		if (!read_army_stack(stream, stack))
			return false;
		stacks[slot] = stack;
	}
	std::copy(stacks, stacks + k_stack_count, m_stacks);
	return true;
}

VA(0x00563690, 0x15c)
bool t_editor_army_troops::read_stack(std::streambuf& stream)
{
	try
	{
		int const version = get<unsigned short>(stream);

		if (version != 0)
			return false;
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}

	std::auto_ptr<t_editor_army_stack> stack;

	if (!read_army_stack(stream, stack))
		return false;
	m_stacks[0] = stack;
	std::fill(m_stacks + 1, m_stacks + k_stack_count, std::auto_ptr<t_editor_army_stack>());
	return true;
}

VA(0x005637f0, 0x22)
void t_editor_army_troops::swap(t_editor_army_troops& other)
{
	for (int slot = 0; slot < k_stack_count; ++slot)
		m_stacks[slot].swap(other.m_stacks[slot]);
}

VA(0x00563820, 0xad)
bool t_editor_army_troops::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	for (int slot = 0; slot < k_stack_count; ++slot)
	{
		if (!g_stack_writer.write(stream, m_stacks[slot].get()))
			return false;
	}
	return true;
}

VA(0x005638d0, 0x124)
t_editor_army_troops& t_editor_army_troops::operator=(t_editor_army_troops const& other)
{
	std::auto_ptr<t_editor_army_stack> stacks[k_stack_count];

	for (int slot = 0; slot < k_stack_count; ++slot)
	{
		if (other.m_stacks[slot].get() != NULL)
			stacks[slot] = other.m_stacks[slot]->clone();
	}
	std::copy(stacks, stacks + k_stack_count, m_stacks);
	return *this;
}

VA(0x00563a00, 0x3c)
bool operator==(t_editor_army_troops const& left, t_editor_army_troops const& right)
{
	for (int slot = 0; slot < t_editor_army_troops::k_stack_count; ++slot)
	{
		t_editor_army_stack const* const left_stack = left.get_stack(slot);
		t_editor_army_stack const* const right_stack = right.get_stack(slot);

		if (left_stack != NULL)
		{
			if (right_stack == NULL || !equivalent(*left_stack, *right_stack))
				return false;
		}
		else if (right_stack != NULL)
			return false;
	}
	return true;
}

VA(0x00563a40, 0x48)
void enumerate_hero_names(t_editor_army_troops const& troops, t_editor_hero_name_enumeration_client& client)
{
	for (int slot = 0; slot < t_editor_army_troops::k_stack_count; ++slot)
	{
		t_editor_army_stack const* const stack = troops.get_stack(slot);

		if (stack == NULL)
			continue;

		t_editor_hero const* const hero = dynamic_cast<t_editor_hero const*>(stack);

		if (hero != NULL)
		{
			std::string const& name = hero->get_name();

			if (!name.empty())
				client.receive(name);
		}
	}
}

VA(0x00563a90, 0x3e)
void enumerate_script_actions(t_editor_army_troops const& troops, t_editor_script_action_enumeration_client& client)
{
	for (int slot = 0; slot < t_editor_army_troops::k_stack_count; ++slot)
	{
		t_editor_army_stack const* const stack = troops.get_stack(slot);

		if (stack == NULL)
			continue;

		t_editor_scriptable_object const* const object = dynamic_cast<t_editor_scriptable_object const*>(stack);

		if (object != NULL)
			object->enumerate_script_actions(client);
	}
}

VA(0x00563ad0, 0x3f)
void enumerate_triggerable_event_names(t_editor_army_troops const& troops,
                                       t_editor_triggerable_event_name_enumeration_client& client)
{
	for (int slot = 0; slot < t_editor_army_troops::k_stack_count; ++slot)
	{
		t_editor_army_stack const* const stack = troops.get_stack(slot);

		if (stack == NULL)
			continue;

		t_editor_scriptable_object const* const object = dynamic_cast<t_editor_scriptable_object const*>(stack);

		if (object != NULL)
			object->enumerate_triggerable_event_names(client);
	}
}

VA(0x00563b10, 0x22)
void export_text(std::ostream& stream, t_editor_army_troops const& troops)
{
	for (int slot = 0; slot < t_editor_army_troops::k_stack_count; ++slot)
	{
		t_editor_army_stack const* const stack = troops.get_stack(slot);

		if (stack != NULL)
			stack->export_text(stream);
	}
}

VA(0x00563b40, 0x28)
bool has_text(t_editor_army_troops const& troops)
{
	for (int slot = 0; slot < t_editor_army_troops::k_stack_count; ++slot)
	{
		t_editor_army_stack const* const stack = troops.get_stack(slot);

		if (stack != NULL && stack->has_text())
			return true;
	}
	return false;
}

VA(0x00563b70, 0x22)
void import_text(std::istream& stream, t_editor_army_troops& troops)
{
	for (int slot = 0; slot < t_editor_army_troops::k_stack_count; ++slot)
	{
		t_editor_army_stack* const stack = troops.get_stack(slot);

		if (stack != NULL)
			stack->import_text(stream);
	}
}

template <int t_stack_type, class t_stack>
bool write_stack(std::streambuf& stream, t_stack const& stack)
{
	try
	{
		put<signed char>(stream, t_stack_type);
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return stack.write(stream);
}
