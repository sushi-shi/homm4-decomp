// A stream buffer over a file of MFC, for the functions of the game that read and write streams.
#ifndef MFC_FILE_BUFFER_H
#define MFC_FILE_BUFFER_H

#include <streambuf>

#include "fixed_ints.h"
#include "owned_ptr.h"
#include "uncopyable.h"

class t_mfc_file_buffer : public std::streambuf, private t_uncopyable
{
public:
	t_mfc_file_buffer(CFile& file); // stays with the caller
	~t_mfc_file_buffer();

protected:
	virtual int_type overflow(int_type character = traits_type::eof());
	virtual pos_type seekoff(off_type offset, std::ios_base::seekdir direction,
                          std::ios_base::openmode which = std::ios_base::in | std::ios_base::out);
	virtual pos_type seekpos(pos_type position, std::ios_base::openmode which = std::ios_base::in | std::ios_base::out);
	virtual i32      sync();
	virtual int_type underflow();

private:
	enum
	{
		k_buffer_size = 0x200
	};

	CFile&              m_file;
	t_owned_array<char> m_buffer; // for reading or for writing
};

#endif
