#include "gtest/gtest.h"
#include "SoundRingBuffer.h"
#include <vector>

namespace {

constexpr UINT32 RING_FRAMES = 1024;
constexpr INT FULL_VOLUME = 128; // (value * 128) >> 7 == value

// Writes `frames` frames to the ring buffer. Frame n holds (n, -n) so the
// reader can tell where each frame came from.
void WriteFrames(ma_pcm_rb& rb, INT16& next, UINT32 frames)
{
	while (frames > 0)
	{
		ma_uint32 chunk = frames;
		void* buffer;
		ASSERT_EQ(ma_pcm_rb_acquire_write(&rb, &chunk, &buffer), MA_SUCCESS);
		ASSERT_GT(chunk, 0u);
		INT16* dst = static_cast<INT16*>(buffer);
		for (UINT32 i = 0; i < chunk; ++i, ++next)
		{
			dst[2 * i + 0] = next;
			dst[2 * i + 1] = static_cast<INT16>(-next);
		}
		ASSERT_EQ(ma_pcm_rb_commit_write(&rb, chunk), MA_SUCCESS);
		frames -= chunk;
	}
}

}

// Reading in chunks that don't divide the ring buffer size (Windows asks for
// 441 frames) must continue at the start of the buffer after the wrap
// instead of leaving the rest of the chunk silent (#2527).
TEST(SoundRingBuffer, readsAcrossTheWrap)
{
	ma_pcm_rb rb;
	ASSERT_EQ(ma_pcm_rb_init(ma_format_s16, 2, RING_FRAMES, nullptr, nullptr, &rb), MA_SUCCESS);

	constexpr UINT32 CHUNK = 441;
	INT16 written = 0;
	INT16 expected = 0;
	std::vector<INT32> mix(2 * CHUNK);

	WriteFrames(rb, written, RING_FRAMES);
	for (int round = 0; round < 20; ++round)
	{
		mix.assign(2 * CHUNK, 0);
		UINT32 mixed = 0;
		ASSERT_EQ(MixFromRingBuffer(&rb, mix.data(), CHUNK, FULL_VOLUME, FULL_VOLUME, &mixed), MA_SUCCESS);
		ASSERT_EQ(mixed, CHUNK) << "round " << round;
		for (UINT32 i = 0; i < CHUNK; ++i, ++expected)
		{
			ASSERT_EQ(mix[2 * i + 0], expected) << "round " << round << ", frame " << i;
			ASSERT_EQ(mix[2 * i + 1], -expected) << "round " << round << ", frame " << i;
		}
		// Refill what was consumed, like the servicing thread does
		WriteFrames(rb, written, CHUNK);
	}

	ma_pcm_rb_uninit(&rb);
}

// If the buffer runs empty, only the available frames are mixed and the rest
// of the mix buffer stays untouched.
TEST(SoundRingBuffer, stopsWhenEmpty)
{
	ma_pcm_rb rb;
	ASSERT_EQ(ma_pcm_rb_init(ma_format_s16, 2, RING_FRAMES, nullptr, nullptr, &rb), MA_SUCCESS);

	// Move the read and write position close to the end of the buffer
	INT16 written = 0;
	WriteFrames(rb, written, RING_FRAMES - 100);
	std::vector<INT32> mix(2 * RING_FRAMES);
	UINT32 mixed = 0;
	ASSERT_EQ(MixFromRingBuffer(&rb, mix.data(), RING_FRAMES - 100, FULL_VOLUME, FULL_VOLUME, &mixed), MA_SUCCESS);
	ASSERT_EQ(mixed, RING_FRAMES - 100);

	// 300 frames are available, 100 before and 200 after the wrap
	written = 1;
	WriteFrames(rb, written, 300);
	mix.assign(2 * 441, 7);
	ASSERT_EQ(MixFromRingBuffer(&rb, mix.data(), 441, FULL_VOLUME, FULL_VOLUME, &mixed), MA_SUCCESS);
	EXPECT_EQ(mixed, 300u);
	EXPECT_EQ(mix[0], 7 + 1);
	EXPECT_EQ(mix[2 * 299], 7 + 300);
	EXPECT_EQ(mix[2 * 299 + 1], 7 - 300);
	EXPECT_EQ(mix[2 * 300], 7);
	EXPECT_EQ(mix[2 * 440 + 1], 7);

	// Empty buffer: nothing to mix
	ASSERT_EQ(MixFromRingBuffer(&rb, mix.data(), 441, FULL_VOLUME, FULL_VOLUME, &mixed), MA_SUCCESS);
	EXPECT_EQ(mixed, 0u);

	ma_pcm_rb_uninit(&rb);
}

// Volume and accumulation into an already filled mix buffer
TEST(SoundRingBuffer, appliesVolume)
{
	ma_pcm_rb rb;
	ASSERT_EQ(ma_pcm_rb_init(ma_format_s16, 2, RING_FRAMES, nullptr, nullptr, &rb), MA_SUCCESS);

	INT16 written = 100;
	WriteFrames(rb, written, 2);
	std::vector<INT32> mix = { 5, 5, 5, 5 };
	UINT32 mixed = 0;
	ASSERT_EQ(MixFromRingBuffer(&rb, mix.data(), 2, 64, 0, &mixed), MA_SUCCESS);
	EXPECT_EQ(mixed, 2u);
	EXPECT_EQ(mix[0], 5 + 50);
	EXPECT_EQ(mix[1], 5);
	EXPECT_EQ(mix[2], 5 + (101 * 64 >> 7));
	EXPECT_EQ(mix[3], 5);

	ma_pcm_rb_uninit(&rb);
}
