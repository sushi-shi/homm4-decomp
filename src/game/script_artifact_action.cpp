#include "precompiled.h"

#include "script_artifact_action.h"

#include "adv_artifact_pile.h"
#include "basic_dialog.h"
#include "creature_array.h"
#include "default_artifacts.h"
#include "enum_operators.h"
#include "hero.h"
#include "script_action_execution_context.h"
#include "streambuf_operators.h"

namespace
{
	class t_artifact_execution_context : public t_script_action_execution_context
	{
	public:
		t_artifact_execution_context(t_artifact_list const& artifacts)
			: m_artifacts(artifacts)
		{
		}

		t_artifact_list const& get_artifacts() const
		{
			return m_artifacts;
		}

	private:
		t_artifact_list m_artifacts;
	}; // SIZE(t_artifact_execution_context, 0x18)
}

VA(0x00821840, 0x248)
bool t_script_artifact_action::read_from_map(std::streambuf& stream, int version)
{
	if (!t_script_stack_action::read_from_map(stream, version))
		return false;

	int count = get<unsigned short>(stream);

	m_artifacts.resize(count);

	t_artifact* end = m_artifacts.end();

	for (t_artifact* current = m_artifacts.begin(); current != end; current++)
	{
		if (!::read_from_map(stream, *current))
			return false;
	}
	return true;
}

VA(0x00821a90, 0x228)
bool t_script_artifact_action::read(std::streambuf& stream, int version)
{
	if (!t_script_stack_action::read(stream, version))
		return false;

	int count = get<unsigned short>(stream);

	m_artifacts.resize(count);

	t_artifact* end = m_artifacts.end();

	for (t_artifact* current = m_artifacts.begin(); current != end; current++)
	{
		if (!current->read(stream))
			return false;
	}
	return true;
}

VA(0x00821cc0, 0xcb)
bool t_script_artifact_action::write(std::streambuf& stream) const
{
	if (!t_script_stack_action::write(stream))
		return false;
	put<unsigned short>(stream, m_artifacts.size());

	t_artifact const* end = m_artifacts.end();

	for (t_artifact const* current = m_artifacts.begin(); current != end; current++)
	{
		if (!current->write(stream))
			return false;
	}
	return true;
}

VA(0x00821d90, 0x99)
void t_script_artifact_action::add_icons(t_basic_dialog*                                  dialog,
                                         t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_artifact_execution_context const* context = dynamic_cast<t_artifact_execution_context const*>(execution.get());

	if (context != NULL)
	{
		t_artifact_list const& artifacts = context->get_artifacts();

		for (t_artifact const* current = artifacts.begin(); current != artifacts.end(); current++)
			dialog->add_artifact(*current, 1, false);
	}
}

VA(0x00821e30, 0x133)
void t_script_give_artifact::make_adjustment(t_creature_stack* stack, t_creature_array* army,
                                             t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_artifact_list const& artifacts = get_artifacts();

	execution = new t_artifact_execution_context(artifacts);

	int count = artifacts.size();

	for (int i = 0; i < count; i++)
		stack->add(artifacts[i], true);
	if (army != NULL && army->is_graveyard())
		t_adv_artifact_pile::drop_graveyard_artifacts(*army, NULL);
}

VA(0x00822050, 0x12e)
void t_script_give_artifact::make_adjustment(t_creature_array* army,
                                             t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_artifact_list const& artifacts = get_artifacts();

	execution = new t_artifact_execution_context(artifacts);

	int count = artifacts.size();

	for (int i = 0; i < count; i++)
		army->add(artifacts[i]);
	if (army != NULL && army->is_graveyard())
		t_adv_artifact_pile::drop_graveyard_artifacts(*army, NULL);
}

VA(0x00822180, 0x398)
void t_script_take_artifact::make_adjustment(t_creature_stack* stack, t_creature_array* army,
                                             t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_artifact_list const& artifacts = get_artifacts();
	int                    count = artifacts.size();
	t_artifact_list        taken;

	taken.reserve(count);
	for (int i = 0; i < count; i++)
	{
		bool            found = false;
		t_artifact_type icon = artifacts[i].get_icon();
		int             backpack_count = stack->get_backpack_count();

		for (int j = 0; !found && j < backpack_count; j++)
		{
			if (stack->get_backpack_slot(j).get_icon() == icon)
			{
				stack->remove_backpack(j);
				taken.push_back(artifacts[i]);
				found = true;
			}
		}

		t_hero* hero = stack->get_hero();

		if (hero != NULL)
		{
			for (t_artifact_slot slot = k_artifact_slot_bow; !found && slot < k_artifact_slot_hero_count; enum_incr(slot))
			{
				if (hero->get_artifact(slot).get_icon() == icon)
				{
					hero->remove(slot);
					taken.push_back(artifacts[i]);
					found = true;
				}
			}
		}
	}
	execution = new t_artifact_execution_context(taken);
}

VA(0x00822520, 0x3e4)
void t_script_take_artifact::make_adjustment(t_creature_array* army,
                                             t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_artifact_list const& artifacts = get_artifacts();
	int                    count = artifacts.size();
	t_artifact_list        taken;

	taken.reserve(count);
	for (int i = 0; i < count; i++)
	{
		t_artifact_type icon = artifacts[i].get_icon();
		bool            found = false;
		int             j;

		for (j = 0; j < t_creature_array::k_size && !found; j++)
		{
			t_creature_stack* stack = &(*army)[j];

			if (stack == NULL)
				continue;

			int backpack_count = stack->get_backpack_count();

			for (int k = 0; !found && k < backpack_count; k++)
			{
				if (stack->get_backpack_slot(k).get_icon() == icon)
				{
					stack->remove_backpack(k);
					taken.push_back(artifacts[i]);
					found = true;
					break;
				}
			}
		}
		for (j = 0; j < t_creature_array::k_size && !found; j++)
		{
			t_creature_stack* stack = &(*army)[j];

			if (stack == NULL)
				continue;

			t_hero* hero = stack->get_hero();

			if (hero != NULL)
			{
				for (t_artifact_slot slot = k_artifact_slot_bow; !found && slot < k_artifact_slot_hero_count; enum_incr(slot))
				{
					if (hero->get_artifact(slot).get_icon() == icon)
					{
						hero->remove(slot);
						taken.push_back(artifacts[i]);
						found = true;
					}
				}
			}
		}
	}
	execution = new t_artifact_execution_context(taken);
}
