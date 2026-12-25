#pragma once

#include "Types.h"
#include <miniaudio.h>

// Mixes up to `frames` frames of 16-bit stereo audio from a ring buffer into
// `mix` (interleaved, 2 values per frame) and consumes them from the buffer.
// `framesMixed` receives the number of frames that were mixed. It is smaller
// than `frames` only if the ring buffer ran empty or an error occurred.
inline ma_result MixFromRingBuffer(ma_pcm_rb* rb, INT32* mix, UINT32 frames,
	INT vol_l, INT vol_r, UINT32* framesMixed)
{
	*framesMixed = 0;
	// A single read returns only the frames up to the end of the ring buffer,
	// so keep reading from its start until all frames are mixed (#2527).
	while (*framesMixed < frames)
	{
		ma_uint32 chunk = frames - *framesMixed;
		void* buffer;
		ma_result result = ma_pcm_rb_acquire_read(rb, &chunk, &buffer);
		if (result != MA_SUCCESS) return result;
		if (chunk == 0) break; // ring buffer is empty

		const INT16* src = static_cast<const INT16*>(buffer);
		INT32* dst = mix + 2 * *framesMixed;
		for (UINT32 i = 0; i < chunk; ++i)
		{
			dst[2 * i + 0] += src[2 * i + 0] * vol_l >> 7;
			dst[2 * i + 1] += src[2 * i + 1] * vol_r >> 7;
		}

		result = ma_pcm_rb_commit_read(rb, chunk);
		if (result != MA_SUCCESS && result != MA_AT_END) return result;
		*framesMixed += chunk;
	}
	return MA_SUCCESS;
}
