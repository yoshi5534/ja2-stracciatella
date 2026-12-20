# Test clip for the MPEG-1 decoder

`testclip.mpg` is generated from ffmpeg's synthetic sources only (test pattern
and a 440 Hz sine), no game material. It is used by `MpegVideo_unittest.cc`.

Command (ffmpeg 9.1):

    ffmpeg -f lavfi -i testsrc=size=64x48:rate=30 \
        -f lavfi -i sine=frequency=440:sample_rate=44100 -t 1 \
        -c:v mpeg1video -q:v 3 -g 15 -bf 2 -r 30 \
        -c:a mp2 -b:a 64k -ar 44100 -ac 2 \
        -fflags +bitexact -flags +bitexact -f mpeg testclip.mpg

Result: 64x48, 30 frames at 30 fps, stereo MP2 at 44100 Hz
(39 audio frames of 1152 samples).
