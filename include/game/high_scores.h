// The best results of single maps and of campaigns.
#ifndef HIGH_SCORES_H
#define HIGH_SCORES_H

#include <streambuf>
#include <string>

#include "counted_object.h"
#include "counted_ptr.h"
#include "creature_type.h"

class t_high_score_entry : public t_counted_object
{
public:
	t_high_score_entry()
		: m_portrait_type(k_creature_none), m_highlighted(false)
	{
	}
	t_high_score_entry(std::string const& days, std::string const& map_name, std::string const& player_name,
	                   t_creature_type portrait_type, std::string const& score);

	std::string const& get_days() const;
	std::string const& get_map_name() const;
	std::string const& get_player_name() const;
	t_creature_type    get_portrait_type() const;
	std::string const& get_score() const;
	bool               is_highlighted() const
	{
		return m_highlighted;
	}

	void set(std::string const& days, std::string const& map_name, std::string const& player_name,
	         t_creature_type portrait_type, std::string const& score);
	void set_days(std::string const& days);
	void set_highlighted(bool highlighted)
	{
		m_highlighted = highlighted;
	}
	void set_map_name(std::string const& map_name);
	void set_player_name(std::string const& player_name);
	void set_portrait_type(t_creature_type portrait_type);
	void set_score(std::string const& score);

private:
	std::string     m_days;
	std::string     m_map_name;          // or the name of the campaign
	std::string     m_player_name;
	t_creature_type m_portrait_type;
	std::string     m_score;
	bool            m_highlighted;
}; // SIZE(t_high_score_entry, 0x50)

class t_high_scores : public t_counted_object
{
public:
	t_high_scores();

	void                      build_default_scores_table();
	bool                      check_high_scores(std::string const& map_name, int days, int score,
	                                            std::string const& player_name, bool is_standard,
	                                            t_creature_type portrait_type);
	t_high_score_entry const* get_campaign_entry(int index);
	t_high_score_entry const* get_standard_entry(int index);
	bool                      read(std::streambuf& stream);
	void                      set_campaign_entry(int index, std::string const& days, std::string const& map_name,
	                                             std::string const& player_name, t_creature_type portrait_type,
	                                             std::string const& score);
	void                      set_standard_entry(int index, std::string const& days, std::string const& map_name,
	                                             std::string const& player_name, t_creature_type portrait_type,
	                                             std::string const& score);
	bool                      write(std::streambuf& stream) const;

private:
	enum
	{
		k_entry_count = 10
	};

	t_high_score_entry m_standard_entries[k_entry_count];
	t_high_score_entry m_campaign_entries[k_entry_count];
}; // SIZE(t_high_scores, 0x648)

t_counted_ptr<t_high_scores> read_high_scores_file();
bool                         write_high_scores_file(t_counted_ptr<t_high_scores> scores);

#endif
