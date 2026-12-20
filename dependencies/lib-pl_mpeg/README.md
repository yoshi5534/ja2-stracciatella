# pl_mpeg

MPEG-1 video, MP2 audio and MPEG-PS demuxer in one header, by Dominic
Szablewski, MIT licensed (see `LICENSE`).

- Upstream: https://github.com/phoboslab/pl_mpeg
- Version: commit c871f2be022ece7ef4f64230b4fb8e1fb9eb6023 (2025-12-30)
- `pl_mpeg.c` builds the implementation; it is not an upstream file.

## Local changes

`pl_mpeg.h` is the upstream file with the patches in `patches/` applied
(`patch -p1 < patches/0001-...` in this folder). Reapply them after an update.
Every changed block in `pl_mpeg.h` has a `JA2 patch` comment. Two changed lines
come right before theirs: `int si` and `int di` in `plm_video_process_macroblock()`
are signed now (`unsigned int` upstream), for the bounds check below them.

1. `0001-bounds-checks-for-corrupt-video.patch`: corrupt video data must not
   read or write outside the frame buffers (a broken video is skipped by the
   game, it must never crash it). Found with AddressSanitizer and random byte
   flips of a test clip.
   - `plm_video_decode_macroblock()`: reject a negative macroblock address; a
     corrupt address increment at the start of a slice made it negative, and
     `plm_video_decode_block()` then wrote before the frame buffer.
   - `plm_video_process_macroblock()`: check the whole source area including
     the extra row and column read for half-pixel interpolation, and the
     destination block, against the plane size (signed, so negative motion
     vectors are caught too). Upstream only checked the start addresses, so the
     interpolation read up to one row past the buffer.

   For valid streams the result is unchanged: the frames and audio of the unit
   test clip and of a 640x300 test clip decode bit-identically before and after.
