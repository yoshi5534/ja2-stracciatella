# pl_mpeg: MPEG-1 video, MP2 audio and MPEG-PS demuxer in one header (MIT).
# Upstream: https://github.com/phoboslab/pl_mpeg
# Commit:   c871f2be022ece7ef4f64230b4fb8e1fb9eb6023 (2025-12-30, "Fix corrupt slice check; close #64")
# pl_mpeg.h carries local bounds-check patches, see README.md and patches/; LICENSE has the terms.
project(pl_mpeg)

add_library(pl_mpeg STATIC
    pl_mpeg.c
)

target_include_directories(pl_mpeg PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
# Videos are read through the VFS into memory, never from a file path.
target_compile_definitions(pl_mpeg PUBLIC PLM_NO_STDIO)

if(NOT MSVC)
    target_compile_options(pl_mpeg PRIVATE -pipe -Wall -Wextra)
endif()
