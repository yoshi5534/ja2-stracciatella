#include "MpegVideo.h"

// The public part of pl_mpeg.h uses size_t without including it.
#include <stddef.h>
#include <stdio.h>
#include "pl_mpeg.h"

#include "Logger.h"

#include <algorithm>
#include <cmath>


namespace
{
	// The streams must announce themselves within this many bytes.
	constexpr size_t PROBE_SIZE = 1024 * 1024;
	// Larger frames would not fit the screen.
	constexpr int MAX_WIDTH  = 640;
	constexpr int MAX_HEIGHT = 480;

	plm_t* CreatePlm(std::vector<uint8_t>& data)
	{
		return plm_create_with_memory(data.data(), data.size(), 0);
	}

	int16_t ToInt16(float const sample)
	{
		float const scaled = std::clamp(sample, -1.0f, 1.0f) * 32767.0f;
		return static_cast<int16_t>(std::lround(scaled));
	}

	UINT16 ToRgb565(uint8_t const* const rgb)
	{
		return static_cast<UINT16>((rgb[0] >> 3) << 11 | (rgb[1] >> 2) << 5 | rgb[2] >> 3);
	}
}


std::unique_ptr<MpegVideo> MpegVideo::Open(std::vector<uint8_t> data)
{
	if (data.empty()) return nullptr;

	std::unique_ptr<MpegVideo> video(new MpegVideo());
	video->m_data = std::move(data);
	video->m_plm = CreatePlm(video->m_data);
	plm_t* const plm = video->m_plm;

	if (!plm_probe(plm, std::min(PROBE_SIZE, video->m_data.size())) ||
		!plm_has_headers(plm) ||
		plm_get_num_video_streams(plm) == 0)
	{
		SLOGW("MPEG video: no MPEG-1 video stream found");
		return nullptr;
	}

	int const width  = plm_get_width(plm);
	int const height = plm_get_height(plm);
	double const fps = plm_get_framerate(plm);
	if (width <= 0 || width > MAX_WIDTH || height <= 0 || height > MAX_HEIGHT || !(fps > 0))
	{
		SLOGW("MPEG video: unsupported size {}x{} or frame rate {}", width, height, fps);
		return nullptr;
	}
	video->m_width     = static_cast<UINT16>(width);
	video->m_height    = static_cast<UINT16>(height);
	video->m_frameRate = fps;
	video->m_rgb.resize(static_cast<size_t>(width) * height * 3);

	// Decode all audio with a second decoder on the same memory, so the video
	// decoder does not have to buffer the audio of the whole file.
	if (plm_get_num_audio_streams(plm) > 0)
	{
		plm_t* const audio = CreatePlm(video->m_data);
		plm_set_video_enabled(audio, 0);
		video->m_audioRate = static_cast<UINT32>(std::max(plm_get_samplerate(audio), 0));
		while (plm_samples_t const* const samples = plm_decode_audio(audio))
		{
			for (unsigned i = 0; i < samples->count * 2; ++i)
			{
				video->m_audio.push_back(ToInt16(samples->interleaved[i]));
			}
		}
		plm_destroy(audio);
	}

	plm_set_audio_enabled(plm, 0);
	return video;
}


MpegVideo::~MpegVideo()
{
	if (m_plm) plm_destroy(m_plm);
}


bool MpegVideo::NextFrame(UINT16* dst, UINT32 const pitch)
{
	plm_frame_t* const frame = plm_decode_video(m_plm);
	if (!frame) return false;

	plm_frame_to_rgb(frame, m_rgb.data(), m_width * 3);
	uint8_t const* src = m_rgb.data();
	for (UINT16 y = 0; y < m_height; ++y)
	{
		for (UINT16 x = 0; x < m_width; ++x)
		{
			dst[x] = ToRgb565(src);
			src += 3;
		}
		dst += pitch;
	}
	return true;
}


bool MpegVideo::SkipFrame()
{
	return plm_decode_video(m_plm) != nullptr;
}
