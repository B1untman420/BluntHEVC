#include "stdafx.h"
#include "cpu_decoder_impl.h"

cpu_decoder_impl::cpu_decoder_impl()
{
	Logger::getInstance().LogInfo("Mode SW is active");
}

cpu_decoder_impl::~cpu_decoder_impl()
{
}

bool cpu_decoder_impl::init(std::string codecName, DWORD pixel_format)
{
	bool bRet = true;
	
	do
	{
		/* find the video decoder according to codecName*/
		/* currently support only HEVC or H.264*/
		if(codecName.compare("HEVC") == 0)
			m_avCodec = avcodec_find_decoder(AV_CODEC_ID_HEVC);
		else
			m_avCodec = avcodec_find_decoder(AV_CODEC_ID_H264);

	    if (m_avCodec == NULL) {
	    	Logger::getInstance().LogError("Failed to to find decoder for codec %s.", codecName);
			bRet = false;
			break;
	    }		
		
		m_avContext = avcodec_alloc_context3(m_avCodec);
		if (m_avContext == NULL){
			Logger::getInstance().LogError("Failed to create context for Decoder %s.", m_avCodec->name);
			bRet = false;
			break;
		}

		m_avContext->opaque = this;
		m_avContext->get_buffer2 = get_buffer2;

		// One thread cannot keep up with 4K and larger video.
		SYSTEM_INFO si;
		GetSystemInfo(&si);
		m_avContext->thread_count = si.dwNumberOfProcessors < 8 ? (int)si.dwNumberOfProcessors : 8;
		m_avContext->thread_type = FF_THREAD_FRAME | FF_THREAD_SLICE;

		/* open it */
	    if (avcodec_open2(m_avContext, m_avCodec, NULL) < 0) {
	    	Logger::getInstance().LogError("Failed to open codec for stream.");
	        bRet = false;
			break;
	    }

		m_avPkt = av_packet_alloc();
		if (m_avPkt == NULL){
			Logger::getInstance().LogError("Cannot allocate av_packet.");
			bRet = false;
			break;
		}

		m_avFrame = av_frame_alloc();
		if (m_avFrame == NULL) {
			Logger::getInstance().LogError("Cannot allocate av_frame.");
			bRet = false;
			break;
		}

		m_dwPixelFmt = pixel_format;

		Logger::getInstance().LogInfo("SW CodecContext @ %p", (void*)m_avContext);
	}
	while (false);        

	return bRet;
}

// The buffer can be larger than the visible picture (the format may give the coded
// size). Repeat the last pixels into that border so it does not show up as green.
static void pad_plane(BYTE* p, int pitch, int cols, int rows, int fullCols, int fullRows, int pixelBytes)
{
	if(cols <= 0 || rows <= 0)
		return;
	for(int row = 0; row < rows && cols < fullCols; row++)
	{
		BYTE* line = p + (size_t)row * pitch;
		for(int i = cols * pixelBytes; i < fullCols * pixelBytes; i++)
			line[i] = line[i - pixelBytes];
	}
	for(int row = rows; row < fullRows; row++)
		memcpy(p + (size_t)row * pitch, p + (size_t)(rows - 1) * pitch, (size_t)fullCols * pixelBytes);
}

bool cpu_decoder_impl::decode(unsigned char* in, int in_size, void*& out, int pitch, int height)
{
	//Initialization check
	if(m_avPkt == NULL || m_avContext == NULL || m_avFrame == NULL)
	{
		Logger::getInstance().LogError("SW mode decoder not initialized");
		return false;
	}

	if(!next_frame(in, in_size))
		return false;

	const BYTE* pY = m_avFrame->data[0];
	const BYTE* pU = m_avFrame->data[1];
	const BYTE* pV = m_avFrame->data[2];
	if(out == NULL || pitch <= 0 || height <= 0 || pY == NULL || pU == NULL || pV == NULL)
	{
		m_lLastErr = ERR_DECODE_GENERAL;
		return false;
	}

	// FFmpeg pads its rows, so copy only what is visible and never more than the
	// output buffer (pitch x height) can hold.
	const int yStride = m_avFrame->linesize[0];
	const int uStride = m_avFrame->linesize[1];
	const int vStride = m_avFrame->linesize[2];
	const bool bYUY2 = FCC('YUY2') == m_dwPixelFmt;
	const int maxWidth = bYUY2 ? pitch / 2 : pitch;
	const int width = m_avFrame->width < maxWidth ? m_avFrame->width : maxWidth;
	const int rows = m_avFrame->height < height ? m_avFrame->height : height;
	int uvWidth = (width + 1) / 2;
	if(uvWidth > maxWidth / 2)
		uvWidth = maxWidth / 2;
	const int uvRows = rows / 2;
	BYTE* pOut = (BYTE*)out;

	if(FCC('NV12') == m_dwPixelFmt || FCC('YV12') == m_dwPixelFmt)
	{
		for(int row = 0; row < rows; row++)
			memcpy(pOut + (size_t)row * pitch, pY + (ptrdiff_t)row * yStride, width);

		pad_plane(pOut, pitch, width, rows, pitch, height, 1);

		BYTE* pChroma = pOut + (size_t)height * pitch;

		if(FCC('NV12') == m_dwPixelFmt)
		{
			for(int row = 0; row < uvRows; row++)
			{
				BYTE* pDst = pChroma + (size_t)row * pitch;
				const BYTE* pSrcU = pU + (ptrdiff_t)row * uStride;
				const BYTE* pSrcV = pV + (ptrdiff_t)row * vStride;
				for(int col = 0; col < uvWidth; col++)
				{
					pDst[col*2] = pSrcU[col];
					pDst[col*2 + 1] = pSrcV[col];
				}
			}
			pad_plane(pChroma, pitch, uvWidth, uvRows, pitch / 2, height / 2, 2);
		}
		else //YV12: the V plane comes first, then U
		{
			const int uvPitch = pitch / 2;
			BYTE* pDstU = pChroma + (size_t)(height / 2) * uvPitch;
			for(int row = 0; row < uvRows; row++)
			{
				memcpy(pChroma + (size_t)row * uvPitch, pV + (ptrdiff_t)row * vStride, uvWidth);
				memcpy(pDstU + (size_t)row * uvPitch, pU + (ptrdiff_t)row * uStride, uvWidth);
			}
			pad_plane(pChroma, uvPitch, uvWidth, uvRows, uvPitch, height / 2, 1);
			pad_plane(pDstU, uvPitch, uvWidth, uvRows, uvPitch, height / 2, 1);
		}
	}
	else if(bYUY2)
	{
		for(int row = 0; row < rows; row++)
		{
			BYTE* pDst = pOut + (size_t)row * pitch;
			const BYTE* pSrcY = pY + (ptrdiff_t)row * yStride;
			const BYTE* pSrcU = pU + (ptrdiff_t)(row / 2) * uStride;
			const BYTE* pSrcV = pV + (ptrdiff_t)(row / 2) * vStride;
			for(int col = 0; col < width; col++)
				pDst[col*2] = pSrcY[col];
			for(int col = 0; col < uvWidth; col++)
			{
				pDst[col*4 + 1] = pSrcU[col];
				pDst[col*4 + 3] = pSrcV[col];
			}
		}
		pad_plane(pOut, pitch, uvWidth, rows, pitch / 4, height, 4);
	}
	else
	{
		Logger::getInstance().LogError("Unknown pixel format %d", m_dwPixelFmt);
	}

	return true;
}

int cpu_decoder_impl::get_buffer2(struct AVCodecContext *s, AVFrame *frame, int flags)
{
	cpu_decoder_impl* this_pointer = static_cast<cpu_decoder_impl*>(s->opaque);
    return this_pointer->get_buffer2_internal(s, frame, flags);
}

int cpu_decoder_impl::get_buffer2_internal(struct AVCodecContext *s, AVFrame *frame, int flags)
{
	const int nRet = avcodec_default_get_buffer2(s,frame,flags);
	if(nRet < 0)
	{
		Logger::getInstance().LogWarn("Out of memory reached, can't allocate next buffer");
		m_lLastErr = ERR_DECODE_NEM;
	}

	return nRet;
}