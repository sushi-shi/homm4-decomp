#include "precompiled.h"

#include "script_creature_action.h"

#include "adventure_frame.h"
#include "adventure_map_window.h"
#include "basic_dialog.h"
#include "creature.h"
#include "creature_array.h"
#include "creature_stack.h"
#include "dialog_full_army.h"
#include "player.h"
#include "script_action_execution_context.h"
#include "streambuf_operators.h"

namespace
{
	class t_add_creature_action_context : public t_script_action_execution_context
	{
	public:
		t_add_creature_action_context(bool has_army)
			: m_has_army(has_army)
		{
		}

		t_counted_ptr<t_counted_object> get_army() const
		{
			return m_army;
		}
		bool has_army() const
		{
			return m_has_army;
		}
		void set_army(t_counted_ptr<t_counted_object> army);

	private:
		t_counted_ptr<t_counted_object> m_army; // set if the player still has to choose who stays in the army
		bool                            m_has_army;
	}; // SIZE(t_add_creature_action_context, 0x10)

	// Evidence: its own copy (0x008254b0) stands behind that of the destructor. A function in the
	// class would stand in front of it.
	inline void t_add_creature_action_context::set_army(t_counted_ptr<t_counted_object> army)
	{
		m_army = army;
	}

	class t_remove_creature_action_context : public t_script_action_execution_context
	{
	public:
		t_remove_creature_action_context(int quantity)
			: m_quantity(quantity)
		{
		}

		int get_quantity() const
		{
			return m_quantity;
		}

	private:
		int m_quantity; // how many creatures were taken away
	}; // SIZE(t_remove_creature_action_context, 0xc)
}

VA(0x00824ed0, 0xda)
bool t_script_creature_action::read_from_map(std::streambuf& stream, int version)
{
	if (!t_script_army_action::read_from_map(stream, version))
		return false;
	m_creature_type = static_cast<t_creature_type>(get<unsigned short>(stream));
	if (m_creature_type < 0 || m_creature_type >= k_creature_count)
		return false;
	m_quantity = get<unsigned short>(stream);
	return true;
}

VA(0x00824fb0, 0xc4)
bool t_script_creature_action::read(std::streambuf& stream, int version)
{
	if (!t_script_army_action::read(stream, version))
		return false;
	m_creature_type = get<t_creature_type>(stream);
	if (m_creature_type < 0 || m_creature_type >= k_creature_count)
		return false;
	m_quantity = get<unsigned short>(stream);
	return true;
}

VA(0x00825080, 0xb0)
bool t_script_creature_action::write(std::streambuf& stream) const
{
	if (!t_script_army_action::write(stream))
		return false;
	put(stream, m_creature_type);
	put<unsigned short>(stream, m_quantity);
	return true;
}

VA(0x00825130, 0x8a)
void t_script_give_creatures::add_icons(t_basic_dialog*                                  dialog,
                                        t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_add_creature_action_context const* context = dynamic_cast<t_add_creature_action_context const*>(execution.get());

	if (context != NULL && context->has_army())
		dialog->add_creature(get_creature_type(), get_quantity(), false);
}

VA(0x008251c0, 0x256)
void t_script_give_creatures::do_action(t_creature_array*                                 army,
                                        t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_counted_ptr<t_add_creature_action_context> context = new t_add_creature_action_context(army != NULL);

	execution = context.get();
	if (army == NULL)
		return;

	bool can_add = false;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack& stack = (*army)[i];
		t_creature const* creature = stack.get_creature(); // Dead in retail (never read)

		if (stack.can_add(get_creature_type()))
			can_add = true;
	}
	if (can_add)
		army->add(get_creature_type(), get_quantity());
	else
	{
		if (army->get_owner() != NULL && army->get_owner()->is_computer())
			return;

		t_counted_object* object = dynamic_cast<t_counted_object*>(army);

		if (object != NULL)
			context->set_army(object);
		else
		{
			t_creature_array creatures;

			creatures.add(get_creature_type(), get_quantity());

			t_adventure_frame* frame = army->get_adventure_frame();

			if (frame != NULL)
			{
				if (frame->get_map_window() != NULL)
					frame->get_map_window()->halt_movement();
				run_full_army_dialog(army->get_owner(), frame, *army, creatures);
			}
		}
	}
}

VA(0x00825530, 0x18f)
void t_script_give_creatures::finish_execute(t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_add_creature_action_context const* context = dynamic_cast<t_add_creature_action_context const*>(execution.get());

	if (context != NULL && context->get_army() != NULL)
	{
		t_creature_array* army = dynamic_cast<t_creature_array*>(context->get_army().get());

		if (army != NULL)
		{
			t_creature_array creatures;

			creatures.add(get_creature_type(), get_quantity());

			t_adventure_frame* frame = army->get_adventure_frame();

			if (frame != NULL)
			{
				if (frame->get_map_window() != NULL)
					frame->get_map_window()->halt_movement();
				run_full_army_dialog(army->get_owner(), frame, *army, creatures);
			}
		}
	}
}

VA(0x008256c0, 0x23a)
void t_script_take_creatures::do_action(t_creature_array*                                 army,
                                        t_counted_ptr<t_script_action_execution_context>& execution) const
{
	if (army == NULL)
	{
		execution = new t_remove_creature_action_context(0);
		return;
	}

	int quantity = get_quantity();

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack& stack = (*army)[i];
		t_creature*       creature = stack.get_creature();

		if (creature != NULL && creature->can_add(get_creature_type()))
		{
			int number = creature->get_number();

			if (number <= quantity)
			{
				t_counted_ptr<t_creature_stack> empty = new t_creature_stack;

				army->swap(empty, i);
				quantity -= number;
			}
			else
			{
				creature->remove(quantity);
				execution = new t_remove_creature_action_context(get_quantity());
				return;
			}
		}
	}
	// Nobody loses an army this way: one creature stays.
	if (army->empty() || !army->is_alive())
	{
		army->add(get_creature_type(), 1);
		if (quantity != get_quantity())
			quantity++;
	}
	execution = new t_remove_creature_action_context(get_quantity() - quantity);
}

VA(0x00825900, 0x89)
void t_script_take_creatures::add_icons(t_basic_dialog*                                  dialog,
                                        t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_remove_creature_action_context const* context = dynamic_cast<t_remove_creature_action_context const*>(execution.get());

	if (context != NULL && context->get_quantity() > 0)
		dialog->add_creature(get_creature_type(), -context->get_quantity(), false);
}
