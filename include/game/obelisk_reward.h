// What lies buried where the obelisks of a color lead: artifacts or a material. The army that
// digs at the right place gets it.
//
// Evidence: the debug map has the names of the classes and of their functions. The
// virtual functions stand in the tables of t_obelisk_reward_artifact and
// t_obelisk_reward_material in this order.
#ifndef OBELISK_REWARD_H
#define OBELISK_REWARD_H

#include <streambuf>

#include "artifact.h"
#include "artifact_type.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "material.h"
#include "uncopyable.h"

class t_army;
class t_basic_dialog;

class t_obelisk_reward : public t_counted_object, public t_uncopyable
{
public:
	virtual void add_to_basic_dialog(t_basic_dialog& dialog);
	virtual void give_reward(t_army* army);
	virtual bool write(std::streambuf& stream) const = 0;

	static t_counted_ptr<t_obelisk_reward> read(std::streambuf& stream);
	static t_counted_ptr<t_obelisk_reward> read_from_map(std::streambuf& stream);

protected:
	virtual bool read_data(std::streambuf& stream, int version) = 0;
	virtual bool read_data_from_map(std::streambuf& stream, int version) = 0;
}; // SIZE(t_obelisk_reward, 0x8)

class t_obelisk_reward_artifact : public t_obelisk_reward
{
public:
	t_obelisk_reward_artifact();
	t_obelisk_reward_artifact(t_artifact_type type, unsigned long count);

	virtual void add_to_basic_dialog(t_basic_dialog& dialog);
	virtual void give_reward(t_army* army);
	virtual bool write(std::streambuf& stream) const;

protected:
	virtual bool read_data(std::streambuf& stream, int version);
	virtual bool read_data_from_map(std::streambuf& stream, int version);

private:
	t_artifact    m_artifact;
	unsigned long m_count;
}; // SIZE(t_obelisk_reward_artifact, 0x68)

class t_obelisk_reward_material : public t_obelisk_reward
{
public:
	t_obelisk_reward_material();
	t_obelisk_reward_material(t_material material, unsigned long amount);

	virtual void add_to_basic_dialog(t_basic_dialog& dialog);
	virtual void give_reward(t_army* army);
	virtual bool write(std::streambuf& stream) const;

protected:
	virtual bool read_data(std::streambuf& stream, int version);
	virtual bool read_data_from_map(std::streambuf& stream, int version);

private:
	unsigned long m_amount;
	t_material    m_material;
}; // SIZE(t_obelisk_reward_material, 0x10)

#endif
