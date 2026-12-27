// What lies buried where the obelisks of a color lead: artifacts or a material. The army that
// digs at the right place gets it.
#ifndef OBELISK_REWARD_H
#define OBELISK_REWARD_H

#include <streambuf>

#include "fixed_ints.h"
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
	virtual bool read_data(std::streambuf& stream, i32 version) = 0;
	virtual bool read_data_from_map(std::streambuf& stream, i32 version) = 0;
};

class t_obelisk_reward_artifact : public t_obelisk_reward
{
public:
	t_obelisk_reward_artifact();
	t_obelisk_reward_artifact(t_artifact_type type, u32 count);

	virtual void add_to_basic_dialog(t_basic_dialog& dialog);
	virtual void give_reward(t_army* army);
	virtual bool write(std::streambuf& stream) const;

protected:
	virtual bool read_data(std::streambuf& stream, i32 version);
	virtual bool read_data_from_map(std::streambuf& stream, i32 version);

private:
	t_artifact    m_artifact;
	u32           m_count;
};

class t_obelisk_reward_material : public t_obelisk_reward
{
public:
	t_obelisk_reward_material();
	t_obelisk_reward_material(t_material material, u32 amount);

	virtual void add_to_basic_dialog(t_basic_dialog& dialog);
	virtual void give_reward(t_army* army);
	virtual bool write(std::streambuf& stream) const;

protected:
	virtual bool read_data(std::streambuf& stream, i32 version);
	virtual bool read_data_from_map(std::streambuf& stream, i32 version);

private:
	u32           m_amount;
	t_material    m_material;
};

#endif
