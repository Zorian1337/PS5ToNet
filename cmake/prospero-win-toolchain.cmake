# Windows-host toolchain for the PS5 Payload SDK.
#
# Mirrors <sdk>/toolchain/prospero.cmake but invokes clang directly instead of
# the SDK's win\prospero-clang.cmd wrapper. The wrapper adds an explicit crt1.o
# (duplicating the one the PS5 clang driver already links) and relies on the
# driver's default sysroot, which is derived from the compiler install path and
# breaks when LLVM lives under a path containing spaces (e.g. "Program Files").
#
# Usage:
#   set PS5_PAYLOAD_SDK=C:\Users\gotay\ps5-payload-sdk
#   cmake -S . -B build-win -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/prospero-win-toolchain.cmake
#
# The SDK's win directory must be on PATH so clang can find prospero-lld.exe.

set(PS5_PAYLOAD_SDK "$ENV{PS5_PAYLOAD_SDK}" CACHE PATH "PS5 Payload SDK root")
if(NOT PS5_PAYLOAD_SDK)
    message(FATAL_ERROR "PS5_PAYLOAD_SDK environment variable must point at the PS5 Payload SDK")
endif()

set(PS5 TRUE)
set(PROSPERO TRUE)

set(CMAKE_SYSTEM_NAME FreeBSD)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_SYSTEM_VERSION 9)
set(CMAKE_CROSSCOMPILING 1)

set(CMAKE_C_COMPILER clang)
set(CMAKE_CXX_COMPILER clang++)
set(CMAKE_AR llvm-ar)
set(CMAKE_RANLIB llvm-ranlib)
set(CMAKE_STRIP llvm-strip)
set(CMAKE_OBJCOPY llvm-objcopy)

set(_ps5_target_flags
    "-target x86_64-sie-ps5"
    "--sysroot=${PS5_PAYLOAD_SDK}"
    "-isystem ${PS5_PAYLOAD_SDK}/target/include/c++/v1"
    "-isystem ${PS5_PAYLOAD_SDK}/target/include"
    "-isystem ${PS5_PAYLOAD_SDK}/target/include_common"
    "-L ${PS5_PAYLOAD_SDK}/target/lib"
    "-L ${PS5_PAYLOAD_SDK}/target/user/homebrew/lib"
    "-fno-stack-protector -fno-plt -femulated-tls"
)

string(JOIN " " _ps5_flags ${_ps5_target_flags})
set(CMAKE_C_FLAGS_INIT "${_ps5_flags}")
set(CMAKE_CXX_FLAGS_INIT "${_ps5_flags}")
set(CMAKE_EXE_LINKER_FLAGS_INIT "")

# The SDK's bundled driver adds the C++ runtime itself; the stock LLVM driver
# does not, so request libc++ explicitly for C++ targets.
set(CMAKE_CXX_STANDARD_LIBRARIES "-lc++ -lc++abi -lunwind -lc" CACHE STRING "")

set(BUILD_SHARED_LIBS OFF CACHE INTERNAL "Shared libs turned off by default")
set(CMAKE_POSITION_INDEPENDENT_CODE ON CACHE BOOL "")
set(CMAKE_INSTALL_PREFIX "/user/homebrew" CACHE PATH "")
