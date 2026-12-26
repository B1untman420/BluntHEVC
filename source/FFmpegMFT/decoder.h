#pragma once

#include "IDecoderStrategy.h"

class Decoder 
{
public:
	Decoder();
	~Decoder();

	bool setDecoderStrategy(IDecoderStrategy* strategy);

	bool init(std::string codecName, DWORD pixel_format);
	bool release();
	long get_last_error();
	/*
	 * decode can used by HW or SW 
	 * SW :
	 *	decode(unsigned char* in, int in_size, BYTE*& out_buf, int pitch)
	 * HW :
	 *	decode(unsigned char* in, int in_size, void*& surface, int none)
	 */
	bool decode(unsigned char*, int, void*&, int pitch, int height);
	void set_input_time(long long pts, long long duration);
	void get_output_time(long long& pts, long long& duration);
	IUnknown* hold_frame();
	void flush();

private:
	
	IDecoderStrategy* m_decoderS;
};

