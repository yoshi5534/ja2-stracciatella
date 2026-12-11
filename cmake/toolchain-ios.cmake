# \file cmake/toolchain-ios.cmake
#
# Toolchain for building JA2 Stracciatella as an iOS/iPadOS app (arm64 devices).
# Needs macOS with Xcode and the rust target `aarch64-apple-ios`:
#
#   rustup target add aarch64-apple-ios
#   cmake -B build-ios -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-ios.cmake
#   cmake --build build-ios
#
# The result is an unsigned `ja2.app` bundle that can be packed into an IPA and
# signed by a sideloading tool (SideStore, AltStore) or with a developer account.

set(CMAKE_SYSTEM_NAME iOS)
set(CMAKE_OSX_SYSROOT iphoneos CACHE STRING "")
set(CMAKE_OSX_ARCHITECTURES arm64 CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "15.0" CACHE STRING "Minimum iOS version")

# cargo, rustc and other build tools run on the host
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)

# Signing happens afterwards, not during the build
set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED NO)
set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED NO)

# SDL is built from source as a static library, see dependencies/lib-sdl3
set(BUILD_SDL_LIB ON CACHE BOOL "" FORCE)
# There is no FLTK launcher, no test runner and no command line tools on iOS
set(BUILD_LAUNCHER OFF CACHE BOOL "" FORCE)
set(WITH_UNITTESTS OFF CACHE BOOL "" FORCE)
set(LOCAL_GTEST_LIB OFF CACHE BOOL "" FORCE)
set(WITH_RUST_BINARIES OFF CACHE BOOL "" FORCE)

set(IOS_BUNDLE_IDENTIFIER "io.github.ja2stracciatella" CACHE STRING "Bundle identifier of the iOS app")
