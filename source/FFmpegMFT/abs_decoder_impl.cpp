#include "stdafx.h"
#include "abs_decoder_impl.h"

abs_decoder_impl::abs_decoder_impl():
m_avCodec(NULL),
m_avContext(NULL),
m_avFrame(NULL),
m_avPkt(NULL),
m_dwPixelFmt(0),
m_lLastErr(ERR_DECODE_OK),
m_bDraining(false),
m_inPts(AV_NOPTS_VALUE),
m_inDuration(0),
m_outPts(AV_NOPTS_VALUE),
m_outDuration(0)
{
}

abs_decoder_impl::~abs_decoder_impl()
{
	abs_decoder_impl::release();
}

bool abs_decoder_impl::release()
{
	flush();

	if(m_avContext != NULL) {
		avcodec_free_context(&m_avContext);
		m_avContext = NULL;
	}

	if(m_avFrame != NULL) {
		av_frame_free(&m_avFrame);
		m_avFrame = NULL;
	}

	if(m_avPkt != NULL)	{
		av_packet_free(&m_avPkt);
		m_avPkt = NULL;
	}

	m_avCodec = NULL;

	return true;
}

long abs_decoder_impl::get_last_error()
{
	return m_lLastErr;
}

void abs_decoder_impl::set_input_time(long long pts, long long duration)
{
	m_inPts = pts;
	m_inDuration = duration;
}

void abs_decoder_impl::get_output_time(long long& pts, long long& duration)
{
	pts = m_outPts;
	duration = m_outDuration;
}

bool abs_decoder_impl::next_frame(unsigned char* in, int in_size)
{
	// "No frame yet" unless a frame arrives or an allocation callback reports NEM.
	m_lLastErr = ERR_DECODE_GENERAL;

	int ret = AVERROR(EAGAIN);
	bool bGotFrame = false;

	if(in != NULL)
	{
		m_bDraining = false;
		m_avPkt->data = in;
		m_avPkt->size = in_size;
		m_avPkt->pts = m_inPts;
		m_avPkt->duration = m_inDuration;

		ret = avcodec_send_packet(m_avContext, m_avPkt);
		if(ret == AVERROR(EAGAIN))
		{
			// The decoder is full: take a frame out first, then the packet fits.
			bGotFrame = avcodec_receive_frame(m_avContext, m_avFrame) >= 0;
			ret = avcodec_send_packet(m_avContext, m_avPkt);
		}
		if(ret < 0 && !bGotFrame)
		{
			Logger::getInstance().LogWarn("Error during decoding (avcodec_send_packet)");
			return false;
		}
	}
	else if(!m_bDraining)
	{
		avcodec_send_packet(m_avContext, NULL);
		m_bDraining = true;
	}

	if(!bGotFrame)
	{
		// While draining, step over damaged frames instead of ending early.
		int nTries = 0;
		do
		{
			ret = avcodec_receive_frame(m_avContext, m_avFrame);
		}
		while(m_bDraining && ret < 0 && ret != AVERROR_EOF && ret != AVERROR(EAGAIN) && ++nTries < 64);

		if(ret < 0)
		{
			if(ret == AVERROR_EOF)
				flush();
			return false;
		}
	}

	m_outPts = m_avFrame->pts != AV_NOPTS_VALUE ? m_avFrame->pts : m_avFrame->best_effort_timestamp;
	m_outDuration = m_avFrame->duration;
	m_lLastErr = ERR_DECODE_OK;
	return true;
}

void abs_decoder_impl::flush()
{
	m_bDraining = false;

	if(m_avContext != NULL && avcodec_is_open(m_avContext))
		avcodec_flush_buffers(m_avContext);
}
