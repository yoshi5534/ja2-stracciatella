#include "gtest/gtest.h"

#include "MpegVideo.h"
#include "SGPFile.h"
#include "TestUtils.h"

#include <algorithm>
#include <cstdint>
#include <memory>
#include <vector>

namespace
{
	// assets/unittests/video/testclip.mpg: 64x48, 30 frames at 30 fps,
	// stereo MP2 at 44100 Hz, about one second (see the README next to it).
	std::vector<uint8_t> ReadTestClip()
	{
		std::unique_ptr<SGPFile> f(OpenTestResourceForReading("unittests/video/testclip.mpg"));
		std::vector<uint8_t> data(f->size());
		f->read(data.data(), data.size());
		return data;
	}

	UINT16 Red(UINT16 c)   { return c >> 11; }
	UINT16 Green(UINT16 c) { return (c >> 5) & 0x3F; }
	UINT16 Blue(UINT16 c)  { return c & 0x1F; }
}


TEST(MpegVideo, opensTestClip)
{
	auto video = MpegVideo::Open(ReadTestClip());
	ASSERT_NE(video, nullptr);
	EXPECT_EQ(video->Width(), 64);
	EXPECT_EQ(video->Height(), 48);
	EXPECT_DOUBLE_EQ(video->FrameRate(), 30.0);
	EXPECT_EQ(video->AudioRate(), 44100u);
}

TEST(MpegVideo, decodesAllFrames)
{
	auto video = MpegVideo::Open(ReadTestClip());
	ASSERT_NE(video, nullptr);

	UINT32 const pitch = 80; // wider than the clip, in pixels
	std::vector<UINT16> buffer(pitch * video->Height(), 0xDEAD);
	int frames = 0;
	while (video->NextFrame(buffer.data(), pitch)) ++frames;
	// The clip has 30 frames. Its last one is an I frame followed in decode
	// order by a B frame, and pl_mpeg does not return a reference frame that
	// is still held when the stream ends on a B frame, so 29 come out.
	EXPECT_GE(frames, 29);
	EXPECT_LE(frames, 30);
	EXPECT_FALSE(video->NextFrame(buffer.data(), pitch));

	// pixels beyond the width are left alone
	EXPECT_EQ(buffer[64], 0xDEAD);
}

TEST(MpegVideo, skipsFrames)
{
	auto shown = MpegVideo::Open(ReadTestClip());
	auto skipped = MpegVideo::Open(ReadTestClip());
	ASSERT_NE(shown, nullptr);
	ASSERT_NE(skipped, nullptr);

	UINT32 const pitch = shown->Width();
	std::vector<UINT16> expected(pitch * shown->Height(), 0);
	for (int i = 0; i < 5; ++i) ASSERT_TRUE(shown->NextFrame(expected.data(), pitch));

	// Four frames decoded without converting them, the fifth is the same
	for (int i = 0; i < 4; ++i) ASSERT_TRUE(skipped->SkipFrame());
	std::vector<UINT16> buffer(pitch * skipped->Height(), 0);
	ASSERT_TRUE(skipped->NextFrame(buffer.data(), pitch));
	EXPECT_EQ(buffer, expected);

	// Skipping reaches the end as decoding does
	int frames = 5;
	while (skipped->SkipFrame()) ++frames;
	EXPECT_GE(frames, 29);
	EXPECT_LE(frames, 30);
	EXPECT_FALSE(skipped->NextFrame(buffer.data(), pitch));
}

TEST(MpegVideo, firstFrameIsRgb565)
{
	auto video = MpegVideo::Open(ReadTestClip());
	ASSERT_NE(video, nullptr);

	UINT32 const pitch = video->Width();
	std::vector<UINT16> buffer(pitch * video->Height(), 0);
	ASSERT_TRUE(video->NextFrame(buffer.data(), pitch));

	// testsrc has a cyan bar at (8, 24) and a red one at (48, 24)
	UINT16 const cyan = buffer[24 * pitch + 8];
	EXPECT_LE(Red(cyan), 2);
	EXPECT_GE(Green(cyan), 0x38);
	EXPECT_GE(Blue(cyan), 0x1C);

	UINT16 const red = buffer[24 * pitch + 48];
	EXPECT_GE(Red(red), 0x1C);
	EXPECT_LE(Green(red), 4);
	EXPECT_LE(Blue(red), 2);
}

TEST(MpegVideo, decodesAudioUpFront)
{
	auto video = MpegVideo::Open(ReadTestClip());
	ASSERT_NE(video, nullptr);

	std::vector<int16_t> const& audio = video->Audio();
	ASSERT_EQ(audio.size() % 2, 0u); // interleaved stereo
	size_t const samples = audio.size() / 2;
	EXPECT_GE(samples, 44100u * 9 / 10);
	EXPECT_LE(samples, 44100u * 11 / 10);

	// a sine, not silence
	int16_t peak = 0;
	for (int16_t s : audio) peak = std::max<int16_t>(peak, s);
	EXPECT_GT(peak, 1000);
}

TEST(MpegVideo, rejectsEmptyData)
{
	EXPECT_EQ(MpegVideo::Open({}), nullptr);
}

TEST(MpegVideo, rejectsTruncatedData)
{
	std::vector<uint8_t> data = ReadTestClip();
	data.resize(64);
	EXPECT_EQ(MpegVideo::Open(data), nullptr);
}

TEST(MpegVideo, rejectsGarbage)
{
	std::vector<uint8_t> data(64 * 1024);
	uint32_t x = 12345;
	for (uint8_t& b : data)
	{
		x = x * 1103515245 + 12345;
		b = static_cast<uint8_t>(x >> 16);
	}
	EXPECT_EQ(MpegVideo::Open(data), nullptr);

	std::vector<uint8_t> zeros(4096, 0);
	EXPECT_EQ(MpegVideo::Open(zeros), nullptr);
}

TEST(MpegVideo, survivesCorruptData)
{
	// Truncated clips and clips with random bytes changed must open or fail
	// cleanly and decode to their end without touching memory outside the
	// buffers (pl_mpeg is patched for this; run under AddressSanitizer to see
	// out-of-bounds accesses).
	std::vector<uint8_t> const clip = ReadTestClip();
	uint32_t x = 4711;
	auto random = [&x]() { x = x * 1103515245 + 12345; return x >> 8; };

	for (int i = 0; i < 100; ++i)
	{
		std::vector<uint8_t> data = clip;
		if (i % 4 == 0)
		{
			data.resize(random() % data.size());
		}
		else
		{
			for (unsigned k = 1 + random() % 20; k > 0; --k)
			{
				data[random() % data.size()] = static_cast<uint8_t>(random());
			}
		}

		auto video = MpegVideo::Open(std::move(data));
		if (!video) continue;
		std::vector<UINT16> frame(video->Width() * video->Height());
		for (int n = 0; n < 1000 && video->NextFrame(frame.data(), video->Width()); ++n) {}
	}
}
