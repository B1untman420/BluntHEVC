#pragma once
#include "IDecoderStrategy.h"

extern "C"
{
	#include <libavcodec/avcodec.h>
}

class abs_decoder_impl : public IDecoderStrategy
{
public:
	abs_decoder_impl();
	virtual ~abs_decoder_impl();

	virtual bool init(std::string codec_name, DWORD pixel_format) = 0;
	virtual bool release();
	virtual long get_last_error();

	virtual bool decode(unsigned char* in, int in_size, void*& out, int pitch, int height) = 0;
	virtual void set_input_time(long long pts, long long duration);
	virtual void get_output_time(long long& pts, long long& duration);
	virtual void flush();

protected:
	/* Feed one packet (or drain when in == NULL) and fetch at most one frame */
	bool next_frame(unsigned char* in, int in_size);

	/*FFmpeg related members*/
	const AVCodec*	m_avCodec;
	AVCodecContext* m_avContext;
	AVFrame*		m_avFrame;
	AVPacket*		m_avPkt;

	DWORD			m_dwPixelFmt;
	long			m_lLastErr;
	bool			m_bDraining;
	long long		m_inPts, m_inDuration;
	long long		m_outPts, m_outDuration;
};