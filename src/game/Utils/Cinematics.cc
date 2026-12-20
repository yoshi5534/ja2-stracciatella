//------------------------------------------------------------------------------
// Cinematics Module
//
//
//	Stolen from Nemesis by Derek Beland.
//	Originally by Derek Beland and Bret Rowden.
//
//------------------------------------------------------------------------------

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

#include "SDL3/SDL.h"
#include "smacker.h"

#include "ContentManager.h"
#include "GameInstance.h"
#include "Cinematics.h"
#include "Debug.h"
#include "HImage.h"
#include "Logger.h"
#include "MpegVideo.h"
#include "VObject.h"
#include "VSurface.h"
#include "SoundMan.h"

struct SMKFLIC
{
	unsigned char* file_in_memory;
	smk smacker; // object pointer type for libsmacker
	std::unique_ptr<MpegVideo> mpeg; // instead of smacker for MPEG-1 videos
	std::vector<UINT16> mpeg_frame; // the last frame decoded by mpeg
	UINT32 sounds[7];
	UINT32 flags;
	UINT32 left;
	UINT32 top;
	UINT32 start_tick;
	UINT32 frame_no;
	double milliseconds_per_frame;
	signed char status;
};


// SMKFLIC flags
#define SMK_FLIC_OPEN      0x00000001 // Flic is open
#define SMK_FLIC_PLAYING   0x00000002 // Flic is playing
#define SMK_FLIC_AUTOCLOSE 0x00000008 // Close when done


static SMKFLIC gSmkList[4];

// MPEG-1 videos are centred in this area at left and top, black around them,
// like the Bink videos of Unfinished Business
#define MPEG_AREA_WIDTH  640
#define MPEG_AREA_HEIGHT 480


static SMKFLIC* SmkOpenFlic(const char* filename);
static SMKFLIC* SmkGetFreeFlic(void);
static void SmkStartFlic(SMKFLIC* sf, const char* filename);
static void SmkSkipFrames(SMKFLIC* sf);
static void SmkBlitVideoFrame(SMKFLIC* const sf, SGPVSurface* surface);
static void MpegStartFlic(SMKFLIC* sf, const char* filename);
static void MpegSkipFrames(SMKFLIC* sf, UINT32 frame_no);
static void MpegBlitVideoFrame(SMKFLIC const* sf, SGPVSurface* surface);


// Videos with this ending are MPEG-1, all others Smacker
static bool IsMpegFile(const char* const filename)
{
	return ST::string(filename).ends_with(".mpg", ST::case_insensitive);
}


BOOLEAN SmkPollFlics(void)
{
	BOOLEAN is_playing = FALSE;
	FOR_EACH(SMKFLIC, sf, gSmkList)
	{
		if (!(sf->flags & SMK_FLIC_PLAYING)) continue;

		SmkSkipFrames(sf);

		if (sf->status == SMK_DONE || sf->status == SMK_ERROR)
		{
			if (sf->flags & SMK_FLIC_AUTOCLOSE)
			{
				SmkCloseFlic(sf);
			}
			else
			{
				sf->status &= ~SMK_FLIC_PLAYING;
			}
		}
		else
		{
			is_playing = TRUE;
			SmkBlitVideoFrame(sf, FRAME_BUFFER);
		}
	}

	return is_playing;
}


void SmkInitialize(void)
{
	// assume the list contains garbage
	FOR_EACH(SMKFLIC, sf, gSmkList)
	{
		sf->file_in_memory = nullptr;
		sf->smacker = nullptr;
		sf->mpeg.reset();
		sf->mpeg_frame = {};
		FOR_EACH(UINT32, sound, sf->sounds)
		{
			*sound = NO_SAMPLE;
		}
		sf->flags = 0;
	}
}


void SmkShutdown(void)
{
	FOR_EACH(SMKFLIC, sf, gSmkList)
	{
		SmkCloseFlic(sf);
	}
}


SMKFLIC* SmkPlayFlic(const char* const filename, const UINT32 left, const UINT32 top, const BOOLEAN auto_close)
{
	SMKFLIC* const sf = SmkOpenFlic(filename);
	if (sf == nullptr) return nullptr;

	// Set the blitting position on the screen
	sf->left = left;
	sf->top  = top;

	if (sf->mpeg)
	{
		MpegStartFlic(sf, filename);
	}
	else
	{
		SmkStartFlic(sf, filename);
	}

	// We have started to play the flick, so set start time and frame number
	sf->start_tick = SDL_GetTicks();
	sf->frame_no = 0;
	// We're now playing, flag the flic for the poller to update
	sf->flags |= SMK_FLIC_PLAYING;
	if (auto_close) sf->flags |= SMK_FLIC_AUTOCLOSE;

	return sf;
}


static void SmkStartFlic(SMKFLIC* const sf, const char* const filename)
{
	char status;

	// Get all the audio data
	unsigned char audio_tracks;
	unsigned char audio_channels[7];
	unsigned char audio_depth[7];
	unsigned long audio_rate[7];
	std::vector<UINT8> audio[7];
	if (smk_info_audio(sf->smacker, &audio_tracks, audio_channels, audio_depth, audio_rate) == 0 && audio_tracks != 0)
	{
		status = smk_enable_all(sf->smacker, audio_tracks);
		Assert(status == 0);

		for (sf->status = smk_first(sf->smacker); sf->status != SMK_DONE; sf->status = smk_next(sf->smacker))
		{
			if (sf->status == SMK_ERROR)
			{
				SLOGW("smacker failed to decode audio data");
				break;
			}
			for (uint8_t i = 0; i < 7; i++)
			{
				if (!(audio_tracks & (1 << i))) continue;
				unsigned long audio_size = smk_get_audio_size(sf->smacker, i);
				if (audio_size > 0)
				{
					const unsigned char* audio_data = smk_get_audio(sf->smacker, i);
					audio[i].insert(audio[i].end(), audio_data, audio_data + audio_size);
				}
			}
		}
	}

	// get play speed
	// the video is too slow using microsecond resolution, speed it up by rounding down to milliseconds
	double microseconds_per_frame;
	status = smk_info_all(sf->smacker, nullptr, nullptr, &microseconds_per_frame);
	Assert(status == 0);
	sf->milliseconds_per_frame = microseconds_per_frame / 1000.0;


	// Start playing
	status = smk_enable_all(sf->smacker, SMK_VIDEO_TRACK);
	Assert(status == 0);
	sf->status = smk_first(sf->smacker);
	for (uint8_t i = 0; i < 7; i++)
	{
		if (audio[i].empty() || !IsSoundEnabled())
		{
			sf->sounds[i] = NO_SAMPLE;
		}
		else
		{
			ST::string name = ST::format("{}@{}", i, filename);
			sf->sounds[i] = SoundPlayFromSmackBuff(name.c_str(), audio_channels[i], audio_depth[i], audio_rate[i], audio[i], MAXVOLUME, 64, 1, nullptr, nullptr);
		}
	}
}


static SMKFLIC* SmkOpenFlic(const char* const filename)
{
	Assert(filename != nullptr);
	SMKFLIC* const sf = SmkGetFreeFlic();

	try
	{
		if (!sf) throw std::runtime_error("no free slots");

		Assert(sf->file_in_memory == nullptr);
		Assert(sf->smacker == nullptr);
		Assert(!sf->mpeg);

		// read file to memory
		AutoSGPFile file(GCM->openGameResForReading(filename));
		unsigned long bytes = file->size();
		if (bytes == 0) throw std::runtime_error("empty file");

		if (IsMpegFile(filename))
		{
			std::vector<uint8_t> data(bytes);
			file->read(data.data(), bytes);
			sf->mpeg = MpegVideo::Open(std::move(data));
			if (!sf->mpeg) throw std::runtime_error("not a playable MPEG-1 video");
			sf->flags |= SMK_FLIC_OPEN;
			return sf;
		}

		sf->file_in_memory = new unsigned char[bytes]{};
		file->read(sf->file_in_memory, bytes);

		// open with smacker
		sf->smacker = smk_open_memory(sf->file_in_memory, bytes);
		if (sf->smacker == nullptr) throw std::runtime_error("smk_open_memory failed");
		sf->flags |= SMK_FLIC_OPEN;
		return sf;
	}
	catch (const std::runtime_error& ex)
	{

		SLOGE("Failed to open '{}': {}", filename, ex.what());
		if (sf != nullptr) SmkCloseFlic(sf);
		return nullptr;
	}
	return sf;
}


void SmkCloseFlic(SMKFLIC* const sf)
{
	// The intro screen closes its flic on a key even if it failed to open
	if (sf == nullptr) return;
	FOR_EACH(UINT32, sound, sf->sounds)
	{
		if (*sound != NO_SAMPLE)
		{
			SoundStop(*sound);
			*sound = NO_SAMPLE;
		}
	}
	if (sf->smacker != nullptr)
	{
		smk_close(sf->smacker);
		sf->smacker = nullptr;
	}
	sf->mpeg.reset();
	sf->mpeg_frame = {};
	if (sf->file_in_memory != nullptr)
	{
		delete[] sf->file_in_memory;
		sf->file_in_memory = nullptr;
	}
	sf->flags = 0;
}


static SMKFLIC* SmkGetFreeFlic(void)
{
	FOR_EACH(SMKFLIC, sf, gSmkList)
	{
		if (!(sf->flags & SMK_FLIC_OPEN)) return sf;
	}
	return nullptr;
}


static void SmkSkipFrames(SMKFLIC* sf)
{
	// get target frame
	UINT32 milliseconds = SDL_GetTicks() - sf->start_tick;
	UINT32 frame_no = static_cast<UINT32>(milliseconds / sf->milliseconds_per_frame);
	if (sf->mpeg)
	{
		MpegSkipFrames(sf, frame_no);
		return;
	}

	// skip until the target frame (video repeats if there is a ring frame)
	while (sf->status != SMK_ERROR && sf->status != SMK_DONE && sf->frame_no != frame_no)
	{
		sf->status = smk_next(sf->smacker);
		sf->frame_no++;
	}
}


static void SmkBlitVideoFrame(SMKFLIC* const sf, SGPVSurface* surface)
{
	if (sf->mpeg)
	{
		MpegBlitVideoFrame(sf, surface);
		return;
	}

	// get frame (source)
	// TODO handle flags SMK_FLAG_Y_* (I need a sample of each case)
	const unsigned char* src;
	const unsigned char* src_palette;
	unsigned long src_width;
	unsigned long src_height;
	src = smk_get_video(sf->smacker);
	if (src == nullptr) return;
	src_palette = smk_get_palette(sf->smacker);
	if (src_palette == nullptr) return;
	if (static_cast<signed char>(smk_info_video(sf->smacker, &src_width, &src_height, nullptr)) < 0) return;

	// convert palette
	UINT16 palette[256];
	for (int i = 0; i < 256; i++)
	{
		const unsigned char* rgb = src_palette + i * 3;
		palette[i] = Get16BPPColor(FROMRGB(rgb[0], rgb[1], rgb[2]));
	}

	// get surface (destination)
	SGPVSurface::Lock lock(surface);
	UINT16* dst = lock.Buffer<UINT16>();
	Assert(lock.Pitch() % 2 == 0);
	Assert(surface->BPP() == 16);
	UINT32 dst_pitch = lock.Pitch() / 2; // pitch in pixels
	UINT16 dst_height = surface->Height();

	// blit the intersection
	unsigned long y_end = sf->top >= dst_height ? 0 : std::min(src_height, (unsigned long) (dst_height - sf->top));
	unsigned long x_end = sf->left >= dst_pitch ? 0 : std::min(src_width, (unsigned long) (dst_pitch - sf->left));
	dst += sf->left + sf->top * dst_pitch;
	for (unsigned long y = 0; y < y_end; y++)
	{
		for (unsigned long x = 0; x < x_end; x++)
		{
			dst[x] = palette[src[x]];
		}
		dst += dst_pitch;
		src += src_width;
	}
}


static void MpegStartFlic(SMKFLIC* const sf, const char* const filename)
{
	MpegVideo& video = *sf->mpeg;
	sf->milliseconds_per_frame = 1000.0 / video.FrameRate();

	// Black around the frame, which is centred in the area
	ColorFillVideoSurfaceArea(FRAME_BUFFER, sf->left, sf->top, sf->left + MPEG_AREA_WIDTH, sf->top + MPEG_AREA_HEIGHT, 0);
	if (video.Width() < MPEG_AREA_WIDTH) sf->left += (MPEG_AREA_WIDTH - video.Width()) / 2;
	if (video.Height() < MPEG_AREA_HEIGHT) sf->top += (MPEG_AREA_HEIGHT - video.Height()) / 2;

	sf->mpeg_frame.assign(static_cast<size_t>(video.Width()) * video.Height(), 0);
	sf->status = video.NextFrame(sf->mpeg_frame.data(), video.Width()) ? SMK_MORE : SMK_DONE;

	if (video.Audio().empty() || !IsSoundEnabled()) return;
	if (video.AudioRate() == 0)
	{
		SLOGW("'{}' plays without sound, its sample rate is unknown", filename);
		return;
	}
	// 16-bit little endian, as the sound of Smacker videos. The samples are
	// moved out of the video, so only the sound system keeps a copy.
	std::vector<UINT8> audio;
	{
		std::vector<int16_t> const samples = video.TakeAudio();
		audio.reserve(samples.size() * 2);
		for (int16_t const sample : samples)
		{
			UINT16 const bits = static_cast<UINT16>(sample);
			audio.push_back(static_cast<UINT8>(bits & 0xFF));
			audio.push_back(static_cast<UINT8>(bits >> 8));
		}
	}
	sf->sounds[0] = SoundPlayFromSmackBuff(filename, 2, 16, video.AudioRate(), audio, MAXVOLUME, 64, 1, nullptr, nullptr);
	if (sf->sounds[0] == SOUND_ERROR)
	{
		SLOGW("'{}' plays without sound", filename);
		sf->sounds[0] = NO_SAMPLE;
	}
}


static void MpegSkipFrames(SMKFLIC* const sf, UINT32 const frame_no)
{
	while (sf->status == SMK_MORE && sf->frame_no < frame_no)
	{
		// Only the last of them is shown, the others are only decoded
		MpegVideo& video = *sf->mpeg;
		bool const shown = sf->frame_no + 1 == frame_no;
		if (!(shown ? video.NextFrame(sf->mpeg_frame.data(), video.Width()) : video.SkipFrame())) sf->status = SMK_DONE;
		sf->frame_no++;
	}
}


static void MpegBlitVideoFrame(SMKFLIC const* const sf, SGPVSurface* const surface)
{
	UINT32 const src_width = sf->mpeg->Width();
	UINT32 const src_height = sf->mpeg->Height();
	UINT16 const* src = sf->mpeg_frame.data();

	SGPVSurface::Lock lock(surface);
	UINT16* dst = lock.Buffer<UINT16>();
	Assert(lock.Pitch() % 2 == 0);
	Assert(surface->BPP() == 16);
	UINT32 const dst_pitch = lock.Pitch() / 2; // pitch in pixels
	UINT32 const dst_height = surface->Height();

	// blit the intersection
	UINT32 const y_end = sf->top >= dst_height ? 0 : std::min(src_height, dst_height - sf->top);
	UINT32 const x_end = sf->left >= dst_pitch ? 0 : std::min(src_width, dst_pitch - sf->left);
	dst += sf->left + sf->top * dst_pitch;
	for (UINT32 y = 0; y < y_end; y++)
	{
		std::copy_n(src, x_end, dst);
		dst += dst_pitch;
		src += src_width;
	}
}
