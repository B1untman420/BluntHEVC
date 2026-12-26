#pragma once
#include <string>

//Last possible errors
#define ERR_DECODE_OK 0
#define	ERR_DECODE_GENERAL -1
#define	ERR_DECODE_NEM -2

class IDecoderStrategy
{
public:
	IDecoderStrategy(){};
	virtual ~IDecoderStrategy(){};

	virtual bool init(std::string codec_name, DWORD pixel_format) = 0;
	virtual bool release() = 0;
	virtual long get_last_error() = 0;

	// in == NULL drains the frames still held by the decoder. Returns false when no
	// frame came out; get_last_error() then tells "need more input" from a failure.
	virtual bool decode(unsigned char* in, int in_size, void*& out, int pitch, int height) = 0;
	// Presentation time and duration travel with the frame through reordering.
	virtual void set_input_time(long long pts, long long duration) = 0;
	virtual void get_output_time(long long& pts, long long& duration) = 0;
	// Returns an object that keeps the last output surface reserved until released.
	virtual IUnknown* hold_frame() { return NULL; }
	virtual void flush() = 0;
};



