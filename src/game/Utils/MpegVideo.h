#pragma once

#include "Types.h"

#include <cstdint>
#include <memory>
#include <vector>

typedef struct plm_t plm_t;


/** An MPEG-1 video (MPEG-PS with MPEG-1 video and MP2 audio) decoded with
 * pl_mpeg from a file read into memory. All audio is decoded when the video is
 * opened, the frames one after another. */
class MpegVideo
{
public:
	/** Returns nullptr if the data is not a playable MPEG-1 video. */
	static std::unique_ptr<MpegVideo> Open(std::vector<uint8_t> data);
	~MpegVideo();

	UINT16 Width() const { return m_width; }
	UINT16 Height() const { return m_height; }
	double FrameRate() const { return m_frameRate; }

	/** Decodes the next frame into dst as 16-bit RGB565 (the format of the
	 * video surfaces). pitch is the distance between rows in pixels. Returns
	 * false at the end of the video, dst is unchanged then. */
	bool NextFrame(UINT16* dst, UINT32 pitch);

	/** Decodes the next frame without converting it, for frames that are not
	 * shown. Returns false at the end of the video. */
	bool SkipFrame();

	/** Interleaved 16-bit stereo samples at AudioRate(), empty without audio. */
	std::vector<int16_t> const& Audio() const { return m_audio; }
	/** Moves the samples out, Audio() is empty afterwards. */
	std::vector<int16_t> TakeAudio() { return std::move(m_audio); }
	UINT32 AudioRate() const { return m_audioRate; }

	MpegVideo(MpegVideo const&) = delete;
	MpegVideo& operator=(MpegVideo const&) = delete;

private:
	MpegVideo() = default;

	std::vector<uint8_t> m_data; // pl_mpeg reads from here, keep it alive
	plm_t* m_plm = nullptr;
	UINT16 m_width = 0;
	UINT16 m_height = 0;
	double m_frameRate = 0;
	std::vector<int16_t> m_audio;
	UINT32 m_audioRate = 0;
	std::vector<uint8_t> m_rgb;
};
