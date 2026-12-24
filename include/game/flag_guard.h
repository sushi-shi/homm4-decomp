// Marks something as running, until the function ends or says so before.
#ifndef FLAG_GUARD_H
#define FLAG_GUARD_H

class t_flag_guard
{
public:
	t_flag_guard(bool& flag)
		: m_is_released(false), m_flag(flag)
	{
		m_flag = true;
	}
	~t_flag_guard()
	{
		if (!m_is_released)
			m_flag = false;
	}

	void release()
	{
		m_flag = false;
		m_is_released = true;
	}

private:
	bool  m_is_released;
	bool& m_flag;
};

#endif
