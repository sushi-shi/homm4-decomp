// The objects that do not move, and those of them that a player can own.
//
// Evidence: as for adventure_object.h.
#ifndef OWNED_ADV_OBJECT_H
#define OWNED_ADV_OBJECT_H

#include "adventure_object.h"

class t_qualified_adv_object_type;

class t_abstract_stationary_adv_object : virtual public t_abstract_adv_object
{
};

class t_stationary_adventure_object : public t_abstract_stationary_adv_object, public t_adventure_object
{
public:
	int get_major_subtype() const;

	virtual bool write_object(std::streambuf& stream) const;
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool unknown_ac() const;
	virtual bool write(std::streambuf& stream) const;

private:
	char m_unknown_44[4];
};

class t_owned_adv_object : public t_stationary_adventure_object
{
public:
	virtual void set_owner(int player_number);

protected:
	virtual int compute_scouting_range() const;

private:
	char m_unknown_48[0xc];
};

#endif
