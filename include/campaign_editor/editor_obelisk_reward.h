// What the player finds who solves the puzzle of the obelisks of one color.
//
// Evidence: the messages of the editor and the keywords of the game speak of the obelisk's reward,
// and the game's class is t_obelisk_reward. No type information names this one, because it is never
// thrown and has no virtual function. Its name and those of the members are ours.
#ifndef EDITOR_OBELISK_REWARD_H
#define EDITOR_OBELISK_REWARD_H

#include <memory>
#include <streambuf>
#include <string>

#include "artifact_type.h"
#include "editor_artifact.h"
#include "material.h"
#include "obelisk_reward_type.h"
#include "polymorphic_copy_on_write_ptr.h"

class t_editor_obelisk_reward
{
public:
	typedef t_polymorphic_copy_on_write_ptr<t_editor_artifact> t_artifact_ptr;

	t_editor_obelisk_reward()
		: m_amount(1), m_artifact(create_artifact(k_artifact_statue_of_legion)), m_material(k_gold),
		  m_type(k_obelisk_reward_artifact)
	{
	}
	t_editor_obelisk_reward(t_artifact_ptr artifact, unsigned long amount)
		: m_amount(amount), m_artifact(artifact), m_material(k_gold), m_type(k_obelisk_reward_artifact)
	{
	}
	t_editor_obelisk_reward(t_material material, unsigned long amount)
		: m_amount(amount), m_artifact(create_artifact(k_artifact_statue_of_legion)), m_material(material),
		  m_type(k_obelisk_reward_material)
	{
	}

	unsigned long get_amount() const
	{
		return m_amount;
	}
	t_artifact_ptr get_artifact() const
	{
		return m_artifact;
	}
	std::string get_description() const; // for the list of rewards
	t_material  get_material() const
	{
		return m_material;
	}
	t_obelisk_reward_type get_type() const
	{
		return m_type;
	}
	bool read(std::streambuf& stream);
	void set_artifact(t_artifact_ptr artifact, unsigned long amount)
	{
		m_type = k_obelisk_reward_artifact;
		m_artifact = artifact;
		m_amount = amount;
	}
	void set_material(t_material material, unsigned long amount)
	{
		m_type = k_obelisk_reward_material;
		m_material = material;
		m_amount = amount;
	}
	bool write(std::streambuf& stream) const;

private:
	unsigned long         m_amount;
	t_artifact_ptr        m_artifact;
	t_material            m_material;
	t_obelisk_reward_type m_type;
}; // SIZE(t_editor_obelisk_reward, 0x10)

bool operator==(t_editor_obelisk_reward const& left, t_editor_obelisk_reward const& right);

#endif
