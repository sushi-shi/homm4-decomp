// The seven stacks of an army or a garrison on the editor's map. A slot may be empty.
//
// Evidence: the type information has the name of the file; those of the class
// and its members are ours.
#ifndef EDITOR_ARMY_TROOPS_H
#define EDITOR_ARMY_TROOPS_H

#include <bitset>
#include <iosfwd>
#include <memory>
#include <streambuf>

#include "editor_army_stack.h"
#include "owned_ptr.h"
#include "town_type.h"

class t_editor_hero_name_enumeration_client;
class t_editor_script_action_enumeration_client;
class t_editor_triggerable_event_name_enumeration_client;

class t_editor_army_troops
{
public:
	enum
	{
		k_stack_count = 7
	};

	t_editor_army_troops()
	{
	}
	t_editor_army_troops(t_editor_army_troops const& other);
	~t_editor_army_troops();

	t_owned_ptr<t_editor_army_stack> const* begin() const // the slots, also the empty ones
	{
		return m_stacks;
	}
	void                       get_alignments(std::bitset<k_town_type_count>& result) const;
	t_editor_army_stack*       get_stack(int slot) // NULL for an empty slot
	{
		return m_stacks[slot].get();
	}
	t_editor_army_stack const* get_stack(int slot) const
	{
		return m_stacks[slot].get();
	}
	bool                  is_empty() const;
	void                  move_stack(int from, int to); // those between move up
	t_editor_army_troops& operator=(t_editor_army_troops const& other);
	bool                  read(std::streambuf& stream);
	bool                  read_stack(std::streambuf& stream); // a single one, which becomes the first
	std::auto_ptr<t_editor_army_stack> release_stack(int slot) // the slot is empty then
	{
		return std::auto_ptr<t_editor_army_stack>(m_stacks[slot].release());
	}
	void set_stack(int slot, std::auto_ptr<t_editor_army_stack> stack)
	{
		m_stacks[slot] = stack;
	}
	void swap(t_editor_army_troops& other);
	bool write(std::streambuf& stream) const;

private:
	t_owned_ptr<t_editor_army_stack> m_stacks[k_stack_count];
}; // SIZE(t_editor_army_troops, 0x1c)

// Whether both have the same stacks in the same slots.
bool operator==(t_editor_army_troops const& left, t_editor_army_troops const& right);

void enumerate_hero_names(t_editor_army_troops const& troops, t_editor_hero_name_enumeration_client& client);
void enumerate_script_actions(t_editor_army_troops const& troops, t_editor_script_action_enumeration_client& client);
void enumerate_triggerable_event_names(t_editor_army_troops const& troops,
                                       t_editor_triggerable_event_name_enumeration_client& client);

void export_text(std::ostream& stream, t_editor_army_troops const& troops);
bool has_text(t_editor_army_troops const& troops);
void import_text(std::istream& stream, t_editor_army_troops& troops);

#endif
